// SPDX-License-Identifier: MIT
#pragma once
// Per-window software renderer shared by SDL and the portable VST3 editor.
// Include after the product's Panel, mesh aliases, fonts and stb_truetype.
// Rack editors populate the pose here. Hand drums prepare it before paint().
#include "software_surface.inc"
#include "web_scene.hpp"
template<bool PreparePose, unsigned (*MapColor)(unsigned) = nullptr>
struct PulsoSoftwareCanvas final : ui::Painter, pm::ui::SoftwareSurface {
    Buffer<uint32_t> under,backdrop;
    Buffer<float> depth;
    Buffer<int8_t> picks;
    Face faces[6]={{regularFont,ui::sizes[ui::regular]},{heavyFont,ui::sizes[ui::bold]},
                  {monoFont,ui::sizes[ui::mono]},{heavyFont,ui::sizes[ui::title]},
                  {heavyFont,ui::sizes[ui::smallBold]},{heavyFont,ui::sizes[ui::tiny]}};
    Mesh mesh;

    static unsigned displayColor(unsigned color){
        if constexpr(MapColor!=nullptr)return MapColor(color);
        return color;
    }
    void fill(ui::Rect r,unsigned color,int radius=0) override {
        fillRect(r,displayColor(color),radius);
    }
    void tint(ui::Rect r,unsigned rgb,int opacity) override {
        tintRect(r,displayColor(rgb),opacity);
    }
    void line(int x,int y,int x2,int y2,unsigned color,double weight=1.5) override {
        stroke(x,y,x2,y2,displayColor(color),weight);
    }
    void arc(int x,int y,int r,double from,double to,unsigned color,double weight) override {
        int n=std::max(1,int(std::ceil((to-from)*r*density*.5)));
        double u=x+r*std::cos(from),v=y+r*std::sin(from);
        for(int j=1;j<=n;++j){
            double a=from+(to-from)*j/n;
            double nextX=x+r*std::cos(a),nextY=y+r*std::sin(a);
            stroke(u,v,nextX,nextY,displayColor(color),weight);
            u=nextX;v=nextY;
        }
    }
    void bitmap(ui::Rect r,const unsigned* pixels) override {
        const int x0=pixel(r.x),y0=pixel(r.y),w=pixel(r.x+r.w)-x0,h=pixel(r.y+r.h)-y0;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(x+x0>=0&&y+y0>=0&&x+x0<screen.w&&y+y0<screen.h)
            screen[y+y0][x+x0]=pixels[std::min(r.h-1,y*r.h/h)*r.w+std::min(r.w-1,x*r.w/w)];
    }
    int measure(const char* s,ui::Type type) override {
        return int(std::lround(faces[type].width(s)/density));
    }
    void text(int x,int y,const char* s,unsigned color,ui::Type type=ui::regular) override {
        drawText(x,y,s,displayColor(color),faces[type]);
    }
    void resize(double scale){
        density=scale;
        screen.resize(pixel(Canvas::width),pixel(Canvas::height));
        for(auto& face:faces)face.rebuild(density);
        backdrop.resize(pixel(W),pixel(H));
        for(int y=0;y<backdrop.h;y++)for(int x=0;x<backdrop.w;x++){
            double t=std::hypot(x-backdrop.w*.49,y-backdrop.h*.41)/(backdrop.w*.6);
            backdrop[y][x]=blend(0x11232a,0x080d10,int(255*std::min(1.,t)));
        }
    }
    // Small depth-buffered viewport. The same projected mesh drives drawing and picking.
    void scene(const Pose& pose){
        mesh.build(pose);
        int width=pixel(W),height=pixel(H),ox=pixel(ui::stage.x),oy=pixel(ui::stage.y);
        depth.resize(width,height);picks.resize(width,height);
        for(auto& v:mesh.triangles){v.x*=float(density);v.y*=float(density);}
        for(int y=0;y<height;y++){
            std::copy_n(backdrop[y],width,screen[y+oy]+ox);
            std::fill_n(depth[y],width,1.f);std::fill_n(picks[y],width,-1);
        }
        for(int overlay=0;overlay<2;overlay++)for(unsigned i=0;i<mesh.triangles.size();i+=3){
            if(((mesh.triangles[i].color>>24)==48)!=overlay)continue;
            auto a=mesh.triangles[i],b=mesh.triangles[i+1],c=mesh.triangles[i+2];
            float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if(fabsf(det)<.001f)continue;
            int x0=std::max(0,int(width/2+std::min({a.x,b.x,c.x})));
            int x1=std::min(width-1,int(width/2+std::max({a.x,b.x,c.x})));
            int y0=std::max(0,int(height/2-std::max({a.y,b.y,c.y})));
            int y1=std::min(height-1,int(height/2-std::min({a.y,b.y,c.y})));
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                float dx=x-width/2-a.x,dy=height/2-y-a.y;
                float u=(dx*(c.y-a.y)-dy*(c.x-a.x))/det;
                float v=((b.x-a.x)*dy-(b.y-a.y)*dx)/det;
                if(u<0||v<0||u+v>1)continue;
                float z=a.z+u*(b.z-a.z)+v*(c.z-a.z);
                if(z>=depth[y][x])continue;
                if(!overlay){depth[y][x]=z;picks[y][x]=mesh.articulation(i);}
                unsigned rgb=0;
                for(int k=0;k<24;k+=8)rgb=(rgb<<8)|unsigned(((a.color>>k)&255)*(1-u-v)+((b.color>>k)&255)*u+((c.color>>k)&255)*v);
                screen[y+oy][x+ox]=overlay?blend(screen[y+oy][x+ox],rgb,48):rgb;
            }
        }
    }
    void paint(Canvas canvas,Workshop& wk,Pose& pose,int active,bool threeD,double renderDensity=0){
        if(pm::ui::browser::sceneOnly){
            if constexpr(PreparePose)wk.scene(pose);
            mesh.build(pose);pm::ui::browser::capture(mesh,ui::stage);
            [&]<class Work>(Work& work){
                if constexpr(requires{work.projectExecution(*this,pose,threeD,false);})work.projectExecution(*this,pose,threeD,false);
            }(wk);
            return;
        }
        const double targetDensity=renderDensity>0?renderDensity:canvas.scale();
        if(screen.data.empty()||density!=targetDensity)resize(targetDensity);
        wk.background(*this,active,threeD);
        if(threeD&&!wk.picking){
            if constexpr(PreparePose)wk.scene(pose);
            [&]<class Work>(const Work& work){
                if constexpr(requires{work.renderPose(pose);})scene(work.renderPose(pose));
                else scene(pose);
            }(wk);
        }
        wk.draw(*this,pose,active>=0&&active!=4,threeD);
        float alpha=wk.opacity();
        if(alpha>0){
            auto r=[&]<class Work>(const Work& work){
                if constexpr(requires{work.captionBounds();})return work.captionBounds();
                else return ui::caption;
            }(wk);
            int x=pixel(r.x),y=pixel(r.y);
            under.resize(pixel(r.x+r.w)-x,pixel(r.y+r.h)-y);
            for(int i=0;i<under.h;i++)std::copy_n(screen[y+i]+x,under.w,under[i]);
            wk.caption(*this);
            for(int i=0;i<under.h;i++)for(int j=0;j<under.w;j++){
                auto& px=screen[y+i][x+j];
                px=blend(under[i][j],px,int(255*alpha));
            }
        }
    }
};
