// SPDX-License-Identifier: MIT
#include <pm/dsp/studio.hpp>
#include <cassert>
#include <memory>
namespace md=pm::model;namespace fx=pm::dsp::studio;
int main(){
 md::Options options;options.setup(md::bell,0);options.instrumentOwned=true;
 md::Response a,b;md::Gesture hand;
 a.latch(options,0,48000,hand,true);
 options.set(md::mass,150);options.set(md::angle,80);options.set(md::rebound,100);options.set(md::thickness,180);
 b.latch(options,0,48000,hand,true);
 assert(a.drive==b.drive&&a.pitch==b.pitch&&a.bounce==b.bounce&&a.contactPole==b.contactPole);
 options.set(md::damper,1);options.set(md::pressure,80);b.latch(options,0,48000,hand,true);
 assert(b.keep(0)<a.keep(0)); // explicitly separate auxiliary pad remains physical
 auto room=[](bool imported,bool effect){
  auto rack=std::make_unique<fx::Rack<1>>();rack->options.setup(md::bell,0);rack->options.instrumentOwned=true;rack->options.set(md::customIR,imported);
  rack->global[fx::impulse]=100;rack->global[fx::early]=100;rack->set(fx::reverb,effect?100:0);
  rack->begin(48000);double energy=0;
  for(int i=0;i<24000;i++){double l=0,r=0;rack->returns(i==0?1:0,l,r);energy+=l*l+r*r;}
  return energy;
 };
 assert(room(false,false)>1e-6);
 assert(room(true,false)==0); // missing selected IR must not secretly use synthetic room
 assert(room(true,true)>1e-6); // explicitly enabled reverb FX is its own layer
}
