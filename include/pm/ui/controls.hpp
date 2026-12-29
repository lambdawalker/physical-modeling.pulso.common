// SPDX-License-Identifier: MIT
#pragma once
#include "painter.hpp"
#include <cstdio>

namespace pm::ui {
inline unsigned partColor(int i){
    constexpr unsigned palette[]={0x56dfc4,0xffb269,0x88baff,0xf68aa4,0xb69afa,0xd0de75,
        0x64d1fa,0xea97de,0xf9d45f,0x7fd28c,0xff9170,0x93a3ec,0xccaf93};
    return i<0?0x839198:palette[i%13];
}
namespace theme {
inline constexpr unsigned backgroundColor=0x111619, surface=0x1c2225, well=0x0c0e11,
    raised=0x293135, edge=0x374046, ink=0x132023, paper=0xededf1, sand=0xe0cdb6,
    teal=0x56dfc4, amber=0xffb269, muted=0x9aa6a8;
inline constexpr Palette palette{well,raised,edge,ink,paper,teal};
using Brush=Painter<palette>;
}

// The presentation unit can differ from the stored unit, for example when
// a profile stores its wall thickness as a multiplier.
struct Scale {
    const char* unit="";
    int decimals=0;
    double factor=1;
    bool semitones=false;
    double display(double v) const { return factor*(semitones?std::exp2(v/12):v); }
    double stored(double v) const {
        if(!semitones)return v/factor;
        return v>0?12*std::log2(v/factor):-1200;
    }
};

// Normalize the two keypads. Ordinary digits, signs and editing keys have
// the same ASCII values in DPF and SDL. SDL orders keypad zero after nine.
constexpr unsigned editorKey(unsigned c,unsigned zero,unsigned one,unsigned enter,
                             unsigned decimal,unsigned minus){
    if(c==zero)return '0';
    if(c>=one&&c<one+9)return '1'+c-one;
    if(c==enter)return 13;
    if(c==decimal)return '.';
    if(c==minus)return '-';
    return c;
}

struct Entry {
    enum Kind { Value, Controller };
    int id=-1;
    Kind kind=Value;
    Scale scale{};
    char text[10]{};
    int length=0;
    bool invalid=false;
    bool active() const {return id>=0;}
    void cancel(){*this={};}
    void begin(int target,Kind what,Scale units={}){
        cancel();id=target;kind=what;scale=units;
    }
    bool editing(int i,Kind what) const {return active()&&id==i&&kind==what;}
    // Start with the current number selected. Consume performance keys while
    // editing. Delete restores the factory route for this target.
    template<class Write,class Assign>
    bool key(unsigned c,Write write,Assign assign){
        if(!active())return false;
        if(c==27){cancel();return true;}
        invalid=false;
        if(c==127){
            if(kind==Controller){assign(id,-1);cancel();}
            else {length=0;text[0]=0;}
        }else if(c==8){
            if(length)text[--length]=0;
        }else if(c==13||c==10){
            if(!length){cancel();return true;}
            double value=0,place=0;
            bool digit=false;
            for(int j=0;j<length;++j){
                if(text[j]=='-')continue;
                if(text[j]=='.'){place=.1;continue;}
                digit=true;
                if(place){value+=(text[j]-'0')*place;place*=.1;}
                else value=10*value+text[j]-'0';
            }
            if(!digit||(kind==Controller&&value>119)){invalid=true;return true;}
            if(kind==Controller)assign(id,int(value));
            else write(id,float(scale.stored(text[0]=='-'?-value:value)));
            cancel();
        }else{
            if(c==',')c='.';
            bool ok=c>='0'&&c<='9';
            if(kind==Value){
                if(c=='-'&&!length)ok=true;
                if(c=='.')ok=std::find(text,text+length,'.')==text+length;
            }
            if(ok&&length<(kind==Controller?3:9)){text[length++]=char(c);text[length]=0;}
        }
        return true;
    }
    void field(theme::Brush& g,Rect r,const char* label,unsigned color)const{
        using namespace theme;
        g.frame(r,well,4,invalid?0xff816b:color);
        if(length){
            char s[13];std::snprintf(s,sizeof s,"%s|",text);
            g.center(r,s,invalid?0xff816b:paper,g.measure(s,mono)>r.w-4?tiny:mono);
        }else g.center(r,label,paper,mono);
    }
    void badge(theme::Brush& g,Rect r,int target,int cc)const{
        using namespace theme;
        char s[16]="CC --";
        if(cc>=0)std::snprintf(s,sizeof s,"CC %d",cc);
        if(editing(target,Controller))field(g,r,s,teal);
        else {
            g.fill(r,cc<0?0x222a2e:raised,4);
            g.center(r,s,cc<0?0x859396:teal,mono);
        }
    }
};

// Retain the released mapping format and replace an existing route in place.
// An assignment never evicts an unrelated route unless all slots are occupied.
template<class Decode,class Write>
void assignCC(const float* a,int first,int end,int& cursor,int target,int code,int cc,
              Decode decode,Write write){
    int available=-1;
    for(int j=first;j<end;++j){
        int old=int(a[j]);
        if(old&&(decode(old)==target||old%128==cc)){
            write(j,0);
            available=j;
        }else if(!old&&available<0)available=j;
    }
    if(cc<0)return;
    if(available<0)available=first+(cursor++%(end-first));
    write(available,(code+1)*128+cc);
}

struct Turn {
    int y=0;
    float initial=0;
    float value(int now,float low,float high)const{
        return std::clamp(initial+(y-now)*(high-low)/160.f,low,high);
    }
};

// Mouse-event scope only: choose a ring once, then keep the captured target.
inline thread_local bool shiftDialDrag=false;
struct DialModifiers {
    bool previous=shiftDialDrag;
    explicit DialModifiers(bool shift){shiftDialDrag=shift;}
    ~DialModifiers(){shiftDialDrag=previous;}
    DialModifiers(const DialModifiers&)=delete;
};

struct Dial {
    Rect knob,value,cc;
    // 0 = single, 1 = inner value, 2 = outer variation. The hit regions
    // share a center but never overlap. Drag capture stays with the ring.
    int ring=0;
    bool contains(int x,int y)const{
        if(value.contains(x,y)||cc.contains(x,y))return true;
        if(!knob.contains(x,y))return false;
        int dx=x-knob.cx(),dy=y-knob.cy(),r=knob.w/2-9;
        return !ring || (shiftDialDrag ? ring==2 : (dx*dx+dy*dy<=r*r)==(ring==1));
    }
    bool start(Entry& input,int id,int x,int y,Scale scale={})const{
        if(cc.contains(x,y))input.begin(id,Entry::Controller);
        else if(value.contains(x,y))input.begin(id,Entry::Value,scale);
        else return false;
        return true;
    }
    void paint(theme::Brush& g,const Entry& input,int id,float v,float low,float high,
               Scale scale,int mapping=-1,unsigned color=theme::amber,double actual=-1)const{
        using namespace theme;
        if(ring==2)color=teal;
        if(cc.w&&ring){
            char s[16];
            if(mapping>=0)std::snprintf(s,sizeof s,ring==1?"CC %d":"%d",mapping);
            else std::snprintf(s,sizeof s,"%s",ring==1?"CC --":"--");
            if(input.editing(id,Entry::Controller))input.field(g,cc,s,color);
            else{
                g.fill(cc,mapping<0?0x222a2e:raised,4);
                g.center(cc,s,mapping<0?muted:color,cc.w<47?tiny:smallBold);
            }
        }else if(cc.w)input.badge(g,cc,id,mapping);
        const int x=knob.cx(),y=knob.cy(),r=std::min(knob.w,knob.h)/2-(ring==1?9:3);
        constexpr double start=2.356194490192345,span=4.71238898038469;
        double angle=start+span*std::clamp((v-low)/(high-low),0.f,1.f);
        if(ring!=2){
            g.fill({x-r,y-r+2,2*r,2*r},well,r);
            g.fill({x-r+2,y-r+2,2*r-4,2*r-4},raised,r);
        }
        g.arc(x,y,r,start,start+span,edge,ring==2?3.5:2.5);
        if(angle>start)g.arc(x,y,r,start,angle,color,ring==2?3.5:3);
        auto point=[&](double a,double d){
            return Rect{x+int(std::lround(d*std::cos(a))),y+int(std::lround(d*std::sin(a))),0,0};
        };
        if(ring!=2){
            auto p=point(angle,r*.36),q=point(angle,r*.74);
            g.line(p.x,p.y,q.x,q.y,color,2.4);
        }
        if(actual>=0){
            auto t=point(start+span*std::min(actual,1.),r+2);
            g.fill({t.x-2,t.y-2,4,4},paper,2);
        }
        char s[40];
        std::snprintf(s,sizeof s,"%.*f%s%s",scale.decimals,scale.display(v),*scale.unit?" ":"",scale.unit);
        if(ring==2)std::snprintf(s,sizeof s,"±%.0f%%",double(v));
        else if(ring&&value.w<70)std::snprintf(s,sizeof s,"%.*f%s",scale.decimals,scale.display(v),scale.unit);
        if(input.editing(id,Entry::Value))input.field(g,value,s,color);
        else g.center(value,s,color,g.measure(s,mono)>value.w-2?tiny:mono);
    }
};

constexpr Rect playCell(int j){return {668+218*(j%2),123+111*(j/2),210,106};}
// A vertical control with a shared CC strip and two editable readouts.
constexpr Dial concentric(int x,int y,int width,bool depth){
    int half=width/2;
    int badge=std::min(49,half+4);
    return {{x-25,y-25,50,50},{depth?x:x-half,y+25,half,19},
            depth?Rect{x+5,y-43,badge-10,18}:Rect{x+3-badge,y-43,badge,18},depth?2:1};
}
constexpr Dial playDial(int j,bool depth=false){
    auto r=playCell(j);
    return concentric(r.cx(),r.y+61,150,depth);
}
constexpr Dial pairedRow(Rect r,bool depth){
    int x=r.x+r.w-164,y=r.cy();
    return {{x-22,y-22,44,44},{x+(depth?95:23),y-13,70,26},
            {x+(depth?-66:-119),y-10,depth?40:51,20},depth?2:1};
}
// Short transport-side controls. Readouts are stacked for finger-size
// targets and to keep the full keyboard width.
constexpr Dial dockDial(int j,bool depth=false,int n=4){
    int w=248/n,x=22+w*j+w/2;
    return {{x-24,690,48,48},{x-w/2,depth?756:737,w,20},{},depth?2:1};
}
constexpr Dial dockChoice(){
    auto d=dockDial(0);
    d.ring=0;d.cc={24,756,58,20};
    return d;
}
// The first three dials describe contact. The last one controls damping.
// Audition velocity belongs on the main panel, separate from articulation.
constexpr Dial auditionDial(bool depth=false){
    auto d=playDial(7,depth);
    if(!depth)d.cc={};
    return d;
}
constexpr Rect dockName{51,644,190,27};
constexpr Rect dockArrow(int i){return {23+i*219,644,27,27};}
constexpr Rect dockLabel(int i,int n=4){return {22+i*(248/n),672,248/n,18};}
constexpr Dial rowDial(Rect r){
    return {{r.x+r.w-144,r.cy()-22,44,44},{r.x+r.w-96,r.cy()-14,96,28},
            {r.x+r.w-221,r.cy()-11,63,22}};
}
constexpr Dial articulationDial{{77,713,44,44},{58,756,82,22},{172,748,70,24}};
constexpr Dial stepDial(Rect r){
    return {{r.x,r.cy()-20,40,40},{r.x+42,r.cy()-12,r.w-42,24},{}};
}
inline void pairTitle(theme::Brush& g,int j,const char* name){
    using namespace theme;
    auto r=playCell(j);
    g.center({r.x,r.y,r.w,17},name,paper,bold);
}
inline void playGrid(theme::Brush& g,const Entry& input,const char* message=nullptr,bool full=false){
    using namespace theme;
    g.fill({881,132,1,424},edge);
    for(int j=1;j<4;++j)g.fill({677,120+j*111,410,1},edge);
    if(full)return;
    auto r=playCell(7);
    auto label=[&](int dy,const char* s,unsigned color,Type t=regular){
        g.center({r.x,r.y+dy,r.w,18},s,color,t);
    };
    if(input.active()){
        label(10,input.kind==Entry::Controller?"Controller 0 - 119":"Type a value",paper,bold);
        label(34,"Enter to apply",teal);
        label(54,"Esc to cancel",sand);
        if(input.kind==Entry::Controller)label(74,"Delete to reset",sand);
    }else{
        label(8,"Center · Value",amber,bold);
        label(28,"Ring · Variation",teal,bold);
        label(55,"Drag up or down",sand);
        label(74,message?message:"Click a number or CC",sand);
    }
}

constexpr Rect profile{114,14,221,38},profileName{142,14,165,38};
inline void brand(theme::Brush& g,const char* product,const char* name){
    using namespace theme;
    Type font=g.measure(product,title)>77?bold:title;
    g.text(15,38,product,amber,font);
    int x=19+g.measure(product,font);
    for(int i=0;i<3;++i)g.fill({x+5*i,26-i*3,3,14+i*3},teal,1);
    g.frame(profile,well,8);
    g.center(profileName,name,paper,g.measure(name,bold)<=profileName.w?bold:smallBold);
    g.text(123,37,"<",teal,bold);g.text(316,37,">",teal,bold);
}
struct Slots {
    Rect bounds;
    int count,visible,first=0;
    constexpr Rect arrow(int direction) const{
        return {bounds.x+(direction<0?0:bounds.w-26),bounds.y,26,bounds.h};
    }
    constexpr Rect cell(int i)const{
        int pad=count>visible?31:0;
        int step=(bounds.w-2*pad+6)/visible;
        return {bounds.x+pad+(i-first)*step,bounds.y,step-6,bounds.h};
    }
    void reveal(int i){
        if(count<=visible){first=0;return;}
        i=std::clamp(i,0,count-1);
        first=std::clamp(first,std::max(0,i-visible+1),std::min(i,count-visible));
    }
    bool scroll(int x,int y,double delta){
        if(count<=visible||!bounds.contains(x,y)||delta==0)return false;
        first=std::clamp(first+(delta>0?-1:1),0,count-visible);return true;
    }
    // -1 is outside, -2 consumes a scroll button or gap.
    int hit(int x,int y){
        if(!bounds.contains(x,y))return -1;
        if(count>visible)for(int d:{-1,1})if(arrow(d).contains(x,y)){
            scroll(x,y,-d);return -2;
        }
        for(int i=first;i<std::min(count,first+visible);++i)if(cell(i).contains(x,y))return i;
        return -2;
    }
    const char* tooltip(int x,int y,int used,const char* add="Add instrument")const{
        if(!bounds.contains(x,y))return "";
        if(count>visible){
            if(arrow(-1).contains(x,y))return "Show previous slots";
            if(arrow(1).contains(x,y))return "Show next slots";
        }
        for(int i=std::max(first,used);i<std::min(count,first+visible);++i)
            if(cell(i).contains(x,y))return add;
        return "";
    }
    void arrows(theme::Brush& g)const{
        if(count<=visible)return;
        for(int d:{-1,1}){
            bool end=d<0?first==0:first+visible==count;
            g.frame(arrow(d),theme::surface,6);
            g.center(arrow(d),d<0?"<":">",end?theme::edge:theme::teal,bold);
        }
    }
    void draw(theme::Brush& g,int i,int selected,int used,const char* tag,float energy,
              const char* part="")const{
        using namespace theme;
        auto r=cell(i);bool chosen=selected==i;
        unsigned tint=partColor(i);
        g.frame(r,chosen?tint:i<used?raised:surface,7,chosen?paper:edge);
        if(!chosen&&i<used)g.fill({r.x+2,r.y+6,3,r.h-12},tint,1);
        char s[40];std::snprintf(s,sizeof s,i<used?"%02d  %s":"+ %d",i+1,part);
        g.text(r.x+8,r.y+18,s,chosen?ink:i<used?tint:muted,mono);
        if(i>=used)return;
        g.text(r.x+8,r.y+36,tag,chosen?ink:sand,smallBold);
        Rect rail{r.x+r.w-40,r.y+11,32,6};
        g.fill(rail,chosen?0x318575:well,3);
        rail.w=int(std::clamp(energy,0.f,1.f)*32);
        g.fill(rail,amber,3);
    }
};
} // namespace pm::ui
