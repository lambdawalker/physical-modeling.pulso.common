// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// Instrument-local coordinates in centimetres. +X is right, +Y is up,
// +Z faces the player. Camera motion never enters the audio computation.
namespace pm::acoustic {
constexpr double rad=3.14159265358979323846/180.;
struct Vec {
    double x=0,y=0,z=0;
    Vec operator+(Vec v)const{return {x+v.x,y+v.y,z+v.z};}
    Vec operator-(Vec v)const{return {x-v.x,y-v.y,z-v.z};}
    Vec operator*(double k)const{return {x*k,y*k,z*k};}
    double dot(Vec v)const{return x*v.x+y*v.y+z*v.z;}
    double length()const{return std::sqrt(dot(*this));}
    Vec unit()const{return *this*(1./std::max(length(),1.e-8));}
    bool operator==(const Vec&)const=default;
};

enum Pattern {classic,omni,cardioid,supercardioid,figure8};
constexpr const char* patterns[]={"Classic","Omni","Cardioid","Supercardioid","Figure 8"};
enum Field {pattern,azimuth,elevation,reverse,fields};
struct Range {const char *label,*symbol;float lo,hi;};
inline constexpr Range ranges[]={
    {"Polar pattern","pattern",0,4},{"Azimuth","azimuth",-180,180},
    {"Elevation","elevation",-90,90},{"Face away","reverse",0,1}
};
struct Placement {
    float v[fields]{};
    int type()const{return int(v[pattern]);}
    void set(int i,float f){
        if(i<0||i>=fields||!std::isfinite(f))return;
        if(i==pattern||i==reverse)f=std::round(f);
        v[i]=std::clamp(f,ranges[i].lo,ranges[i].hi);
    }
    bool operator==(const Placement&)const=default;
};
// First-order pressure / pressure-gradient mixture. Keep the sign of the
// rear lobe. Taking an absolute value here would lose polarity information.
inline double gradient(int type){
    constexpr double factors[]={0,0,.5,.63,1};
    return factors[std::clamp(type,0,4)];
}
inline double polar(int type,double cosine){
    return 1-gradient(type)*(1-std::clamp(cosine,-1.,1.));
}
struct Capsule {
    Vec radial,back,across;
    Capsule(const Placement& p,double angle){
        double a=p.v[azimuth]*rad,e=p.v[elevation]*rad,t=angle*rad;
        radial={std::sin(a)*std::cos(e),std::sin(e),std::cos(a)*std::cos(e)};
        Vec side{std::cos(a),0,-std::sin(a)};
        back=(radial*std::cos(t)+side*std::sin(t))*(p.v[reverse]?-1.:1.);
        across=side*std::cos(t)-radial*std::sin(t);
    }
    // Distance is clearance beyond a conservative instrument envelope.
    // Intersect the radial line with the local bounding box.
    double surface(Vec half)const{
        return 1./std::max({std::abs(radial.x)/std::max(.1,half.x),
            std::abs(radial.y)/std::max(.1,half.y),std::abs(radial.z)/std::max(.1,half.z)});
    }
};
struct Source {
    Vec position,normal;
    bool operator==(const Source&)const=default;
};
struct Scene {
    Vec half;
    Source contact,body;
    double baseShare=.65; // share of low frequencies from the resonating body
    bool operator==(const Scene&)const=default;
};
struct Ray {
    double delay=0,bass=0,mid=0,treble=0;
    static Ray trace(const Source& emitter,Vec mic,Vec back,int type,double rate,double speed=343){
        Vec path=mic-emitter.position;
        double cm=std::max(.1,path.length());
        Vec u=path*(1/cm);
        double facing=std::clamp(back.dot(u),-1.,1.);
        double incidence=std::abs(facing);
        double direct=polar(type,facing);
        double forward=std::max(0.,emitter.normal.dot(u));
        // Finite source size limits close-up gain. Low modes wrap around
        // the shell. The attack radiates mostly along the surface normal.
        double level=direct*std::min(2.4,43./(13.+cm));
        double proximity=1.+gradient(type)*.82*std::clamp(1.-cm/38.,0.,1.);
        double axis=type==figure8?incidence:std::max(0.,facing);
        double air=std::exp(-.00075*cm);
        return {cm*.01*rate/speed,
                level*proximity*(.84+.16*forward),
                level*(.46+.64*forward)*(.84+.16*axis),
                level*(.13+1.12*forward)*(.43+.57*axis)*air};
    }
    void approach(Ray goal,double c){
        delay+=std::clamp(c*(goal.delay-delay),-.35,.35);
        bass+=c*(goal.bass-bass);mid+=c*(goal.mid-mid);treble+=c*(goal.treble-treble);
    }
};

// Two emission sites and two independent fractional propagation paths.
// The delay lines belong to the processor. No heap access on reconfiguration
// or reset and no clearing a whole buffer when a voice is dropped.
struct Pickup {
    Pickup()=default;
    static constexpr unsigned span=8192;
    unsigned cursor=0,valid=0;
    double bass=0,mid=0,slow=0,fast=0,slew=0,mix=0,goal=0;
    Ray ray[2]{},target[2]{};
    Placement placement{};
    Scene scene{};
    double cm=0,angle=0,rate=0,speed=343;
    bool fresh=true,align=false;

    void trace(){
        Capsule capsule(placement,angle);
        Vec mic=capsule.radial*(cm+capsule.surface(scene.half));
        target[0]=Ray::trace(scene.contact,mic,capsule.back,placement.type(),rate,speed);
        target[1]=Ray::trace(scene.body,mic,capsule.back,placement.type(),rate,speed);
        if(!valid||fresh){ray[0]=target[0];ray[1]=target[1];}
    }
    void place(const Placement& model,double sr,double distance,double degrees,double velocity=343){
        if(rate!=sr){
            *this=Pickup{};rate=sr;
            slow=1-std::exp(-6.28318530718*400/sr);
            fast=1-std::exp(-6.28318530718*3100/sr);
            slew=1-std::exp(-6.28318530718*26/sr);
        }
        if(!fresh&&model==placement&&distance==cm&&degrees==angle&&velocity==speed)return;
        placement=model;cm=distance;angle=degrees;speed=velocity;
        goal=model.type()!=classic;
        if(fresh)mix=goal;
        if(goal)trace();
        fresh=false;
    }
    void emit(Scene current){
        if(scene==current)return;
        scene=current;
        if(goal)trace();
    }
    double process(float* history,double x,const Pickup* pair=nullptr){
        if(!goal&&mix<1.e-6){valid=0;bass=mid=mix=0;return x;}
        mix+=slew*(goal-mix);
        bass+=slow*(x-bass);mid+=fast*(x-mid);
        if(std::abs(bass)<1.e-22)bass=0;
        if(std::abs(mid)<1.e-22)mid=0;
        double result=0;
        for(unsigned j=0;j<2;++j){
            auto& p=ray[j];auto desired=target[j];
            if(align&&pair)desired.delay=std::max(desired.delay,pair->target[j].delay);
            if(!valid)p=desired;
            p.approach(desired,slew);
            double low=j?scene.baseShare:1-scene.baseShare;
            double y=p.bass*low*bass+p.mid*(j?.38:.62)*(mid-bass)+p.treble*(j?.10:.90)*(x-mid);
            auto* line=history+j*span;
            line[cursor]=std::abs(y)<1.e-22?0.f:float(y);
            double delay=std::clamp(p.delay,0.,double(span-2));
            unsigned n=unsigned(delay);
            auto read=[&](unsigned d){return d<=valid?double(line[(cursor-d)&(span-1)]):0.;};
            result+=std::lerp(read(n),read(n+1),delay-n);
        }
        cursor=(cursor+1)&(span-1);valid=std::min(span-1,valid+1);
        return x+mix*(result-x);
    }
};

template<unsigned N>
struct Array {
    static constexpr unsigned stride=2*Pickup::span;
    std::vector<float> lines=std::vector<float>(stride*N);
    Pickup input[N]{};
    void clear(){for(auto& p:input)p=Pickup{};}
    double process(unsigned slot,double sample,const Pickup* pair=nullptr){
        return input[slot].process(lines.data()+stride*slot,sample,pair);
    }
};
} // namespace pm::acoustic
