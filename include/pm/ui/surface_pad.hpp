// SPDX-License-Identifier: MIT
#pragma once
#include "surface_map.hpp"
#include "controls.hpp"
#include <optional>
namespace pm::ui {
// Callback-only local audition/draft widget. It never owns host parameter IDs.
struct SurfacePad {
    enum Event {Position,Face,Variation,Rotation,Shape,Audition};
    struct State {execution::Surface geometry{};int face=0,count=1;double x=64,y=64,vx=0,vy=0,rotation=0;bool rectangle=false;};
    Rect box{};bool physical=true,settings=false;
    int drag=-1,originX=0,originY=0;double originA=0,originB=0;
    Rect plot()const {int size=std::max(1,std::min(box.w-80,box.h-4));return {box.x+(box.w-size)/2,box.y+(box.h-size)/2,size,size};}
    Rect tool(int i)const{return {box.x,box.y+i*34,30,30};}
    Rect face(int i)const{return {box.x+box.w-30,box.y+i*34,30,30};}
    Rect hitButton()const{return {box.x+box.w-30,box.y+box.h-30,30,30};}
    // The compact dock has two 30 px tool rails. Keep the close target
    // entirely in the header, above both the labels and the dial hit areas.
    Rect popup()const{
        const int w=std::min(366,box.w-72),h=std::min(156,box.h-2);
        return {box.cx()-w/2,box.y+std::min(10,(box.h-h)/2),w,h};
    }
    Rect closeBox()const{
        auto r=popup();
        return {r.x+r.w-31,r.y+7,24,24};
    }
    Rect dialLabel(int i)const{
        auto r=popup();
        const int padding=r.w<210?8:14;
        const int width=(r.w-2*padding)/3;
        return {r.cx()-width*3/2+i*width,r.y+40,width,16};
    }
    Dial dial(int i)const{
        auto r=popup(),label=dialLabel(i);
        int size=std::min({48,label.w-6,r.h-92});
        return {{label.cx()-size/2,label.y+label.h+2,size,size},
                {label.x+1,r.y+r.h-30,label.w-2,21},{}};
    }
    const char* tooltip(int x,int y,const char* play="Audition strike")const{
        if(!box.contains(x,y))return "";
        if(settings&&popup().contains(x,y))return closeBox().contains(x,y)?"Close variation settings":"";
        if(tool(0).contains(x,y))return "Use elliptical strike variation";
        if(tool(1).contains(x,y))return "Use rectangular strike variation";
        if(tool(2).contains(x,y))return settings?"Close variation settings":"Edit strike variation";
        if(tool(3).contains(x,y))return physical?"Show square coordinate map":"Show physical surface";
        if(hitButton().contains(x,y))return play;
        return "";
    }
    // Map only the playable surface. Holes, padding and controls fall back
    // to the current target, unlike a captured drag which clips to the edge.
    std::optional<SurfaceMap::Point> target(int x,int y,const State& s)const{
        auto p=plot();
        if(!p.contains(x,y)||(settings&&popup().contains(x,y)))return {};
        SurfaceMap map{s.geometry,physical};
        double u=(x-p.x)/double(std::max(1,p.w-1)),v=1-(y-p.y)/double(std::max(1,p.h-1));
        if(!map.contains(u,v))return {};
        return map.inverse(u,v);
    }
    // Preview can be composited after the cached panels at display density.
    struct Dot {
        int x=0,y=0,r=0;
        Rect bounds()const{return r?Rect{x-r-3,y-r-3,2*r+7,2*r+7}:Rect{};}
        void paint(theme::Brush& g)const{
            if(!r)return;
            g.fill({x-r,y-r,2*r+1,2*r+1},0xbfc4c8,r);
            g.arc(x,y,r+1,0,SurfaceMap::tau,0x23282b,1);
        }
    };
    Dot dot(const State& state,SurfaceMap::Point point,double pulse)const{
        const auto p=plot();
        const auto q=SurfaceMap{state.geometry,physical}.forward(point.x,point.y);
        return {p.x+int(std::lround(q.x*(p.w-1))),p.y+int(std::lround((1-q.y)*(p.h-1))),3+int(std::lround(pulse))};
    }
    struct Marker {
        std::optional<SurfaceMap::Point> preview;
        double pulse=0,impact=0;
    };
    void paint(theme::Brush& g,const State& s)const {paint(g,s,{});}
    void paint(theme::Brush& g,const State& s,Marker marker)const {
        using namespace theme;auto p=plot();SurfaceMap map{s.geometry,physical};
        double a=s.rotation*.017453292519943295,c=std::cos(a),sn=std::sin(a);
        for(int y=0;y<p.h;y++){
            int start=0;unsigned last=0;
            for(int x=0;x<=p.w;x++){
                unsigned color=0;double u=x/double(std::max(1,p.w-1)),v=1-y/double(std::max(1,p.h-1));
                if(x<p.w&&map.contains(u,v)){
                    auto q=map.inverse(u,v);double dx=q.x-s.x/127,dy=q.y-s.y/127;if(physical&&s.geometry.shape==execution::SurfaceShape::annulus)dx-=std::round(dx);
                    double rx=s.vx*.01,ry=s.vy*.01,px=dx*c+dy*sn,py=dy*c-dx*sn;
                    bool varied=rx>0&&ry>0&&(s.rectangle?std::max(std::abs(px)/rx,std::abs(py)/ry)<=1:px*px/(rx*rx)+py*py/(ry*ry)<=1);
                    double e=1./std::max(1,p.w-1);bool edgePixel=!map.contains(u-e,v)||!map.contains(u+e,v)||!map.contains(u,v-e)||!map.contains(u,v+e);
                    bool grid=(q.x>0&&q.x<1&&std::abs(q.x*4-std::round(q.x*4))<2./p.w)||(q.y>0&&q.y<1&&std::abs(q.y*4-std::round(q.y*4))<2./p.h);color=edgePixel?edge:varied?0x20695e:grid?0x333b3b:well;
                }
                if(color!=last){if(last)g.fill({p.x+start,p.y+y,x-start,1},last);start=x;last=color;}
            }
        }
        auto mark=[&](SurfaceMap::Point q,bool preview){
            int x=p.x+int(std::lround(q.x*(p.w-1))),y=p.y+int(std::lround((1-q.y)*(p.h-1)));
            bool active=preview==marker.preview.has_value();
            double wave=active?marker.pulse:0;
            if(preview){
                Dot{x,y,3+int(std::lround(wave))}.paint(g);
            }else g.arc(x,y,5+int(std::lround(2*wave)),0,SurfaceMap::tau,amber,2+wave);
            if(active&&marker.impact>0)
                g.arc(x,y,8+int(9*(1-marker.impact)),0,SurfaceMap::tau,amber,2.5*marker.impact);
        };
        mark(map.forward(s.x/127,s.y/127),false);
        if(marker.preview)mark(map.forward(marker.preview->x,marker.preview->y),true);
        for(int i=0;i<4;i++)g.button(tool(i),"",i<2?s.rectangle==bool(i):i==2?settings:physical);
        char value[32];std::snprintf(value,sizeof value,"X %.0f",s.x);g.text(p.x+4,p.y+p.h-5,value,amber,tiny);std::snprintf(value,sizeof value,"Y %.0f",s.y);g.right(p.x+p.w-4,p.y+p.h-5,value,amber,tiny);
        auto setting=tool(2);auto settingColor=settings?ink:sand;g.line(setting.x+8,setting.y+22,setting.x+22,setting.y+8,settingColor,2);g.line(setting.x+14,setting.y+8,setting.x+22,setting.y+8,settingColor,2);g.line(setting.x+22,setting.y+8,setting.x+22,setting.y+16,settingColor,2);
        auto t=tool(0);g.arc(t.cx(),t.cy(),8,0,SurfaceMap::tau,s.rectangle?sand:ink,2);t=tool(1);g.frame({t.cx()-8,t.cy()-6,16,12},s.rectangle?ink:sand,1);g.fill({t.cx()-6,t.cy()-4,12,8},s.rectangle?teal:raised);
        t=tool(3);auto icon=map;icon.physical=true;for(int y=0;y<20;y++)for(int x=0;x<20;x++){double u=x/19.,v=y/19.;if(icon.contains(u,v)&&(!icon.contains(u-1./19,v)||!icon.contains(u+1./19,v)||!icon.contains(u,v-1./19)||!icon.contains(u,v+1./19)))g.fill({t.x+5+x,t.y+24-y,1,1},physical?ink:sand);}
        for(int i=0;i<s.count;i++){char label[16];std::snprintf(label,sizeof label,"S%d",i+1);g.button(face(i),label,i==s.face);}auto hit=hitButton();g.button(hit,"");g.line(hit.x+8,hit.y+23,hit.x+20,hit.y+9,amber,2);g.line(hit.x+15,hit.y+5,hit.x+25,hit.y+14,amber,5);
        if(settings){
            const auto r=popup(),close=closeBox();
            g.frame(r,backgroundColor,7);
            g.text(r.x+11,close.cy()+4,"Strike variation",paper,smallBold);
            g.button(close,"");
            for(int sign:{-1,1})
                g.line(close.cx()-4,close.cy()-4*sign,close.cx()+4,close.cy()+4*sign,paper,1.6);
            g.fill({r.x+9,r.y+36,r.w-18,1},edge);
            const char* labels[]={"X range","Y range","Angle"};
            for(int i=0;i<3;i++){
                g.center(dialLabel(i),labels[i],sand,r.w<210?tiny:smallBold);
                dial(i).paint(g,Entry{},-1,i==0?s.vx:i==1?s.vy:s.rotation,0,i==2?179:100,{i==2?"deg":"%"});
            }
        }
    }
    template<class Write>bool move(int x,int y,const State& s,Write write){
        if(drag<0){return false;}auto p=plot();
        if(drag==0){auto q=SurfaceMap{s.geometry,physical}.inverse((x-p.x)/double(std::max(1,p.w-1)),1-(y-p.y)/double(std::max(1,p.h-1)));write(Position,127*q.x,127*q.y);}
        else if(drag==1)write(Variation,std::clamp(originA+100.*(x-originX)/p.w,0.,100.),std::clamp(originB-100.*(y-originY)/p.h,0.,100.));
        else {double v=std::clamp(originA+(originY-y)*(drag==4?179.:100.)/160,0.,drag==4?179.:100.);if(drag==4)write(Rotation,v,0);else write(Variation,drag==2?v:s.vx,drag==3?v:s.vy);}
        return true;
    }
    template<class Write>bool down(int x,int y,bool right,const State& s,Write write,bool shift=false){
        drag=-1;if(!box.contains(x,y)){settings=false;return false;}
        if(settings&&closeBox().contains(x,y)){settings=false;return true;}
        if(settings&&popup().contains(x,y)){for(int i=0;i<3;i++)if(dial(i).contains(x,y)||dial(i).value.contains(x,y)){drag=2+i;originY=y;originA=i==0?s.vx:i==1?s.vy:s.rotation;return true;}return true;}
        for(int i=0;i<4;i++)if(tool(i).contains(x,y)){if(i<2)write(Shape,i,0);else if(i==2)settings=!settings;else physical=!physical;return true;}
        for(int i=0;i<s.count;i++)if(face(i).contains(x,y)){write(Face,i,0);return true;}
        if(hitButton().contains(x,y)){write(Audition,0,0);return true;}
        if(target(x,y,s)){if(right)write(Audition,0,0);else{drag=shift?1:0;originX=x;originY=y;originA=s.vx;originB=s.vy;move(x,y,s,write);}}return true;
    }
    void up(){drag=-1;}
    template<class Write>bool scroll(int x,int y,double step,const State& s,Write write){if(!settings)return false;for(int i=0;i<3;i++)if(dial(i).contains(x,y)||dial(i).value.contains(x,y)){double value=std::clamp((i==0?s.vx:i==1?s.vy:s.rotation)+(step>0?1:-1),0.,i==2?179.:100.);if(i==2)write(Rotation,value,0);else write(Variation,i==0?value:s.vx,i==1?value:s.vy);return true;}return popup().contains(x,y);}
};
}
