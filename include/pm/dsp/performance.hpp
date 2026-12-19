// SPDX-License-Identifier: MIT
#pragma once
#include "variation.hpp"
#include <cmath>
#include <cstdint>
#include <type_traits>

namespace pm::dsp {
// A separate repeatable stream per voice. Adding a depth never disturbs
// the existing noise, humanization or contact generators.
struct Performance {
    std::uint32_t state=0x36b8f21u;
    void seed(unsigned value,int part){state=(value+7919u*(part+1))*0x9e3779b9u|1u;}
    double draw(){
        state^=state<<13;state^=state>>17;state^=state<<5;
        return double(state)/2147483648.-1.;
    }
    double apply(double value,double lo,double hi,double depth){
        double u=draw();
        return depth>0?varied(value,lo,hi,depth,u):value;
    }
    // Uniform samples inside the intersection of the selected shape and
    // the playable chart. Bound retries for real-time audio. With one zero
    // radius all shapes collapse to the same one-dimensional interval.
    template<class T>void point(T& x,T& y,double dx,double dy,int shape,
                                double x0=0,double x1=127,double y0=0,double y1=127){
        double u=x,v=y;
        if(shape==2&&dx>0&&dy>0){
            if(draw()<0)dy=0;else dx=0;
        }
        for(int attempt=0;attempt<16;attempt++){
            u=apply(x,x0,x1,dx);v=apply(y,y0,y1,dy);
            if(shape!=0||dx<=0||dy<=0)break;
            double a=(u-x)*100/((x1-x0)*dx),b=(v-y)*100/((y1-y0)*dy);
            if(a*a+b*b<=1)break;
            u=x;v=y;
        }
        if constexpr(std::is_integral_v<T>){
            // Quantize toward the center so the discrete hit stays inside.
            x=T(x+std::trunc(u-x));y=T(y+std::trunc(v-y));
        }else{x=T(u);y=T(v);}
    }
    int midi(int value,double depth,int low=0){
        return int(std::lround(apply(value,low,127,depth)));
    }
};

// Append depth and CC automation after the last released host ID. Each
// instrument lists its eligible sources in stable order, once per slot.
template<int First,int Parts,int... Fields>
struct DepthBank {
    static constexpr int fields[]={Fields...};
    static constexpr int size=sizeof...(Fields),first=First,route=First+Parts*size,end=route+Parts*size;
    static constexpr int id(int field,int part=0){
        for(int j=0;j<size;++j)if(fields[j]==field)return first+part*size+j;
        return -1;
    }
    static constexpr bool depth(int i){return i>=first&&i<route;}
    static constexpr bool mapping(int i){return i>=route&&i<end;}
    static constexpr int map(int i){return route+i-first;}
    static constexpr int source(int i){return fields[(i-first)%size];}
    static constexpr int part(int i){return (i-first)%(route-first)/size;}
    static float clean(int i,float value){
        if(!std::isfinite(value))return 0;
        return mapping(i)?std::clamp(std::round(value),0.f,120.f):std::clamp(value,0.f,100.f);
    }
    static int find(const float* values,int cc){
        if(cc<0||cc>=120)return -1;
        for(int i=first;i<route;++i)if(values[map(i)]==cc+1)return i;
        return -1;
    }
    template<class Write>static void clear(const float* values,int cc,Write write){
        if(cc>=0)for(int i=route;i<end;++i)if(values[i]==cc+1)write(i,0);
    }
};

// Host parameters and transient MIDI overrides have separate lifetimes.
// Reapplying the same patch each audio block must preserve a played CC.
template<class Bank> struct LiveDepths {
    float patch[Bank::end]{},active[Bank::end]{};
    void set(unsigned i,float x){
        if(i>=Bank::end||i<Bank::first)return;
        x=Bank::clean(i,x);
        if(x==patch[i])return;
        patch[i]=active[i]=x;
        if(Bank::mapping(i)){
            int source=int(i)-Bank::route+Bank::first;
            active[source]=patch[source];
        }
    }
    void reset(){std::copy_n(patch+Bank::first,Bank::end-Bank::first,active+Bank::first);}
    bool control(int cc,int value){
        if(cc==121)reset();
        int i=Bank::find(active,cc);
        if(i<0)return false;
        active[i]=100.f*value/127;
        return true;
    }
};

// Sample a bounded offset once at onset. The host can still move the
// underlying control during a note. No random draws in the sample loop.
template<class Bank,int Count> struct Offsets {
    Performance rng;
    double delta[Count]{};
    void reset(int part){
        std::fill_n(delta,Count,0.);
        rng.seed(0x5a4c61,part);
    }
    template<class Values,class Specs>
    void begin(const Values& v,const Specs& specs,const float* depths){
        for(int field:Bank::fields)if(field<Count){
            const auto& s=specs[field];
            delta[field]=rng.apply(v[field],s.lo,s.hi,depths[Bank::id(field)])-v[field];
        }
    }
    template<class Specs>double read(int field,double base,const Specs& specs)const{
        const auto& s=specs[field];
        return std::clamp(base+delta[field],double(s.lo),double(s.hi));
    }
};
}
