// SPDX-License-Identifier: MIT
#pragma once
#include "variation.hpp"
// Included by rack engines after their gesture control indices, material
// controls and modeOrder table. These are per-product automation contracts.

// A release changes only the loss applied to existing resonator state.
// Time is in seconds, with one advance per audio sample, independent of blocks.
struct Opening {
    bool active=false;
    double grip=0,closed=0;
    double initial=0,final=0,initialContact=0,delay=0,duration=0,elapsed=0;
    int curve=0;
    void start(const float* g,double from,double variation,bool muted){
        active=true;
        grip=initial=from;final=.01*g[endGrip];
        closed=initialContact=muted?1.:0.;
        delay=.001*g[openingDelay];
        constexpr auto time=gestureControls[openingMs];
        duration=.001*pm::dsp::varied(g[openingMs],time.low,time.high,g[openingVar],variation);
        elapsed=0;curve=int(g[openingCurve]);
    }
    void takeover(double target){
        if(!active)return;
        // A moving controller starts at the instantaneous value, even when
        // sending the same CC1 as the initial grip. Keep the new value held.
        initial=grip;initialContact=closed;final=target;
        delay=elapsed=0;duration=.005;curve=2;
    }
    void advance(double dt){
        elapsed+=dt;
        if(elapsed<delay)return;
        // An instantaneous opening must reach its endpoint even at an exact delay boundary.
        double u=duration>0?std::min(1.,(elapsed-delay)/duration):1.;
        if(curve==1)u=-std::expm1(-4*u)/.9816843611112658;
        if(curve==2)u=u*u*(3-2*u);
        grip=initial+(final-initial)*u;
        closed=initialContact*(1-u);
    }
};

struct LipContact {
    double depth=0,slide=0,second=0,gap=0,sharp=0,wear=0;
    void prepare(const float* g,const float* ext,double position,double angle,double velocity){
        *this={};
        int mode=int(g[gestureMode]);
        if(mode==OriginalHit||mode==HandBloom)return;
        depth=g[edgeDepth]*.01;
        if(mode==AutomaticEdge)depth*=std::clamp(1.3-1.7*position,0.,1.);
        if(!depth)return;
        double zone=g[stickZone]*.5;
        double tilt=std::abs(std::sin(angle));
        double flex=ext[flexId]*.01;
        double speed=g[slideSpeed]*.01;
        double sensitivity=g[pairSensitivity]*.01;
        wear=g[lipWear]*.01;
        sharp=std::sqrt(g[lipStiffness]*.01)/(1+.18*g[lipRadius]+.42*zone);
        slide=std::clamp(.45*tilt+.32*speed+.15*ext[glanceId]*.01+
                         (mode==GlancingEdge?.57:0.),0.,1.);
        // Resolve two adjacent surfaces only when the geometry permits it.
        if(mode==DoubleEdge)second=.18+.38*sensitivity;
        if(mode==AutomaticEdge){
            double reach=.28*zone+.32*flex+.22*tilt+.18*velocity;
            second=.55*std::clamp((reach+sensitivity-1.)*3.,0.,1.);
        }
        second*=depth;
        gap=(.00045+.0012*flex+.00065*zone+.0006*tilt)*(1.25-.55*velocity);
    }
    // A prescribed compression pulse avoids a stiff displacement integrator.
    // Its normalized integral bounds the impulse. The second contact lands
    // on the neighboring face, with different signed modal participation.
    void add(double (&buffer)[512][16],unsigned cursor,const double* face,
             double samples,double rate,double strength,double position,double friction)const{
        const int offset=second>0?std::clamp(int(std::lround(rate*gap)),1,510):0;
        double span=std::clamp(samples/(.65+sharp),2.,double(512-offset));
        double norm=0,force[512];
        int n=int(std::ceil(span));
        for(int k=0;k<n;k++){
            double t=std::min(1.,(k+.5)/span);
            double compression=4*t*(1-t);
            force[k]=compression*std::sqrt(compression);
            norm+=force[k];
        }
        double tangent=-friction*std::tanh(slide/.32);
        double w[16];
        for(int j=0;j<16;j++){
            double phase=modeOrder[j]*(.51+position*.52)+.33*j;
            double lip=face[j]*(1.+(.65+.8*sharp)*j/15.)+
                (.15+.19*sharp)*std::sin(phase)*(1+wear*.4*std::cos(3*phase));
            w[j]=(1-.60*slide)*lip+tangent*.46*std::cos(phase);
        }
        for(int k=0;k<n;k++){
            auto& first=buffer[(cursor+k)&511];
            auto& next=buffer[(cursor+k+offset)&511];
            double impulse=strength*force[k]/norm;
            for(int j=0;j<16;j++){
                first[j]+=impulse*(1-.45*second)*w[j];
                if(second>0)next[j]+=impulse*second*(face[j]*.78+(j%2?-.38:.38)*w[j]);
            }
        }
    }
};
