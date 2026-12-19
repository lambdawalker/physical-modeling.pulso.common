// SPDX-License-Identifier: MIT
#pragma once
#include "acoustics.hpp"

namespace pm::dsp::studio {
inline constexpr const char* models[]={"Neutral","Dynamic","Condenser","Ribbon"};
inline double pole(double hz,double sr){return 1-std::exp(-6.283185307179586*hz/sr);}
inline double follow(double& state,double x,double c){
    state+=c*(x-state);
    if(std::abs(state)<1.e-22)state=0;
    return state;
}

// The original strip and return controls precede this entire block.
// Each mono voice (or stereo pair) has its own two-capsule mix.
enum Global {attack,sustain,frequency,bandGain,quality,drive,ceiling,syncNote,space,
             early,impulse,match,globalCount};
enum Local {polarA,azA,elA,backA,polarB,azB,elB,backB,modelB,cmB,angleB,
            levelA,levelB,muteA,muteB,invertB,alignTime,localCount};
struct Extra {
    const char *name,*symbol,*unit;
    float lo,hi,initial;
    const char* const* choices=nullptr;
    bool toggle=false;
};
inline constexpr const char* notes[]={"Free","1/16","1/8 T","1/8","1/8 D","1/4"};
inline constexpr const char* spaces[]={"Booth","Wood","Stone","Hall"};
inline constexpr const char* second[]={"Off","Omni","Cardioid","Supercardioid","Figure 8"};
inline constexpr Extra extra[]={
    {"Attack","attack","%",-100,100,0},{"Sustain","sustain","%",-100,100,0},
    {"Frequency","freq","Hz",60,14000,1800},{"EQ gain","eq_gain","dB",-12,12,0},
    {"Q","q","",.25f,6,1},{"Drive","drive","dB",0,24,0},
    {"Limit","limit","dB",-24,0,0},{"Sync","sync","",0,5,0,notes},
    {"Space","space","",0,3,0,spaces},{"Early","early","%",0,100,0},
    {"IR mix","ir","%",0,100,0},{"Level match","match","",0,1,0,nullptr,true}
};
inline constexpr Extra strip[]={
    {"Pattern","pattern","",0,4,0,acoustic::patterns},{"Azimuth","az","deg",-180,180,0},
    {"Elevation","el","deg",-90,90,0},{"Face away","back","",0,1,0,nullptr,true},
    {"Pattern B","pattern_b","",0,4,0,second},{"Azimuth B","az_b","deg",-180,180,60},
    {"Elevation B","el_b","deg",-90,90,35},{"Face away B","back_b","",0,1,0,nullptr,true},
    {"Mic B","model_b","",0,3,2,models},{"Distance B","cm_b","cm",4,150,55},
    {"Angle B","angle_b","deg",0,90,0},{"Level A","level_a","dB",-48,12,0},
    {"Level B","level_b","dB",-48,12,-6},{"Mute A","mute_a","",0,1,0,nullptr,true},
    {"Mute B","mute_b","",0,1,0,nullptr,true},{"Flip B","invert_b","",0,1,0,nullptr,true},
    {"Align","align","",0,1,0,nullptr,true}
};
static_assert(std::size(extra)==globalCount&&std::size(strip)==localCount);
constexpr unsigned extension(unsigned n){return globalCount+n*localCount;}
struct Recording {
    static constexpr unsigned maxSources=13;
    float global[globalCount]{},slot[maxSources][localCount]{};
    Recording(){
        for(int i=0;i<globalCount;i++)global[i]=extra[i].initial;
        for(auto& s:slot)for(int i=0;i<localCount;i++)s[i]=strip[i].initial;
    }
    float read(unsigned i)const{
        if(i<globalCount)return global[i];
        i-=globalCount;
        return i/localCount<maxSources?slot[i/localCount][i%localCount]:0;
    }
    void write(unsigned i,float x){
        if(!std::isfinite(x)||i>=extension(maxSources))return;
        const auto& spec=i<globalCount?extra[i]:strip[(i-globalCount)%localCount];
        auto& ref=i<globalCount?global[i]:slot[(i-globalCount)/localCount][(i-globalCount)%localCount];
        ref=std::clamp(spec.toggle||spec.choices?std::round(x):x,spec.lo,spec.hi);
    }
    acoustic::Placement place(unsigned i,bool b)const{
        acoustic::Placement p;
        for(int j=0;j<acoustic::fields;j++)p.set(j,slot[i][j+(b?int(polarB):0)]);
        return p;
    }
    bool physical(unsigned i)const{return slot[i][polarA]||slot[i][polarB];}
};

inline double amplitude(double db){return std::pow(10.,db*.05);}
// Topology-preserving state variable peaking filter. The integrator
// coefficients glide with automation. Zero gain gives an exact dry path.
struct Insert {
    double lo=0,band=0,peak=0,body=0,ref=0,energy=0,matched=1;
    double fast=0,slow=0,smooth=0,average=0;
    enum {atk,tail,g,k,gain,sat,normalize,equalize,size};
    double v[size]{},target[size]{};
    void setup(double sr,const Recording& f,bool off){
        auto a=f.global;
        if(!smooth){
            fast=pole(240,sr);slow=pole(6,sr);smooth=pole(30,sr);average=pole(.55,sr);
        }
        double boost=off?1:amplitude(.5*a[bandGain]);
        target[atk]=off?0:a[attack]*.01;
        target[tail]=off?0:a[sustain]*.01;
        target[g]=std::tan(3.14159265358979*std::min(.43*sr,double(a[frequency]))/sr);
        target[k]=1./(a[quality]*boost);
        target[gain]=(boost*boost-1)*target[k];
        target[sat]=off?0:amplitude(a[drive])-1;
        target[normalize]=1./std::sqrt(1+target[sat]);
        target[equalize]=a[match];
        if(!initialized){std::copy_n(target,size,v);initialized=true;}
    }
    bool initialized=false;
    double process(double x,double reference){
        for(int j=0;j<size;++j)follow(v[j],target[j],smooth);
        double p=follow(peak,std::abs(x),fast),b=follow(body,std::abs(x),slow);
        double onset=std::clamp((p-b)/(p+.0003),0.,1.);
        x*=1+.92*(onset*v[atk]+(1-onset)*v[tail]);
        double h=v[g],bp=(band+h*(x-lo))/(1+h*(h+v[k]));
        double lp=lo+h*bp;
        band=2*bp-band;lo=2*lp-lo;
        if(std::abs(band)+std::abs(lo)<1e-20)band=lo=0;
        x+=v[gain]*bp;
        if(v[sat]>1.e-7){
            double wet=std::min(1.,v[sat]*2);
            x+=wet*(std::tanh((1+v[sat])*x)*v[normalize]-x);
        }
        // Track the same performance before and after the recording chain.
        // A silent gap holds the trim so it cannot pump into the next hit.
        follow(ref,reference*reference,average);follow(energy,x*x,average);
        if(ref>1.e-8&&energy>1.e-8)follow(matched,std::clamp(std::sqrt(ref/energy),.25,4.),average);
        return x*(1+v[equalize]*(matched-1));
    }
};

// Sparse, synthetic stereo room impulse responses. Direct FIR evaluation
// visits only nonzero taps. The leading wall arrivals and diffuse tail
// are separate sends, both independent of the algorithmic reverb.
struct RoomIR {
    static constexpr int taps=72,first=8;
    struct Tap {unsigned delay=1;double l=0,r=0;};
    struct Response {Tap tap[taps];} ir[4]{};
    std::vector<float> history=std::vector<float>(262144);
    unsigned pos=0,valid=0;
    double sr=0,k=0,mix[4]{},target[4]{},gain[2]{},amount[2]{};
    void clear(){pos=valid=0;}
    void setup(double rate,const Recording& f,bool off){
        if(sr!=rate){
            sr=rate;clear();k=pole(14,sr);
            constexpr double width[]={.003,.007,.012,.019};
            constexpr double tail[]={.055,.130,.206,.320};
            constexpr double absorb[]={4.1,3.2,2.2,1.8};
            for(int n=0;n<4;n++){
                unsigned seed=361+711*n;
                auto noise=[&](){seed=1664525u*seed+1013904223u;return double(seed>>8)/16777216.;};
                for(int i=0;i<taps;i++){
                    bool wall=i<first;
                    double u=(i-(wall?0:first)+noise()*.8)/(wall?first:taps-first);
                    double sec=width[n]*(wall?1+2*u:3)+(!wall?u*(tail[n]-3*width[n]):0.);
                    double amp=(wall?.38:.24)*std::exp(-u*(wall?1.45:absorb[n]))*(noise()>.5?1:-1);
                    double pan=.08+.84*noise();
                    ir[n].tap[i]={unsigned(std::clamp(sr*sec,1.,262143.)),amp*std::sqrt(pan),amp*std::sqrt(1-pan)};
                }
            }
        }
        for(int n=0;n<4;n++)target[n]=int(f.global[space])==n;
        amount[0]=off?0:f.global[early]*.01;amount[1]=off?0:f.global[impulse]*.01;
        if(!valid){std::copy_n(target,4,mix);std::copy_n(amount,2,gain);}
    }
    void add(double x,double& l,double& r){
        if(!amount[0]&&!amount[1]&&gain[0]+gain[1]<1.e-6){clear();return;}
        for(int j=0;j<2;j++)follow(gain[j],amount[j],k);
        history[pos]=float(x);
        for(int n=0;n<4;n++){
            if(follow(mix[n],target[n],k)<1.e-6)continue;
            for(int i=0;i<taps;i++){
                auto t=ir[n].tap[i];
                if(t.delay>valid)continue;
                double y=gain[i>=first]*mix[n]*history[(pos-t.delay)&262143];
                l+=y*t.l;r+=y*t.r;
            }
        }
        pos=(pos+1)&262143;valid=std::min(262143u,valid+1);
    }
};
} // namespace pm::dsp::studio
