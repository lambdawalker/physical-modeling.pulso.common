// SPDX-License-Identifier: MIT
#pragma once
#include "controls.hpp"

namespace pm::ui {
// Compact pad by the piano and a precision view in the parameter panel.
// Both views edit the same target. X increases rightward, Y upward.
struct PointPad {
    struct Axis {
        int id,depth;
        float value,amount;
        int cc,depthCC;
        int low=0,high=127;
        double normal()const{return std::clamp((double(value)-low)/(high-low),0.,1.);}
    };
    struct Data { int part,shapeId,shape; Axis x,y; };
    bool open=false,large=false;
    int drag=-1,part=0;
    bool shortView=false;
    static constexpr Rect compact{85,673,122,106},expand{173,732,33,25},close{1056,85,34,30};
    constexpr Rect panel()const{return {660,74,444,shortView?436:498};}
    constexpr Rect area(bool big)const{
        if(!big)return {86,674,83,83};
        // A single scale keeps equal spreads circular in either panel height.
        const int side=panel().h-141;
        return {panel().cx()-side/2,panel().y+127,side,side};
    }
    constexpr Rect plotArea(bool big)const{return area(big).inset(big?12:5);}
    static constexpr Rect number(int i){return {85+61*i,758,61,20};}
    static constexpr Rect shape(int i,bool big){
        return big?Rect{937+52*i,85,48,30}:Rect{173,674+29*i,33,25};
    }
    const char* tooltip(int x,int y,bool big)const{
        if(big&&close.contains(x,y))return "Close surface point editor";
        if(!big&&expand.contains(x,y))return "Expand surface point editor";
        if(shape(0,big).contains(x,y))return "Use elliptical strike variation";
        if(shape(1,big).contains(x,y))return "Use rectangular strike variation";
        return "";
    }
    static constexpr Rect box(int i){return {674+i*211,125,205,66};}
    static constexpr Rect slider(int i){return {box(i).x+9,158,127,27};}
    static constexpr Rect amount(int i){return {box(i).x+139,158,62,27};}
    static constexpr Rect badge(int i){return {box(i).x+149,132,49,21};}
    static Track track(Rect r){return {r.x+6,r.x+r.w-7};}
    static void outline(theme::Brush& g,int mode,int x,int y,double rx,double ry,Rect clip,
                        unsigned color,bool icon=false){
        const int right=clip.x+clip.w-1,bottom=clip.y+clip.h-1;
        auto line=[&](double a,double b,double c,double d){
            auto X=[&](double v){return x+int(std::lround(v*rx));};
            auto Y=[&](double v){return y+int(std::lround(v*ry));};
            int x0=X(a),y0=Y(b),x1=X(c),y1=Y(d);
            if(std::max(x0,x1)<clip.x||std::min(x0,x1)>right||
               std::max(y0,y1)<clip.y||std::min(y0,y1)>bottom)return;
            g.line(std::clamp(x0,clip.x,right),std::clamp(y0,clip.y,bottom),
                   std::clamp(x1,clip.x,right),std::clamp(y1,clip.y,bottom),color,icon?1.5:2);
        };
        if(rx<1||ry<1){
            if(rx>=1)line(-1,0,1,0);
            if(ry>=1)line(0,-1,0,1);
            return;
        }
        int n=icon?4:std::clamp(int(std::max(rx,ry)*.25),5,96);
        if(mode==1){
            for(int k=0;k<n;++k)for(int side:{-1,1}){
                double a=2.*k/n-1,b=a+1./n;
                line(a,side,b,side);line(side,a,side,b);
            }
        }else{
            double step=6.283185307179586/(4*n);
            for(int k=0;k<4*n;++k){
                double a=k*step,b=a+.53*step;
                line(std::cos(a),std::sin(a),std::cos(b),std::sin(b));
            }
        }
    }
    void paint(theme::Brush& g,const Entry& input,Data d,bool big=false)const{
        using namespace theme;
        if(big){
            g.frame(panel(),surface,12);
            g.text(678,105,"SURFACE POINT  ·  X / Y",sand,bold);
            g.button(close,"X");
        }else{
            g.frame(expand,open?teal:raised,5);
            unsigned inkColor=open?ink:paper;
            int x=expand.cx(),y=expand.cy();
            g.line(x-5,y+5,x+5,y-5,inkColor);
            g.line(x-2,y-5,x+5,y-5,inkColor);g.line(x+5,y-5,x+5,y+2,inkColor);
        }
        for(int i=0;i<2;i++){
            auto r=shape(i,big);
            g.fill(r,d.shape==i?teal:raised,5);
            outline(g,i,r.cx(),r.cy(),big?9:7,big?7:5,r,d.shape==i?ink:sand,true);
        }
        char text[48];
        for(int i=0;i<2;i++){
            const auto& v=i?d.y:d.x;
            auto b=box(i);
            Rect r=big?Rect{b.x+5,b.y+6,73,23}:number(i);
            if(big){
                g.frame(b,0x181e22,8);
                if(v.cc>=0){
                    std::snprintf(text,sizeof text,"CC %d",v.cc);
                    g.center({b.x+80,b.y+7,66,21},text,amber);
                }
                input.badge(g,badge(i),v.depth,v.depthCC);
                auto t=track(slider(i));int y=slider(i).cy();
                g.fill({t.left,y-3,t.right-t.left,6},edge,3);
                int u=t.pixel(v.amount*.01);
                if(u>t.left)g.fill({t.left,y-3,u-t.left,6},teal,3);
                g.fill({u-7,y-7,14,14},teal,7);g.fill({u-4,y-4,8,8},well,4);
                std::snprintf(text,sizeof text,"±%.0f%%",double(v.amount));
                if(input.editing(v.depth,Entry::Value))input.field(g,amount(i),text,teal);
                else g.center(amount(i),text,teal,mono);
            }
            std::snprintf(text,sizeof text,"%c %.0f",i?'Y':'X',double(v.value));
            if(input.editing(v.id,Entry::Value))input.field(g,r,text,amber);
            else g.center(r,text,amber,big?mono:smallBold);
        }
        auto r=area(big),plot=plotArea(big);
        g.frame(r,well,big?10:5);
        int w=plot.w-1,h=plot.h-1;
        for(int j=1;j<(big?4:2);j++){
            int dx=j*w/(big?4:2),dy=j*h/(big?4:2);
            g.fill({plot.x+dx,plot.y,1,h},edge);
            g.fill({plot.x,plot.y+dy,w,1},edge);
        }
        int x=plot.x+int(std::lround(d.x.normal()*w)),y=plot.y+h-int(std::lround(d.y.normal()*h));
        double rx=w*d.x.amount*.01,ry=h*d.y.amount*.01;
        if(rx>0||ry>0){
            if(rx>0&&ry>0){
                for(int row=plot.y;row<=plot.y+h;++row){
                    double v=(row-y)/ry;
                    if(std::abs(v)>1)continue;
                    int dx=int(rx*(d.shape==1?1:std::sqrt(std::max(0.,1-v*v))));
                    int lo=std::max(plot.x,x-dx),hi=std::min(plot.x+w,x+dx);
                    g.fill({lo,row,hi-lo+1,1},0x123330);
                }
                if(big){
                    int x0=std::max(plot.x,x-int(rx)),x1=std::min(plot.x+w,x+int(rx));
                    int y0=std::max(plot.y,y-int(ry)),y1=std::min(plot.y+h,y+int(ry));
                    g.line(x0,y,x1,y,0x379589);g.line(x,y0,x,y1,0x379589);
                }
            }
            outline(g,d.shape,x,y,rx,ry,plot,teal);
        }
        int radius=big?12:5;
        g.fill({x-radius,y-radius,2*radius,2*radius},amber,radius);
        radius-=big?3:2;
        g.fill({x-radius,y-radius,2*radius,2*radius},well,radius);
        if(big)g.fill({x-3,y-3,6,6},amber,3);
    }
    template<class Write>bool move(int x,int y,Data d,Write write)const{
        if(drag<0)return false;
        if(drag==0){
            auto r=plotArea(large);
            auto update=[&](const Axis& v,double u){
                write(v.id,float(std::round(v.low+u*(v.high-v.low))));
            };
            update(d.x,Track{r.x,r.x+r.w-1}.fraction(x));
            update(d.y,Track{r.y+r.h-1,r.y}.fraction(y));
        }else write(drag==1?d.x.depth:d.y.depth,float(std::round(100*track(slider(drag-1)).fraction(x))));
        return true;
    }
    template<class Write>bool down(int x,int y,bool right,Data d,Entry& input,Write write){
        drag=-1;
        large=open&&panel().contains(x,y);
        if(!large&&!compact.contains(x,y))return false;
        part=d.part;input.cancel();
        if(expand.contains(x,y)||close.contains(x,y)){open=!open;return true;}
        for(int i=0;i<2;++i)if(shape(i,large).contains(x,y)){
            write(d.shapeId,i);return true;
        }
        for(int i=0;i<2;i++){
            auto& axis=i?d.y:d.x;
            if(large){
                if(slider(i).contains(x,y)){
                    if(right)write(axis.depth,0);
                    else {drag=i+1;move(x,y,d,write);}
                    return true;
                }
                if(amount(i).contains(x,y)){input.begin(axis.depth,Entry::Value,{"%"});return true;}
                if(badge(i).contains(x,y)){input.begin(axis.depth,Entry::Controller);return true;}
            }
            if((large?box(i):number(i)).contains(x,y)){input.begin(axis.id,Entry::Value);return true;}
        }
        if(area(large).contains(x,y)){
            if(right){
                write(d.x.id,std::round((d.x.low+d.x.high)*.5f));
                write(d.y.id,std::round((d.y.low+d.y.high)*.5f));
            }else{drag=0;move(x,y,d,write);}
        }
        return true;
    }
};
}
