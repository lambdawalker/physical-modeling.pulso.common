// SPDX-License-Identifier: MIT
#pragma once
#include "acoustics.hpp"
namespace pm::acoustic {
// Cross-source pickup shares three delay histories per sounding object. Paths
// have coefficients, not their own buffers: bounded N² work, O(N) audio memory.
// The instrument's own pickup still handles its local detailed radiation model.
template<unsigned N>struct CrossPickup {
 static constexpr unsigned span=4096;
 std::vector<float> history=std::vector<float>(N*3*span);
 Scene scenes[N]{};Vec centers[N]{};
 struct Microphone {Placement placement;double cm=0,angle=0;bool active=false;};
 Microphone microphones[N][2]{};
 struct Path {Ray current[1]{},target[1]{};double mix=0;bool fresh=true,moving=true;};
 Path paths[N][2][N]{};
 double bass[N]{},mid[N]{},rate=0,low=0,high=0,slew=0,speed=343;
 unsigned cursor=0,written=0,count=0,valid[N]{};
 void clear(){cursor=written=0;std::fill_n(valid,N,0u);std::fill_n(bass,N,0.);std::fill_n(mid,N,0.);for(auto& m:paths)for(auto& c:m)for(auto& p:c)p=Path{};}
 void begin(double sr,unsigned active,double soundSpeed=343){
  if(rate!=sr){clear();rate=sr;low=1-std::exp(-6.28318530718*400/sr);high=1-std::exp(-6.28318530718*3100/sr);slew=1-std::exp(-6.28318530718*26/sr);}
  const unsigned next=std::min(N,active);
  for(unsigned i=std::min(count,next);i<std::max(count,next);i++){
   valid[i]=0;bass[i]=mid[i]=0;
   for(unsigned target=0;target<N;target++)for(unsigned mic=0;mic<2;mic++){paths[target][mic][i]=Path{};paths[i][mic][target]=Path{};}
  }
  count=next;speed=soundSpeed;
 }
 void place(unsigned i,Vec center,Scene scene,Placement p,double cm,double angle,bool secondary,bool active=true){
  centers[i]=center;scenes[i]=scene;microphones[i][secondary]={p,cm,angle,active};
 }
 void trace(){
  for(unsigned target=0;target<count;target++)for(unsigned mic=0;mic<2;mic++){
   const auto& m=microphones[target][mic];Capsule capsule(m.placement,m.angle);
   Vec position=centers[target]+capsule.radial*(m.cm+capsule.surface(scenes[target].half));
   for(unsigned source=0;source<count;source++)if(source!=target){
    auto& p=paths[target][mic][source];auto scene=scenes[source];
    scene.contact.position=scene.contact.position+centers[source];scene.body.position=scene.body.position+centers[source];
    const auto contact=Ray::trace(scene.contact,position,capsule.back,m.placement.type(),rate,speed);
    const auto body=Ray::trace(scene.body,position,capsule.back,m.placement.type(),rate,speed);
    // A distant microphone receives one effective propagation path, retaining
    // frequency-dependent radiation from both sites. Local pickup stays detailed.
    p.target[0]={.62*contact.delay+.38*body.delay,
      contact.bass*(1-scene.baseShare)+body.bass*scene.baseShare,
      .62*contact.mid+.38*body.mid,.90*contact.treble+.10*body.treble};
    if(p.fresh){std::copy_n(p.target,1,p.current);p.mix=m.active;p.fresh=false;}
    p.moving=std::abs(p.mix-double(m.active))>1e-6;
    for(unsigned site=0;site<1;site++){
     const auto& a=p.current[site];const auto& b=p.target[site];
     p.moving|=std::abs(a.delay-b.delay)>1e-5||std::abs(a.bass-b.bass)>1e-7||std::abs(a.mid-b.mid)>1e-7||std::abs(a.treble-b.treble)>1e-7;
    }
    if(!p.moving){std::copy_n(p.target,1,p.current);p.mix=m.active;}
   }
  }
 }
 void push(const double* samples){
  // Geometry is normally prepared once per block by trace(). First-use tracing
  // also permits simple callers to place their sources before the first sample.
  if(!written)trace();
  for(unsigned source=0;source<count;source++){
   valid[source]=std::min(span-1,valid[source]+1);
   const double x=samples[source];bass[source]+=low*(x-bass[source]);mid[source]+=high*(x-mid[source]);
   if(std::abs(bass[source])<1e-22)bass[source]=0;
   if(std::abs(mid[source])<1e-22)mid[source]=0;
   const double bands[]={bass[source],mid[source]-bass[source],x-mid[source]};
   for(unsigned band=0;band<3;band++)history[(source*span+cursor)*3+band]=float(bands[band]);
  }
  cursor=(cursor+1)&(span-1);written=std::min(span-1,written+1);
 }
 double receive(unsigned target,bool secondary){
  double out=0;
  for(unsigned source=0;source<count;source++)if(source!=target){
   auto& p=paths[target][secondary][source];
   if(p.moving)p.mix+=slew*(double(microphones[target][secondary].active)-p.mix);
   if(p.mix<1e-8)continue;
   double contribution=0;
   for(unsigned site=0;site<1;site++){
    auto& ray=p.current[site];if(p.moving)ray.approach(p.target[site],slew);
    const double delay=std::clamp(ray.delay,0.,double(span-2));unsigned offset=unsigned(delay);
    if(offset>=valid[source])continue;
    const float* a=&history[(source*span+((cursor-1-offset)&(span-1)))*3];
    const float* b=&history[(source*span+((cursor-2-offset)&(span-1)))*3];
    const double u=delay-offset,other=offset+1<valid[source]?u:0.,first=1-u;
    contribution+=ray.bass*(a[0]*first+b[0]*other)+ray.mid*(a[1]*first+b[1]*other)+ray.treble*(a[2]*first+b[2]*other);
   }
   out+=p.mix*contribution;
  }
  return out;
 }
};
}
