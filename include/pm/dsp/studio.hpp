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
static_assert(std::size(specs)==count);
} // namespace pm::dsp::studio
#include "recording.hpp"
#include "capture.hpp"
#include "field.hpp"
namespace pm::dsp::studio {
struct Settings : Recording {
    std::array<float,count> values{};
    Settings(){for(int i=0;i<count;i++)values[i]=specs[i].initial;}
    float get(unsigned i,unsigned prefix=count)const{return i<prefix&&i<count?values[i]:read(i-prefix);}
    void set(unsigned i,float v,unsigned prefix=count){
        if(i>=prefix){write(i-prefix,v);return;}
        if(i>=count||!std::isfinite(v))return;
        values[i]=std::clamp(i==bypass||i==microphone?std::round(v):v,specs[i].lo,specs[i].hi);
    }
};

// Parallel, phase-consistent bands keep a model change continuous. Per-voice
// filters are independent of player technique, tuning and the room send.
class Channel {
    double bass=0,mid=0,top=0,air=0,env=0,body=0,cut=0,pivot=0,level=0;
    double kBass=0,kMid=0,kTop=0,kAir=0,fast=0,slow=0,recover=0,smooth=0;
    double wanted[4]{},mix[4]{},nearGain=0,shade=0,amount=0,lo=1,hi=1,cutMix=0,kCut=0;
    double targetLow=1,targetHigh=1,targetComp=0,targetCut=0,targetHz=0;
    bool fresh=true;
public:
    void setup(double sr,int model,double cm,double degrees,const Settings& fx,double trim=1,bool spatial=false){
        double axis=std::cos(degrees*.017453292519943295);
        nearGain=std::clamp((35-cm)/35.,0.,1.);
        shade=std::clamp(.67*(1-axis)+.0035*(cm-24),0.,.86);
        if(spatial)nearGain=shade=0;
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
    // Up to 3 seconds + 10 ms stereo spread and interpolation at 768 kHz.
    static constexpr unsigned length=2311682,span=32768;
    std::vector<float> lines=std::vector<float>(length+4*span);
    unsigned pos=0,written=0,cursor=0,tap[4]{};
    double rate=0,damp[4]{},reflect=0,goalReflect=0,delay=0,goalDelay=0,feedbackGain=0,goalFeedback=0;
    double mix=0,verb=0,goalMix=0,goalVerb=0,slew=0,filter=0,repeat=0;
    double read(unsigned n)const{return n>written?0:lines[(pos+length-n)%length];}
    RoomIR ir;
public:
    void clear(){
        ir.clear();
        pos=written=cursor=0;repeat=0;
        std::fill_n(damp,4,0.);
    }
    void setup(double sr,const Settings& fx,double bpm=120,bool syntheticRoom=true){
        ir.setup(sr,fx,fx.get(bypass)>0||!syntheticRoom);
        bool init=rate!=sr;
        if(init){
            rate=sr;clear();
            slew=pole(20,sr);filter=pole(5400,sr);
            constexpr double delays[]={.0217,.0263,.0319,.0401};
            for(unsigned j=0;j<4;j++)tap[j]=unsigned(std::clamp(sr*delays[j],1.,double(span-1)));
        }
        constexpr double beats[]={0,.25,1./3,.5,.75,1};
        double division=beats[int(fx.global[syncNote])];
        if(!std::isfinite(bpm)||bpm<=0)bpm=120;
        double seconds=division?60*division/std::clamp(bpm,20.,400.):fx.get(timeMs)*.001;
        goalDelay=std::clamp(seconds*sr,1.,double(length-2)-.010*sr);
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
        ir.add(input,l,r);
        if(!goalMix&&!goalVerb&&mix<1.e-7&&verb<1.e-7){
            if(written){pos=written=cursor=0;repeat=0;std::fill_n(damp,4,0.);}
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
    pm::model::Options options;
    pm::model::Player player;
    pm::model::VoiceField emitters[N];
    pm::model::ImportedIR measured;
    pm::model::Spectrum spectrum;
    Insert splitA[N]{},splitB[N]{};
    double capsuleA[N]{},capsuleB[N]{};
    bool physical(unsigned i)const{return options.enabled(pm::model::sources)||Recording::physical(i);}
    pm::model::Gesture perform(unsigned i,bool instrumentOwned=false){
        auto g=player.hit(options,i,rate);
        auto& e=emitters[i];
        e.response.latch(options,i,rate>0?rate:48000,g,instrumentOwned);
        e.timing=g.late*.001*rate;
        return g;
    }
    void returns(double x,double& l,double& r){
        wet.add(x,l,r);measured.add(x,l,r);
    }
    void monitor(double x){++player.time;spectrum.push(x,rate,options);}
    Channel channels[N]{},secondMic[N]{};
    acoustic::Array<N> field,other;
    Insert inserts[N]{};
    struct Mix {double a=1,b=0,wantA=1,wantB=0;bool fresh=true;};
    Mix mix[N]{};
    Returns wet;
    double rate=0,bpm=120,smooth=0,maximum=0,recovery=0,trim[2*N+1]{};
    void reset(unsigned i){
        emitters[i].clear();splitA[i]={};splitB[i]={};capsuleA[i]=capsuleB[i]=0;
        channels[i]={};secondMic[i]={};inserts[i]={};mix[i]={};
        field.input[i]=acoustic::Pickup{};other.input[i]=acoustic::Pickup{};
    }
    void clear(){
        for(unsigned i=0;i<N;i++)reset(i);
        player={};measured.reset();spectrum.fill=0;std::fill_n(options.v+pm::model::fields,pm::model::bands+1,0.f);
        wet.clear();std::fill_n(trim,2*N+1,1.);rate=0;
    }
    void begin(double sr){
        if(rate!=sr){clear();rate=sr;smooth=pole(30,sr);recovery=pole(2,sr);}
        maximum=!get(bypass)&&global[ceiling]<0?amplitude(global[ceiling]):0;
        wet.setup(sr,*this,bpm,!options.instrumentOwned||!options.enabled(pm::model::customIR));
        measured.begin(options,sr,get(bypass)>0,options.instrumentOwned?global[impulse]:-1);
        for(unsigned j=0;j<N;++j)emitters[j].response.update(options,j,sr);
    }
    // A linked, zero-lookahead sample peak limiter at each output pair.
    void limit(double& l,double& r,unsigned pair=N){
        if(!maximum){trim[pair]=1;return;}
        double peak=std::max(std::abs(l),std::abs(r));
        auto& gain=trim[pair];
        gain=std::min(peak>maximum?maximum/peak:1.,gain+recovery*(1-gain));
        l*=gain;r*=gain;
    }
    void emit(unsigned i,const acoustic::Scene& scene){
        field.input[i].emit(scene);other.input[i].emit(scene);
    }
    void prepare(unsigned i,int model,double cm,double degrees,double gain=1,int source=-1,double speed=343){
        unsigned j=source<0?i:unsigned(source);
        auto s=slot[j];
        auto& a=field.input[i];auto& b=other.input[i];
        a.place(place(j,false),rate,cm,degrees,speed);
        b.place(place(j,true),rate,s[cmB],s[angleB],speed);
        a.align=b.align=s[alignTime]&&(s[polarA]||options.enabled(pm::model::sources))&&s[polarB];
        model=std::clamp(model,0,3);
        channels[i].setup(rate,model,cm,degrees,*this,trims[model]*gain,s[polarA]||options.enabled(pm::model::sources));
        int secondModel=int(s[modelB]);
        secondMic[i].setup(rate,secondModel,s[cmB],s[angleB],*this,trims[secondModel],true);
        auto& m=mix[i];
        m.wantA=s[muteA]?0:amplitude(s[levelA]);
        m.wantB=s[muteB]||!s[polarB]?0:amplitude(s[levelB])*(s[invertB]?-1:1);
        if(m.fresh){m.a=m.wantA;m.b=m.wantB;m.fresh=false;}
        inserts[i].setup(rate,*this,get(bypass)>0);
        if(options.split()){
            splitA[i].setup(rate,*this,get(bypass)>0);splitB[i].setup(rate,*this,get(bypass)>0);
        }
    }
    void prepareAll(double sr){
        begin(sr);
        double gain=(slot[0][polarA]||options.enabled(pm::model::sources))?1:(.6+.4*std::cos(.017453292519943295*get(angle)))*std::sqrt(44./(20+get(distance)));
        for(unsigned i=0;i<N;i++)prepare(i,int(get(microphone)),get(distance),get(angle),gain,0);
    }
    pm::model::Emission source(unsigned i,double x,pm::model::Emission parts={}){
        parts.body+=x-parts.sum();
        return options.kind!=pm::model::legacy?emitters[i].prepare(parts):parts;
    }
    double process(unsigned i,double x,pm::model::Emission parts={},double crossA=0,double crossB=0,bool prepared=false){
        auto& m=mix[i];
        auto& a=field.input[i];auto& b=other.input[i];
        auto& e=emitters[i];
        const bool spatial=options.enabled(pm::model::sources);
        const bool activeB=b.goal||(!spatial&&b.mix>0)||std::abs(m.b)>1.e-8;
        if(!prepared)parts=source(i,x,parts);
        x=parts.sum();
        double first=x,second=x;
        if(spatial){
            e.a.setup(a);
            if(activeB)e.b.setup(b);
            else if(e.b.valid){e.b.reset();m.b=0;}
            first=e.a.render(parts,a.align?&e.b:nullptr);
            if(activeB)second=e.b.render(parts,b.align?&e.a:nullptr);
            if(a.valid||b.valid)a.valid=b.valid=0;
        }else{
            if(e.a.valid){e.a.reset();e.b.reset();}
            first=field.process(i,x,&b);
            if(activeB)second=other.process(i,x,&a);
        }
        first+=crossA;second+=crossB;
        double one=channels[i].process(first)*follow(m.a,m.wantA,smooth);
        double two=activeB?secondMic[i].process(second)*follow(m.b,m.wantB,smooth):0;
        if(options.split()){
            capsuleA[i]=splitA[i].process(one,one);
            capsuleB[i]=splitB[i].process(two,two);
        }
        return inserts[i].process(one+two,x);
    }
};
} // namespace pm::dsp::studio
