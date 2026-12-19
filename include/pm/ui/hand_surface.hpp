// SPDX-License-Identifier: MIT
#pragma once
#include "controls.hpp"
#include "hand_take.hpp"
#include "triangles.hpp"
#include "../engines/strike/hand.hpp"

namespace pm::ui {
namespace hand = pm::engines::strike::hand;

struct HandSurface {
    hand::Aim aim{{hand::head,64,64}};
    hand::Location rest{},last{};
    int velocity=108,playedTurn=64,playedSpread=48;
    bool placing=false;
    static constexpr Rect area(int j){return {674+j*140,134,135,33};}
    static constexpr Rect place{674,490,132,35},record{814,490,135,35},fire{957,490,132,35};
    static constexpr Dial dial(int j){
        int x=727+(j%4)*103,y=235+(j/4)*124;
        return {{x-30,y-30,60,60},{x-39,y+32,78,25},{}};
    }
    static constexpr Dial dual(int j,bool depth){
        auto d=dial(j);
        int x=d.knob.cx(),y=d.knob.cy();
        d.knob={x-28,y-28,56,56};
        d.value={depth?x:x-51,y+29,51,22};
        d.ring=depth?2:1;
        return d;
    }
    static constexpr int low(int j){return j==2?1:0;}
    static constexpr int high(int j){return j==7?100:127;}
    int value(int j)const{
        int v[]={aim.point.x,aim.point.y,velocity,aim.turn,rest.x,rest.y,aim.spread};
        return v[j];
    }
    void set(int j,float input){
        int v=std::clamp(int(std::round(std::clamp(input,0.f,127.f))),low(j),high(j));
        if(j<2)aim.position(j,v);
        if(j==2)velocity=v;
        if(j==3)aim.turn=v;
        if(j==4||j==5){
            rest.face=hand::head;
            if(j==4)rest.x=v;else rest.y=v;
        }
        if(j==6)aim.spread=v;
    }
    static const char* areaName(int j,bool bell){
        constexpr const char* drum[]={"Head","Rim","Shell"};
        constexpr const char* metal[]={"Front","Bend","Side"};
        return bell?metal[j]:drum[j];
    }
    void paint(theme::Brush& g,const Entry& input,int first,int pressureId,float pressure,bool bell,const HandTake& take,
               const float* values=nullptr,const int* depths=nullptr)const{
        using namespace theme;
        for(int i=0;i<3;i++)g.button(area(i),areaName(i,bell),aim.point.face==i+1);
        constexpr const char* labels[]={"Strike X","Strike Y","Velocity","Rotation","Damp X","Damp Y","Spread","Pressure"};
        for(int i=0;i<8;i++){
            if(bell&&i>=3&&i<7)continue;
            int var=depths?depths[i]:-1;
            auto d=var>=0?dual(i,false):dial(i);
            if(var>=0)dual(i,true).paint(g,input,var,values[var],0,100,{"%"});
            g.center({d.knob.cx()-50,d.knob.y-19,100,20},labels[i],paper,smallBold);
            d.paint(g,input,i==7?pressureId:first+i,i==7?pressure:value(i),low(i),high(i),
                    i==7?Scale{"%"}:Scale{},-1,i==4||i==5?0xb492fa:amber);
        }
        if(bell){
            g.text(686,351,"X follows the metal",paper,bold);
            g.text(686,377,"Y runs from lip to crown",sand);
        }
        const char* hint=bell?"Strike the bell or right-click to mute":
            placing?"Click a head to place the damping hand":
            aim.point.face==hand::head?"X left to right    /    Y near to far":"X around the drum    /    Y bottom to top";
        g.center({675,422,413,27},hint,sand);
        g.center({675,449,413,26},bell?"Grip changes the ringing tail":"Pressure and release shape the resting hand",muted);
        if(!bell)g.button(place,placing?"Aim strike":"Place damper",placing);
        else g.center(place,"Surface MIDI",sand,smallBold);
        g.button(record,take.status,take.bpm!=0);
        g.button(fire,"Strike",true);
        g.center({675,530,413,24},bell?"Teal target    /    Amber hit":"Teal target    /    Purple damper    /    Amber hit",sand,smallBold);
    }
    template<class Instrument>void pose(Instrument& d,bool preview,bool bell)const{
        auto convert=[&](hand::Location p,auto& marker){
            marker={int(p.face),p.x/127.f,p.y/127.f};
            if(!bell&&p.face==hand::head){
                hand::Disk q(p);marker.x=float(q.x);marker.y=float(q.y);
            }
        };
        convert(d.time<.78f?last:hand::Location{},d.strike);
        convert(preview?aim.point:hand::Location{},d.preview);
        convert(rest,d.rest);
        d.rotation=float((playedTurn-64)*hand::tau/128.);d.spread=playedSpread/127.f;
    }
    template<class Mesh,class Pose>
    static int pick(Mesh& mesh,const Pose& pose,float x,float y,int bell,hand::Location& target){
        target={};
        mesh.capture=true;
        mesh.build(pose);
        auto& v=mesh.triangles;
        Hit hit{0,1,0,0};
        for(std::size_t i=0;i+2<v.size();i+=3)hitTriangle(v[i],v[i+1],v[i+2],x,y,i,hit);
        if(hit.depth>=1)return -1;
        int tag=mesh.articulation(hit.first);
        if(tag>=100)return tag;
        decltype(pose.drums[0].preview) point;
        int part=mesh.locate(hit.first,hit.u,hit.v,point);
        if(part<0)return -1;
        bool disk=part!=bell&&point.area==1;
        auto encode=[&](float q){return hand::byte(disk?64+q*(q<0?64:63):q*127);};
        target={hand::Area(point.area),encode(point.x),encode(point.y)};
        return part;
    }
};
} // namespace pm::ui
