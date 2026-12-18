// SPDX-License-Identifier: MIT
#pragma once
// Per-window software renderer shared by SDL and the portable VST3 editor.
// Include after the product's Panel, mesh aliases, fonts and stb_truetype.
// Rack editors populate the pose here. Hand drums prepare it before paint().
template<bool PreparePose>
struct PulsoSoftwareCanvas final : ui::Painter {
    double density=1;
    int pixel(double v){return int(std::lround(v*density));}
    template<class T>struct Buffer {
        std::vector<T> data;
        int w=0,h=0;
        void resize(int width,int height){
            w=width;h=height;data.resize(size_t(w)*h);
        }
        T* operator[](int y){return data.data()+size_t(y)*w;}
    };
    Buffer<uint32_t> screen,under,backdrop;
    Buffer<float> depth;
    Buffer<int8_t> picks;

    struct Face {
        stbtt_fontinfo info{};
        struct Glyph{int x,y,w,h;double advance;std::vector<unsigned char> mask;};
        Glyph glyphs[95];
        int size;
        Face(const unsigned char* data,int points):size(points){stbtt_InitFont(&info,data,0);}
        void rebuild(double density){
            float scale=stbtt_ScaleForMappingEmToPixels(&info,float(size*density));
            for(int i=0;i<95;i++){
                Glyph& g=glyphs[i];int right,bottom,advance;
                stbtt_GetCodepointBitmapBox(&info,i+32,scale,scale,&g.x,&g.y,&right,&bottom);
                g.w=right-g.x;g.h=bottom-g.y;
                stbtt_GetCodepointHMetrics(&info,i+32,&advance,nullptr);
                g.advance=advance*scale;
                g.mask.resize(g.w*g.h);
                if(!g.mask.empty())stbtt_MakeCodepointBitmap(&info,g.mask.data(),g.w,g.h,g.w,scale,scale,i+32);
            }
        }
    };
    Face faces[5]={{regularFont,ui::sizes[ui::regular]},{heavyFont,ui::sizes[ui::bold]},
                  {monoFont,ui::sizes[ui::mono]},{heavyFont,ui::sizes[ui::title]},
                  {heavyFont,ui::sizes[ui::smallBold]}};
    Mesh mesh;
    static unsigned blend(unsigned bg,unsigned fg,int alpha){
        unsigned result=0;
        for(int b=0;b<24;b+=8)
            result|=((((bg>>b)&255)*(255-alpha)+((fg>>b)&255)*alpha+127)/255)<<b;
        return result;
    }
    // Fill each straight span in one pass. Only the curved edges need coverage.
    void fill(ui::Rect r,unsigned color,int radius=0) override {
        if(r.w<=0||r.h<=0)return;
        int x0=pixel(r.x),x1=pixel(r.x+r.w),y0=pixel(r.y),y1=pixel(r.y+r.h);
        double rad=std::min(radius*density,.5*std::min(x1-x0,y1-y0));
        for(int y=std::max(0,y0);y<std::min(y1,screen.h);y++){
            double dy=rad-std::min(y-y0,y1-1-y)-.5;
            double inset=dy>0?rad-std::sqrt(rad*rad-dy*dy):0;
            int cut=int(std::ceil(inset));
            int left=x0+cut,right=x1-cut;
            if(left<right&&right>0&&left<screen.w)
                std::fill(screen[y]+std::max(0,left),screen[y]+std::min(screen.w,right),color);
            if(cut){
                int alpha=int(255*(cut-inset));
                for(int x:{left-1,right})if(x>=0&&x<screen.w)screen[y][x]=blend(screen[y][x],color,alpha);
            }
        }
    }
    void line(int x,int y,int x2,int y2,unsigned color,double weight=1.5) override {
        double dx=(x2-x)*density,dy=(y2-y)*density,r=weight*density*.5+.5;
        int pad=int(std::ceil(r));
        for(int j=std::max(0,pixel(std::min(y,y2))-pad);j<std::min(screen.h,pixel(std::max(y,y2))+pad);j++)
            for(int i=std::max(0,pixel(std::min(x,x2))-pad);i<std::min(screen.w,pixel(std::max(x,x2))+pad);i++){
                double u=i+.5-x*density,v=j+.5-y*density;
                double t=std::clamp((u*dx+v*dy)/std::max(.0001,dx*dx+dy*dy),0.,1.);
                double a=r-std::hypot(u-t*dx,v-t*dy);
                if(a>0)screen[j][i]=blend(screen[j][i],color,int(255*std::min(1.,a)));
            }
    }
    int measure(const char* s,ui::Type type) override {
        double w=0;
        for(;*s;s++)if(*s>=32&&*s<=126)w+=faces[type].glyphs[*s-32].advance;
        return int(std::lround(w/density));
    }
    void text(int x,int y,const char* s,unsigned color,ui::Type type=ui::regular) override {
        double cursor=x*density;
        int baseline=pixel(y);
        for(;*s;s++){
            if(*s<32||*s>126)continue;
            auto& g=faces[type].glyphs[*s-32];
            int start=int(std::lround(cursor))+g.x;
            for(int j=0;j<g.h;j++){
                int py=baseline+g.y+j;
                if(py<0||py>=screen.h)continue;
                for(int i=0;i<g.w;i++){
                    unsigned a=g.mask[j*g.w+i];
                    if(!a||start+i<0||start+i>=screen.w)continue;
                    auto& p=screen[py][start+i];
                    p=blend(p,color,a);
                }
            }
            cursor+=g.advance;
        }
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
        for(unsigned i=0;i<mesh.triangles.size();i+=3){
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
                depth[y][x]=z;picks[y][x]=mesh.articulation(i);
                unsigned rgb=0;
                for(int k=0;k<24;k+=8)rgb=(rgb<<8)|unsigned(((a.color>>k)&255)*(1-u-v)+((b.color>>k)&255)*u+((c.color>>k)&255)*v);
                screen[y+oy][x+ox]=rgb;
            }
        }
    }
    void paint(Canvas canvas,Workshop& wk,Pose& pose,int active,bool threeD){
        if(screen.data.empty()||density!=canvas.scale())resize(canvas.scale());
        wk.background(*this,active,threeD);
        if(threeD&&!wk.picking){
            if constexpr(PreparePose)wk.scene(pose);
            scene(pose);
        }
        wk.draw(*this,pose,active>=0&&active!=4,threeD);
        float alpha=wk.opacity();
        if(alpha>0){
            auto r=ui::caption;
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
