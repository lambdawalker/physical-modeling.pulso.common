// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace pm::dsp::studio {
// Existing mic parameters keep their IDs. Instruments without a mic strip
// expose the final three controls once, across the whole instrument.
enum Index {highpass,tone,compression,reverb,decay,echo,timeMs,feedback,bypass,
            microphone,distance,angle,count};
struct Spec {const char *name,*symbol,*unit;float lo,hi,initial;};
inline constexpr Spec specs[]={
    {"Low cut","fx_lo_cut","Hz",0,360,0},{"Tone","fx_tone","dB",-9,9,0},
    {"Compression","fx_comp","%",0,100,0},{"Reverb","fx_reverb","%",0,100,0},
    {"Decay","fx_decay","s",.25f,3.5f,1.2f},{"Echo","fx_echo","%",0,100,0},
    {"Time","fx_time","ms",30,750,265},{"Feedback","fx_feedback","%",0,82,26},
    {"Bypass FX","fx_bypass","",0,1,0},{"Microphone","mic_model","",0,3,0},
    {"Mic distance","mic_distance","cm",4,120,24},{"Mic angle","mic_angle","deg",0,85,0}
};
inline constexpr const char* models[]={"Neutral","Dynamic","Condenser","Ribbon"};
static_assert(std::size(specs)==count);
struct Settings {
    std::array<float,count> values{};
    Settings(){for(int i=0;i<count;i++)values[i]=specs[i].initial;}
    float get(unsigned i)const{return i<count?values[i]:0;}
    void set(unsigned i,float v){
        if(i>=count||!std::isfinite(v))return;
        values[i]=std::clamp(i==bypass||i==microphone?std::round(v):v,specs[i].lo,specs[i].hi);
    }
};
inline double pole(double hz,double sr){return 1-std::exp(-6.283185307179586*hz/sr);}
inline double follow(double& state,double x,double c){
    state+=c*(x-state);
    if(std::abs(state)<1.e-22)state=0;
    return state;
}

// Parallel, phase-consistent bands keep a model change continuous. Per-voice
// filters are independent of player technique, tuning and the room send.
class Channel {
    double bass=0,mid=0,top=0,air=0,env=0,body=0,cut=0,pivot=0,level=0;
    double kBass=0,kMid=0,kTop=0,kAir=0,fast=0,slow=0,recover=0,smooth=0;
    double wanted[4]{},mix[4]{},nearGain=0,shade=0,amount=0,lo=1,hi=1,cutMix=0,kCut=0;
    double targetLow=1,targetHigh=1,targetComp=0,targetCut=0,targetHz=0;
    bool fresh=true;
public:
    void setup(double sr,int model,double cm,double degrees,const Settings& fx,double trim=1){
        double axis=std::cos(degrees*.017453292519943295);
        nearGain=std::clamp((35-cm)/35.,0.,1.);
        shade=std::clamp(.67*(1-axis)+.0035*(cm-24),0.,.86);
        for(int i=0;i<4;i++)wanted[i]=i==model?trim:0;
        if(fresh){
            kBass=pole(310,sr);kMid=pole(1050,sr);kTop=pole(3500,sr);kAir=pole(9000,sr);
            fast=pole(190,sr);slow=pole(10,sr);recover=pole(2.8,sr);smooth=pole(32,sr);
        }
        const bool on=!fx.get(bypass);
        targetComp=on?fx.get(compression)*.01:0;
        targetCut=on&&fx.get(highpass)>0;
        if(targetCut||fresh)targetHz=pole(std::max(1.f,fx.get(highpass)),sr);
        targetHigh=on?std::pow(10.,fx.get(tone)/40.):1;
        targetLow=1/targetHigh;
        if(fresh){
            std::copy_n(wanted,4,mix);
            lo=targetLow;hi=targetHigh;amount=targetComp;
            kCut=targetHz;cutMix=targetCut;fresh=false;
        }
    }
    double process(double x){
        for(int i=0;i<4;i++)follow(mix[i],wanted[i],smooth);
        double b=follow(bass,x,kBass),m=follow(mid,x,kMid),t=follow(top,x,kTop),a=follow(air,x,kAir);
        double peak=follow(env,std::abs(x),fast);
        double avg=follow(body,std::abs(x),slow);
        double attack=std::clamp((peak-avg)/(peak+.002),0.,1.);
        double presence=(t-m)*(1-.53*shade),treble=(a-t)*(1-shade);
        // Moving coil: chest and beater presence, soft extreme highs.
        double dynamic=(1+.38*nearGain)*b+.68*(m-b)+2.05*presence+.66*treble+.26*(x-a)*(1-shade);
        // Small diaphragm: less low-mid weight and a faster leading edge.
        double condenser=(.82*b+.96*(m-b)+1.24*presence+2.02*treble+1.80*(x-a)*(1-shade))*(1+.20*attack);
        // Ribbon: proximity, rounded transients and a darker off-axis response.
        double ribbon=((1.29+.54*nearGain)*b+1.12*(m-b)+.55*presence+.14*treble)*(1-.19*attack);
        double y=mix[0]*x+mix[1]*dynamic+mix[2]*condenser+mix[3]*ribbon;
        double filtered=follow(cut,y,follow(kCut,targetHz,smooth));
        y-=follow(cutMix,targetCut,smooth)*filtered;
        double low=follow(pivot,y,kMid);
        double h=follow(hi,targetHigh,smooth),l=follow(lo,targetLow,smooth);
        y=y*h+low*(l-h);
        // A parallel envelope compressor leaves some of the stick attack.
        double e=follow(level,std::abs(y),std::abs(y)>level?fast:recover);
        double c=follow(amount,targetComp,smooth);
        return y*(1+c*(1.32/std::sqrt(1+std::max(0.,e*12-1))-1));
    }
};

// Preallocated storage. Reset invalidates the old history in constant time.
// The four-line diffusion network is separate from the instrument's room.
class Returns {
    // Up to 750 ms + 10 ms stereo spread and interpolation at 768 kHz.
    static constexpr unsigned length=583682,span=32768;
    std::vector<float> lines=std::vector<float>(length+4*span);
    unsigned pos=0,written=0,cursor=0,tap[4]{};
    double rate=0,damp[4]{},reflect=0,goalReflect=0,delay=0,goalDelay=0,feedbackGain=0,goalFeedback=0;
    double mix=0,verb=0,goalMix=0,goalVerb=0,slew=0,filter=0,repeat=0;
    double read(unsigned n)const{return n>written?0:lines[(pos+length-n)%length];}
public:
    void clear(){
        pos=written=cursor=0;repeat=0;
        std::fill_n(damp,4,0.);
    }
    void setup(double sr,const Settings& fx){
        bool init=rate!=sr;
        if(init){
            rate=sr;clear();
            slew=pole(20,sr);filter=pole(5400,sr);
            constexpr double delays[]={.0217,.0263,.0319,.0401};
            for(unsigned j=0;j<4;j++)tap[j]=unsigned(std::clamp(sr*delays[j],1.,double(span-1)));
        }
        goalDelay=std::clamp(fx.get(timeMs)*.001*sr,1.,double(length-2));
        goalReflect=std::exp(-6.907755*.030/fx.get(decay));
        goalMix=fx.get(bypass)?0:fx.get(echo)*.01;
        goalVerb=fx.get(bypass)?0:fx.get(reverb)*.01;
        goalFeedback=fx.get(feedback)*.01;
        if(init||!written){
            delay=goalDelay;reflect=goalReflect;feedbackGain=goalFeedback;
            mix=goalMix;verb=goalVerb;
        }
    }
    void add(double input,double& l,double& r){
        if(!goalMix&&!goalVerb&&mix<1.e-7&&verb<1.e-7){
            if(written)clear();
            return;
        }
        follow(mix,goalMix,slew);follow(verb,goalVerb,slew);
        follow(feedbackGain,goalFeedback,slew);follow(reflect,goalReflect,slew);
        follow(delay,goalDelay,slew*.12);
        unsigned d=unsigned(delay);
        double tapL=std::lerp(read(d),read(d+1),delay-d);
        unsigned offset=unsigned(.010*rate);
        double tapR=std::lerp(read(d+offset),read(d+offset+1),delay-d);
        double x=(goalMix?input:0)+feedbackGain*follow(repeat,tapL,filter);
        lines[pos]=std::abs(x)<1.e-18?0:float(x);
        pos=(pos+1)%length;
        double sum=0;
        for(unsigned j=0;j<4;j++){
            double delayed=written<tap[j]?0:lines[length+j*span+((cursor-tap[j])&(span-1))];
            sum+=follow(damp[j],delayed,filter);
        }
        for(unsigned j=0;j<4;j++){
            double send=(goalVerb?input:0)*(j==1?-.5:.5);
            double q=send+reflect*(.5*sum-damp[j]);
            lines[length+j*span+cursor]=std::abs(q)<1.e-18?0:float(q);
        }
        cursor=(cursor+1)&(span-1);written=std::min(length-1,written+1);
        l+=.68*mix*tapL+.53*verb*(damp[0]+.71*damp[1]);
        r+=.68*mix*tapR+.53*verb*(damp[2]-.71*damp[3]);
    }
};

template<unsigned N>
struct Rack : Settings {
    // Fixed model trims, measured against the instrument's own test phrase.
    // Preserve performance dynamics, including the attack of quiet hits.
    std::array<double,4> trims;
    Rack(double dynamic=1,double condenser=1,double ribbon=1)
        :trims{1,dynamic,condenser,ribbon}{}
    Channel channels[N]{};
    Returns wet;
    double rate=0;
    void clear(){
        for(auto& c:channels)c={};
        wet.clear();rate=0;
    }
    void begin(double sr){
        if(rate!=sr){clear();rate=sr;}
        wet.setup(sr,*this);
    }
    void prepare(unsigned i,int model,double cm,double degrees,double gain=1){
        model=std::clamp(model,0,3);
        channels[i].setup(rate,model,cm,degrees,*this,trims[model]*gain);
    }
    void prepareAll(double sr){
        begin(sr);
        // The stereo-pair engines have no separate mic placement stage.
        double gain=(.6+.4*std::cos(.017453292519943295*get(angle)))*std::sqrt(44./(20+get(distance)));
        for(unsigned i=0;i<N;i++)prepare(i,int(get(microphone)),get(distance),get(angle),gain);
    }
    double process(unsigned i,double x){return channels[i].process(x);}
};
} // namespace pm::dsp::studio
