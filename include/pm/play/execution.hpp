// SPDX-License-Identifier: MIT
#pragma once
#include "../dsp/performance.hpp"
#include <array>
#include <cstdio>
#include <cstring>

namespace pm::play {
enum Kind { Cuero,Dueto,Foundry,Madera,Chispa,Semilla,Surco,Campana };
enum Mode { Switches,Bipolar,Separate };
inline constexpr const char* layouts[]={"Studio","Rock","Cha-cha","Salsa","Timba"};
inline constexpr const char* modes[]={"Switches","Bipolar","Separate"};
inline constexpr const char* hand[]={"Flat fingers","Palm","Heel","Fingertips","Slap","Press","Rub","Thumb"};
inline constexpr const char* bell[]={"Mouth","Mute mouth","Half mouth","Body","Back","Mute body","Mute back","Dead lip","Edge","Choke","Glance","Flam","Half body","Shoulder","Roll","Side tap"};
inline constexpr const char* metal[]={"Open","Muted body","Body","Mute mouth","Choke"};
inline constexpr const char* wood[]={"Open","Muted","Body","Muted body","Choke"};
inline constexpr const char* stick[]={"Open","Center","Edge","Rimshot","Cascara","Rim","Muted","Choke"};
inline constexpr const char* shake[]={"Push","Pull","Accent","Sweep","Double","Tap","Roll","Catch"};
inline constexpr const char* scrape[]={"Down","Up","Short down","Short up","Mid down","Mid up","Cut down","Cut up","Knock","Tip down","Tip up","Swish","Turn","Flutter","Muted","Roll","Brush down","Brush up","Swell","Flip","Long turn"};
inline int gestures(Kind k){
    constexpr int count[]={7,8,5,5,8,8,21,16};return count[k];
}
inline const char* gesture(Kind k,int index){
    const char*const* table[]={hand,hand,metal,wood,stick,shake,scrape,bell};
    return table[k][std::clamp(index,0,gestures(k)-1)];
}
inline int faces(Kind k){return k==Madera||k==Semilla||k==Surco?1:3;}
inline const char* surface(Kind k,int i){
    const char* names[]={"Head","Rim","Shell","Front","Bend","Side","Body","Motion","Ridges"};
    return names[k==Semilla?7:k==Surco?8:k==Madera?6:(k==Foundry||k==Campana?3:0)+i];
}
enum Field { Gesture,Face,X,Y,SpreadX,SpreadY,Shape,Pressure,Release,Rotation,PressureSpread,Fields };
struct Profile {
    const char* title;
    int v[Fields];
    int operator[](Field f)const{return v[f];}
    bool disk(Kind k)const{return (k==Cuero||k==Dueto||k==Chispa)&&!v[Face];}
    static double radius(int x,int y){
        return std::hypot((x-64)/(x<64?64.:63.),(y-64)/(y<64?64.:63.));
    }
    void project(Kind k){
        if(!disk(k))return;
        double r=radius(v[X],v[Y]);
        if(r>1){
            v[X]=64+int((v[X]-64)/r);
            v[Y]=64+int((v[Y]-64)/r);
        }
    }
};
inline Profile factory(Kind k,int i){
    // Offsets and radii use chart units. The near edge of the head is Y=0.
    static constexpr Profile drums[]={
        {"Open tone",{0,0,64,16,10,3,0,0,65}},
        {"Bass",{1,0,64,64,12,12,0,0,80}},
        {"Closed slap",{4,0,64,14,8,3,0,75,135}},
        {"Open slap",{4,0,64,14,8,3,0,0,25}},
        {"Heel",{2,0,64,48,6,8,0,60,110}},
        {"Toe",{3,0,64,28,8,5,0,15,40}},
        {"Mute",{0,0,64,18,8,3,0,85,210}},
        {"Touch",{3,0,64,24,10,5,0,10,40}}};
    static constexpr Profile bells[]={
        {"Mouth",{0,0,64,9,10,3,0,0,50}},{"Body",{2,0,64,70,8,10,0,8,90}},
        {"Mute",{1,0,64,51,6,6,0,85,220}},{"Edge",{0,0,38,5,9,2,0,0,70}},
        {"Bend",{2,1,64,32,14,6,0,10,90}},{"Side",{2,2,64,66,9,9,0,15,95}},
        {"Dead lip",{3,0,64,8,5,3,0,95,290}},{"Back",{2,0,64,110,9,6,0,20,120}}};
    static constexpr Profile woods[]={
        {"Center",{0,0,64,64,5,8,0,0,45}},{"End",{2,0,21,64,5,9,0,8,70}},
        {"Damped",{1,0,60,68,6,5,0,80,190}},{"Rim",{0,0,93,92,7,4,0,5,55}},
        {"Low tap",{2,0,30,28,5,10,0,35,110}},{"Side",{2,0,70,28,9,6,0,8,60}},
        {"Ghost",{3,0,39,67,9,7,0,55,165}},{"High tap",{0,0,106,76,6,5,0,0,45}}};
    static constexpr Profile sticks[]={
        {"Open",{0,0,64,31,10,6}},{"Center",{1,0,64,64,8,8}},{"Edge",{2,0,64,10,9,3}},
        {"Rimshot",{3,1,64,115,12,4}},{"Cascara",{4,2,64,58,20,10,1}},
        {"Rim",{5,1,64,52,13,5}},{"Muted",{6,0,64,27,7,4,0,85}},{"Choke",{7,0,64,64}}};
    static constexpr Profile motions[]={
        {"Push",{0,0,75,60,6,5,0,15,40}},{"Pull",{1,0,65,52,8,5,0,20,45}},
        {"Accent",{2,0,107,105,5,6,0,5,35}},{"Sweep",{3,0,114,30,6,4,0,8,50}},
        {"Double",{4,0,80,62,6,6,0,16,65}},{"Tap",{5,0,28,70,4,6,0,28,45}},
        {"Roll",{6,0,78,60,9,5,0,10,55}},{"Catch",{7,0,25,45,3,3,0,82,20}}};
    static constexpr Profile passes[]={
        {"Long down",{0,0,64,64,6,9,0,55,55}},{"Long up",{1,0,64,64,6,9,0,41,62}},
        {"Short down",{2,0,46,62,7,9,0,42,76}},{"Short up",{3,0,74,61,6,8,0,33,75}},
        {"Knock",{8,0,31,64,6,4,0,76,65}},{"Swish",{11,0,75,60,6,9,0,30,85}},
        {"Roll",{15,0,58,65,7,6,0,43,71}},{"Turn",{12,0,51,63,7,6,0,40,50}}};
    i%=8;
    if(k==Campana){
        auto p=bells[i];constexpr int actions[]={0,3,5,8,13,15,7,4};p.v[Gesture]=actions[i];return p;
    }
    if(k==Dueto&&i==4)return {"Thumb",{7,0,64,42,6,8,0,45,75}};
    return (k==Foundry?bells:k==Madera?woods:k==Chispa?sticks:k==Semilla?motions:k==Surco?passes:drums)[i];
}
inline int maximum(Kind kind,Field f){
    if(f==Gesture)return gestures(kind)-1;
    if(f==Face)return faces(kind)-1;
    if(f==Shape)return 1;
    if(f==Pressure||f==PressureSpread)return 100;
    if(f==Release)return kind==Surco||kind==Semilla?100:800;
    if(f==Rotation)return 179;
    return 127;
}
// Unmodified keys follow a factory layout. Stored overrides belong to
// one layout, while named executions are reusable across layouts and parts.
struct Route {
    int part=-1,index=-1;
    bool assigned()const{return part>=0;}
    bool silent()const{return part==-2;}
    int code()const{return assigned()?2+part*16+index:silent()?1:0;}
};
struct Book {
    Kind kind;
    int base,slots;
    const float* data;
    static constexpr int modeId=1,keys=2,profiles=keys+5*128,words=Fields+4;
    static constexpr int size(Kind k){return profiles+words*(k==Dueto?32:16);}
    static int limit(int j){
        if(j<keys)return j==modeId?2:4;
        if(j<profiles)return 1+16*13;
        int field=(j-profiles)%words;
        return field>=Fields?16777215:field==Release?801:field==Rotation?180:128;
    }
    static float clean(int j,float v){return std::isfinite(v)?std::clamp(std::round(v),0.f,float(limit(j))):0;}
    int layout()const{return int(data[0]);}
    int mode()const{return int(data[modeId]);}
    int keyId(int n)const{return keys+layout()*128+n;}
    Kind type(int part)const{return kind==Dueto&&part==2?Campana:kind;}
    int start(Route r)const{return profiles+((type(r.part)==Campana?16:0)+r.index)*words;}
    Profile read(Route r)const{
        auto k=type(r.part);auto p=factory(k,r.index);
        for(int i=0;i<Fields;i++){
            int raw=int(data[start(r)+i]);
            if(raw)p.v[i]=std::clamp(raw-1,0,maximum(k,Field(i)));
        }
        p.project(k);
        return p;
    }
    void name(Route r,char* s)const{
        int n=0;
        for(int i=0;i<4;i++){
            int v=int(data[start(r)+Fields+i]);
            for(int b=0;b<3;b++,v>>=8)if((v&255)>=32&&(v&255)<=126)s[n++]=char(v&255);
        }
        s[n]=0;
        if(!n){if(r.index>=8)std::snprintf(s,24,"User %d",r.index-7);else std::snprintf(s,24,"%s",read(r).title);}
    }
    Route route(int note)const{
        if(note<0||note>127)return {};
        int id=int(data[keyId(note)]);
        if(id==1)return {-2};
        if(id>=2)return (id-2)/16<slots?Route{(id-2)/16,(id-2)%16}:Route{-2};
        // Each compact layout uses the same pitch classes on the first
        // playing octave. Duplicates on adjacent octaves remain live keys.
        int n=note-(kind==Foundry||kind==Madera?60:36);
        if(!layout()||n<0||n>=12)return {};
        // High nibble = voice, low nibble = execution. Keep the central
        // white keys under one hand and put accents on adjacent sharps.
        static constexpr int patterns[4][12]={
            {0x11,0x16,0x02,0x03,0x00,0x10,0x12,0x01,0x13,0x07,0x06,0x05},
            {0x00,0x07,0x04,0x06,0x05,0x10,0x13,0x01,0x02,0x20,0x03,0x21},
            {0x04,0x07,0x05,0x06,0x02,0x00,0x03,0x10,0x12,0x11,0x20,0x21},
            {0x01,0x13,0x02,0x06,0x05,0x03,0x12,0x00,0x14,0x11,0x20,0x07}};
        static constexpr int sticks[4][12]={
            {0x01,0x06,0x13,0x15,0x10,0x00,0x03,0x11,0x12,0x14,0x05,0x02},
            {0x04,0x05,0x14,0x15,0x10,0x00,0x02,0x11,0x03,0x13,0x06,0x12},
            {0x14,0x15,0x04,0x05,0x00,0x10,0x03,0x13,0x02,0x12,0x01,0x11},
            {0x03,0x15,0x13,0x04,0x01,0x10,0x14,0x00,0x06,0x12,0x05,0x02}};
        static constexpr int motion[4][12]={
            {0x02,0x05,0x10,0x12,0x01,0x11,0x04,0x14,0x06,0x13,0x03,0x15},
            {0x00,0x05,0x01,0x04,0x10,0x11,0x12,0x02,0x03,0x13,0x06,0x16},
            {0x00,0x02,0x11,0x13,0x10,0x01,0x14,0x04,0x05,0x15,0x06,0x03},
            {0x02,0x03,0x11,0x05,0x00,0x14,0x10,0x01,0x06,0x15,0x04,0x12}};
        int j=layout()-1;
        int code=(kind==Chispa?sticks:kind==Semilla||kind==Surco?motion:patterns)[j][n];
        return {(code>>4)%slots,code&15};
    }
};
template<Kind K,int Start>struct Library {
    static constexpr int first=Start,end=first+Book::size(K);
    static Book book(const float* a,int count){return {K,first,std::max(1,count),a+first};}
    static float clean(int id,float v){return Book::clean(id-first,v);}
    static int high(int id){return Book::limit(id-first);}
};
struct Controls {
    int raw[16][4]{};
    int mode=-1;
    void reset(){*this={};}
    void select(int m){
        if(mode==m)return;
        mode=m;
        for(auto& c:raw){c[0]=c[1]=mode==Bipolar?64:0;c[2]=c[3]=0;}
    }
    bool receive(int m,int ch,int cc,int value){
        select(m);
        if(cc==121){raw[ch][0]=raw[ch][1]=mode==Bipolar?64:0;raw[ch][2]=raw[ch][3]=0;return false;}
        int i=cc==102?0:cc==103?1:cc==112?2:cc==113?3:-1;
        if(i<0)return false;
        raw[ch][i]=value;return i<2||m!=Bipolar;
    }
    int delta(int ch,int i)const{
        int a=raw[ch][i],b=raw[ch][i+2];
        return mode==Bipolar?a-64:mode==Separate?a-b:b>=64?-a:a;
    }
    // Sample in local coordinates, rotate the axes, then intersect with
    // the actual chart. No allocations or unbounded retries on note-on.
    Profile strike(Book book,Route r,int ch,dsp::Performance& rng){
        select(book.mode());
        Profile p=book.read(r);
        p.v[X]=std::clamp(p[X]+delta(ch,0),0,127);
        p.v[Y]=std::clamp(p[Y]+delta(ch,1),0,127);
        p.project(book.type(r.part));
        int x=p[X],y=p[Y];
        bool disk=p.disk(book.type(r.part));
        double a=p[Rotation]*.017453292519943295,c=std::cos(a),s=std::sin(a);
        for(int j=0;j<32;++j){
            double u=p[SpreadX]?rng.draw():0,v=p[SpreadY]?rng.draw():0;
            if(!p[Shape]&&u*u+v*v>1)continue;
            double dx=u*p[SpreadX],dy=v*p[SpreadY];
            int px=x+int(std::round(c*dx-s*dy)),py=y+int(std::round(s*dx+c*dy));
            if(px<0||px>127||py<0||py>127||(disk&&Profile::radius(px,py)>1))continue;
            double localX=c*(px-x)+s*(py-y),localY=c*(py-y)-s*(px-x);
            double rx=p[SpreadX],ry=p[SpreadY];
            if(std::abs(localX)>rx+(rx?1e-8:.501)||std::abs(localY)>ry+(ry?1e-8:.501))continue;
            if(!p[Shape]&&rx&&ry&&localX*localX/(rx*rx)+localY*localY/(ry*ry)>1.00000001)continue;
            p.v[X]=px;p.v[Y]=py;break;
        }
        p.v[Pressure]=int(std::lround(rng.apply(p[Pressure],0,100,p[PressureSpread])));
        return p;
    }
};
}
