// SPDX-License-Identifier: MIT
#pragma once
#include "../play/execution.hpp"
#include "controls.hpp"
#include "triangles.hpp"
#include <vector>

namespace pm::ui {
// Inverse projection shared by the profile overlay and the pointer. Samples
// live in logical editor pixels, independent of window scale or GPU backend.
struct ExecutionSurface {
    struct Point {float x=0,y=0;int face=-1;};
    struct Pixel {Point p;float depth=1;bool inside=false;};
    std::vector<Pixel> pixels;
    Rect view{};
    int part=-1,anchorX=0,anchorY=0;
    bool visible=false;

    void clear(){part=-1;view={};visible=false;}
    void begin(Rect bounds,int selected){
        view=bounds;part=selected;visible=false;
        pixels.assign(view.w*view.h,Pixel{});
    }
    Point at(int x,int y)const{
        return view.contains(x,y)?pixels[(y-view.y)*view.w+x-view.x].p:Point{};
    }
    static float bipolar(float x){return 64+x*(x<0?64:63);}
    // Rasterize all triangles, including non-playing hardware and other
    // parts. An empty Point still writes depth so we cannot edit through it.
    template<class Vertices,class Map>
    void raster(const Vertices& vertices,std::size_t end,Map map){
        for(std::size_t i=0;i+2<end;i+=3){
            auto a=vertices[i],b=vertices[i+1],c=vertices[i+2];
            int x0=std::max(0,view.w/2+int(std::floor(std::min({a.x,b.x,c.x}))));
            int x1=std::min(view.w-1,view.w/2+int(std::ceil(std::max({a.x,b.x,c.x}))));
            int y0=std::max(0,view.h/2-int(std::ceil(std::max({a.y,b.y,c.y}))));
            int y1=std::min(view.h-1,view.h/2-int(std::floor(std::min({a.y,b.y,c.y}))));
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
                auto& pixel=pixels[y*view.w+x];
                Hit h{i,pixel.depth,0,0};
                if(hitTriangle(a,b,c,x+.5f-view.w/2,view.h/2-y-.5f,i,h)){
                    pixel.depth=h.depth;
                    pixel.p=map(h);
                }
            }
        }
    }
    // Art stores two triangles per playable quad, in emission order. Walk
    // that list once, undoing the perspective used by each model's locate().
    template<class Mesh>
    void patches(const Mesh& mesh,play::Kind kind){
        std::size_t next=0;
        const auto& all=mesh.patches;
        const auto& v=mesh.triangles;
        raster(v,v.size(),[&](Hit h)->Point{
            while(next<all.size()&&all[next].first+6<=h.first)++next;
            if(next==all.size()||all[next].first>h.first||all[next].part!=part)return {};
            auto point=mesh.sample(all[next],h.first,h.u,h.v);
            int face=0;
            if constexpr(requires{point.area;}){
                face=point.area-1;
                if(!face&&kind!=play::Campana)return {bipolar(point.x),bipolar(point.y),face};
            }
            return {127*point.x,127*point.y,face};
        });
    }
    void paint(theme::Brush& g,play::Profile p){
        using namespace play;
        double angle=p[Rotation]*.017453292519943295,c=std::cos(angle),s=std::sin(angle);
        double rx=std::max(.55,double(p[SpreadX])),ry=std::max(.55,double(p[SpreadY]));
        // Work in profile units. A rotated ellipse or rectangle can cross a
        // seam, but must never bleed onto an adjacent face or a hidden part.
        int coverage=0;
        float nearest=25; // Reject hidden points beyond a small screen-sampling tolerance.
        visible=false;
        for(int i=0;i<view.w*view.h;++i){
            auto& q=pixels[i];q.inside=false;
            if(q.p.face!=p[Face])continue;
            float dx=q.p.x-p[X],dy=q.p.y-p[Y],distance=dx*dx+dy*dy;
            if(distance<nearest){
                nearest=distance;visible=true;
                anchorX=view.x+i%view.w;anchorY=view.y+i/view.w;
            }
            if(!p[SpreadX]&&!p[SpreadY])continue;
            double u=(dx*c+dy*s)/rx,v=(dy*c-dx*s)/ry;
            q.inside=p[Shape]?std::max(std::abs(u),std::abs(v))<=1:u*u+v*v<=1;
            coverage+=q.inside;
        }
        // Horizontal runs keep the software and vector backends inexpensive.
        // A translucent interior preserves skin grain, metal and ridges.
        for(int y=0;y<view.h;++y){
            int start=0;
            unsigned last=0;
            for(int x=0;x<=view.w;++x){
                unsigned color=0;
                int i=y*view.w+x;
                if(x<view.w&&pixels[i].inside){
                    bool edge=!x||!y||x+1==view.w||y+1==view.h||
                        !pixels[i-1].inside||!pixels[i+1].inside||
                        !pixels[i-view.w].inside||!pixels[i+view.w].inside;
                    color=edge?(coverage<70?0x007c72:0x56fbe3):0x008a7b;
                }
                if(color!=last){
                    Rect span{view.x+start,view.y+y,x-start,1};
                    if(last==0x008a7b)g.tint(span,last,146);
                    else if(last)g.fill(span,last);
                    start=x;last=color;
                }
            }
        }
        if(!visible)return;
        int x=anchorX,y=anchorY;
        int r=std::min({coverage&&coverage<70?3:5,x-view.x,y-view.y,view.x+view.w-1-x,view.y+view.h-1-y});
        g.fill({x-r,y-r,2*r+1,2*r+1},theme::ink,r);
        r=std::max(0,r-(r>3?2:1));
        g.fill({x-r,y-r,2*r+1,2*r+1},theme::amber,r);
        if(r>=3)g.fill({x-1,y-1,3,3},theme::ink,1);
    }
};
}
