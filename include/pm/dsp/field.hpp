// SPDX-License-Identifier: MIT
#pragma once
#include "acoustics.hpp"
#include "modelling.hpp"
#include <vector>

namespace pm::model {
// Each source has its own signal and directivity. Unlike a spectral split of
// a mono signal, a shell mode and a contact may overlap in frequency.
struct FieldPath {
    static constexpr unsigned span=8192;
    std::vector<float> line=std::vector<float>(span);
    acoustic::Ray now[4]{},goal[4]{};
    double bass[4]{},mid[4]{},slow=0,fast=0,slew=0;
    unsigned valid=0,cursor=0,epoch=1;
    std::vector<unsigned> stamps=std::vector<unsigned>(span);
    void add(unsigned index,double x){
        index&=span-1;
        if(stamps[index]!=epoch){line[index]=0;stamps[index]=epoch;}
        line[index]+=float(x);
    }
    acoustic::Scene last{};
    acoustic::Placement where{};
    double rate=0,angle=0,distance=0,speed=0;
    void reset(){
        valid=0;rate=0;++epoch;
        std::fill_n(bass,4,0.);std::fill_n(mid,4,0.);
    }
    void setup(const acoustic::Pickup& p){
        using namespace acoustic;
        if(p.scene==last&&p.placement==where&&p.cm==distance&&p.angle==angle&&p.rate==rate&&p.speed==speed)return;
        last=p.scene;where=p.placement;distance=p.cm;angle=p.angle;rate=p.rate;speed=p.speed;
        Capsule capsule(where,angle);
        Vec mic=capsule.radial*(distance+capsule.surface(last.half));
        // Offset the radiating shell from the main plate and the aperture.
        Vec center=last.body.position*.38;
        Source shell{center+Vec{last.half.x*.73,0,0},{1,0,0}};
        Source plate{center+last.contact.normal*(last.half.y*.35),last.contact.normal};
        Source e[]={last.contact,plate,shell,last.body};
        for(int j=0;j<4;++j){
            goal[j]=Ray::trace(e[j],mic,capsule.back,where.type(),rate,speed);
            if(!valid)now[j]=goal[j];
        }
        slow=p.slow;fast=p.fast;slew=p.slew;
    }
    double render(Emission e,const FieldPath* align){
        double v[]={e.contact,e.body,e.shell,e.port};
        for(unsigned j=0;j<4;++j){
            auto t=goal[j];
            if(align)t.delay=std::max(t.delay,align->goal[j].delay);
            auto& r=now[j];
            if(!valid)r=t;
            r.approach(t,slew);
            bass[j]+=slow*(v[j]-bass[j]);mid[j]+=fast*(v[j]-mid[j]);
            if(std::abs(bass[j])<1.e-21)bass[j]=0;
            if(std::abs(mid[j])<1.e-21)mid[j]=0;
            double y=r.bass*bass[j]+r.mid*(mid[j]-bass[j])+r.treble*(v[j]-mid[j]);
            double d=std::clamp(r.delay,0.,double(span-2));
            unsigned k=unsigned(d);
            add(cursor+k,y*(1-(d-k)));
            add(cursor+k+1,y*(d-k));
        }
        // After reset suppress stale arrivals without clearing a long buffer.
        float result=stamps[cursor]==epoch?line[cursor]:0;line[cursor]=0;
        cursor=(cursor+1)&(span-1);valid=1;
        return result;
    }
};
struct VoiceField {
    FieldPath a,b;
    Response response;
    double timing=0,last=0;
    std::vector<Emission> delay=std::vector<Emission>(4096);
    unsigned pos=0,filled=0;
    void clear(){
        a.reset();b.reset();filled=pos=0;last=timing=0;response={};
    }
    Emission prepare(Emission in){
        auto& p=response;
        last+=p.contactPole*(in.contact-last);
        if(std::abs(last)<1.e-22)last=0;
        in.contact=last;
        delay[pos]=in;
        unsigned n=std::clamp(int(timing),0,4095);
        Emission x=n<=filled?delay[(pos-n)&4095]:Emission{};
        int gap=p.gap+int(n);
        if(gap<=int(filled))x.contact+=p.bounce*delay[(pos-gap)&4095].contact;
        filled=std::min(4095u,filled+1);pos=(pos+1)&4095;
        return x;
    }
};
} // namespace pm::model
