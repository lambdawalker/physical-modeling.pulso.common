// SPDX-License-Identifier: MIT
#pragma once
// Include after stb_truetype. Each editor owns its screen and glyph cache.
#include "geometry.hpp"
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

namespace pm::ui {
struct SoftwareSurface {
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
    Buffer<uint32_t> screen;
    struct Face {
        stbtt_fontinfo info{};
        struct Glyph{int x,y,w,h;double advance;std::vector<unsigned char> mask;};
        // Match the code points included by tools/generate_includes.py.
        static constexpr std::string_view extra[]={"á","·","″","−","±"};
        static constexpr int codes[]={0xe1,0xb7,0x2033,0x2212,0xb1};
        Glyph glyphs[95+std::size(codes)];
        const Glyph& next(std::string_view& text) const {
            unsigned char c=text.front();
            if(c>=128){
                for(unsigned i=0;i<std::size(extra);++i)if(text.starts_with(extra[i])){
                    text.remove_prefix(extra[i].size());
                    return glyphs[95+i];
                }
            }
            text.remove_prefix(1);
            return glyphs[(c>=32&&c<=126?c:'?')-32];
        }
        double width(std::string_view text) const {
            double w=0;
            while(!text.empty())w+=next(text).advance;
            return w;
        }
        int size;
        Face(const unsigned char* data,int points):size(points){stbtt_InitFont(&info,data,0);}
        void rebuild(double density){
            float scale=stbtt_ScaleForMappingEmToPixels(&info,float(size*density));
            for(unsigned i=0;i<std::size(glyphs);i++){
                int code=i<95 ? int(i)+32 : codes[i-95];
                Glyph& g=glyphs[i];int right,bottom,advance;
                stbtt_GetCodepointBitmapBox(&info,code,scale,scale,&g.x,&g.y,&right,&bottom);
                g.w=right-g.x;g.h=bottom-g.y;
                stbtt_GetCodepointHMetrics(&info,code,&advance,nullptr);
                g.advance=advance*scale;
                g.mask.resize(g.w*g.h);
                if(!g.mask.empty())stbtt_MakeCodepointBitmap(&info,g.mask.data(),g.w,g.h,g.w,scale,scale,code);
            }
        }
    };
    static unsigned blend(unsigned bg,unsigned fg,int alpha){
        unsigned result=0;
        for(int b=0;b<24;b+=8)
            result|=((((bg>>b)&255)*(255-alpha)+((fg>>b)&255)*alpha+127)/255)<<b;
        return result;
    }
    // Sample pixel centers so a cropped scene can be presented at its host
    // panel's resolution without nearest-neighbor stair steps.
    static void resample(Buffer<uint32_t>& input,Rect crop,Buffer<uint32_t>& output,int w,int h){
        output.resize(w,h);
        struct Tap { int first,second,weight; };
        auto sample=[](int index,int length,int pixels,int offset){
            const double at=std::clamp((index+.5)*length/pixels-.5,0.,double(length-1));
            const int first=int(at);
            return Tap{offset+first,offset+std::min(first+1,length-1),int(std::lround((at-first)*255))};
        };
        std::vector<Tap> columns;
        columns.reserve(w);
        for(int x=0;x<w;++x)columns.push_back(sample(x,crop.w,w,crop.x));
        for(int y=0;y<h;++y){
            const auto row=sample(y,crop.h,h,crop.y);
            const auto* upper=input[row.first];
            const auto* lower=input[row.second];
            auto* target=output[y];
            for(int x=0;x<w;++x){
                const auto column=columns[x];
                target[x]=blend(blend(upper[column.first],upper[column.second],column.weight),
                                blend(lower[column.first],lower[column.second],column.weight),row.weight);
            }
        }
    }
    void tintRect(Rect r,unsigned color,int opacity){
        int first=std::max(0,pixel(r.x)),last=std::min(screen.w,pixel(r.x+r.w));
        int end=std::min(screen.h,pixel(r.y+r.h));
        for(int y=std::max(0,pixel(r.y));y<end;++y)
            for(int x=first;x<last;++x)screen[y][x]=blend(screen[y][x],color,opacity);
    }
    // Fill each straight span in one pass. Only the curved edges need coverage.
    void fillRect(Rect r,unsigned color,int radius=0) {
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
    void stroke(double x,double y,double x2,double y2,unsigned color,double weight=1.5,double opacity=1.) {
        double dx=(x2-x)*density,dy=(y2-y)*density,r=weight*density*.5+.5;
        int pad=int(std::ceil(r));
        for(int j=std::max(0,pixel(std::min(y,y2))-pad);j<std::min(screen.h,pixel(std::max(y,y2))+pad);j++)
            for(int i=std::max(0,pixel(std::min(x,x2))-pad);i<std::min(screen.w,pixel(std::max(x,x2))+pad);i++){
                double u=i+.5-x*density,v=j+.5-y*density;
                double t=std::clamp((u*dx+v*dy)/std::max(.0001,dx*dx+dy*dy),0.,1.);
                double a=r-std::hypot(u-t*dx,v-t*dy);
                if(a>0)screen[j][i]=blend(screen[j][i],color,int(255*std::min(1.,a)*opacity));
            }
    }
    void drawText(double x,double y,std::string_view s,unsigned color,const Face& font,
                  double align=0,double opacity=1){
        double cursor=x*density-(align ? font.width(s)*align : 0);
        int baseline=pixel(y);
        while(!s.empty()){
            const auto& g=font.next(s);
            int start=int(std::lround(cursor))+g.x;
            for(int j=0;j<g.h;j++){
                int py=baseline+g.y+j;
                if(py<0||py>=screen.h)continue;
                for(int i=0;i<g.w;i++){
                    unsigned a=g.mask[j*g.w+i];
                    if(!a||start+i<0||start+i>=screen.w)continue;
                    auto& p=screen[py][start+i];
                    p=blend(p,color,unsigned(a*opacity));
                }
            }
            cursor+=g.advance;
        }
    }
};
} // namespace pm::ui
