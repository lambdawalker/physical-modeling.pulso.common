// SPDX-License-Identifier: MIT
#pragma once
#include "controls.hpp"
#include "point_pad.hpp"
#include "key_editor.hpp"

namespace pm::ui {

// Keep the body of each key clear for the existing shortcut and articulation.
// Stack the octave on narrow sharps. The note is the actual outbound MIDI key.
inline void noteName(theme::Brush& g,Rect r,int note,bool black,unsigned color,bool stroke=false){
    if(note<0||note>127||r.w<14)return;
    constexpr const char* names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    char s[8];
    if(black&&r.w<23){
        g.center({r.x,r.y+3,r.w,12},names[note%12],color,tiny);
        std::snprintf(s,sizeof s,"%d",note/12-1);
        g.center({r.x,r.y+15,r.w,11},s,color,tiny);
    }else{
        std::snprintf(s,sizeof s,"%s%d",names[note%12],note/12-1);
        int top=black?r.y+4:r.y+std::max(r.h*56/100,r.h-(stroke?43:33));
        if(g.measure(s,tiny)<=r.w)g.center({r.x,top,r.w,12},s,color,tiny);
    }
}

// Cuero's key spacing stays fixed as players add instruments. The products
// supply the actual MIDI note, typing shortcut and articulation for each cap.
struct PianoLabel {
    int midi;
    char shortcut=0;
    const char* stroke=nullptr;
    bool phrase=false,unused=false,lit=false,chosen=false;
    int part=-1;
};

struct Piano {
    static constexpr Rect frame{288,638,816,146},area=frame.inset(8);
    static constexpr Rect rail{area.x,area.y+area.h-16,area.w,16};
    static constexpr Rect articulation{16,638,260,146},fire{64,677,164,30};
    static constexpr Rect step(int i){return {30+202*i,677,30,30};}
    static constexpr int halfSharp=10,buttonHeight=17;
    // 31 white notes plus the leading half sharp fit the default frame.
    static constexpr int pixels(int whites){return (whites*(area.w-halfSharp)+15)/31;}
    static constexpr bool black(int n){return (0b010101001010>>(n%12))&1;}
    static constexpr int home(int note){
        int whites=0;
        for(int j=0;j<note;j++)whites+=!black(j);
        return pixels(whites)-(black(note)?halfSharp:0);
    }
    struct Key {Rect rect;bool black;};
    Key keys[128];
    int count,offset,limit,buttonSpace;

    Piano(int first,int length,int scroll,int height=area.h,bool buttons=true):count(std::clamp(length,1,128)),buttonSpace(buttons?buttonHeight:0){
        int whites=0;
        for(int j=0;j<count;++j)if(!black(first+j))++whites;
        int lead=black(first)?halfSharp:0,tail=black(first+count-1)?halfSharp:0;
        int width=lead+pixels(whites)+tail;
        limit=std::max(0,width-area.w);
        offset=std::clamp(scroll,0,limit);
        int start=area.x-offset,k=0;
        height=std::min(height,area.h-(limit?18:0))-buttonSpace;
        for(int j=0;j<count;++j){
            bool sharp=black(first+j);
            int edge=start+lead+pixels(k);
            int x=sharp?edge-halfSharp:edge;
            int right=sharp?edge+halfSharp:start+lead+pixels(k+1);
            keys[j]={{x,area.y+buttonSpace,right-x,sharp?height*56/100:height},sharp};
            if(!sharp)++k;
        }
    }
    Rect configure(int j)const{
        int mid=keys[j].rect.cx();
        int left=j?(keys[j-1].rect.cx()+mid)/2:keys[j].rect.x;
        int end=j+1<count?(keys[j+1].rect.cx()+mid)/2:keys[j].rect.x+keys[j].rect.w;
        left=std::max(left,area.x);end=std::min(end,area.x+area.w);
        return {left,area.y-3,std::max(0,end-left),buttonHeight+3};
    }
    int configAt(int x,int y)const{
        if(!buttonSpace||y>=area.y+buttonSpace||y<area.y-3)return -1;
        for(int j=0;j<count;j++)if(configure(j).contains(x,y))return j;
        return -1;
    }
    int indexAt(int x,int y)const{
        if(!area.contains(x,y))return -1;
        for(bool sharp:{true,false})for(int j=0;j<count;++j)
            if(keys[j].black==sharp&&keys[j].rect.contains(x,y))return j;
        return -1;
    }
    int reveal(int first,int last)const{
        auto l=keys[first].rect,r=keys[last].rect;
        return std::clamp(offset+std::min(0,l.x-area.x)+std::max(0,r.x+r.w-area.x-area.w),0,limit);
    }
    Rect thumb()const{
        int w=rail.w*rail.w/(rail.w+limit);
        return {rail.x+(limit?offset*(rail.w-w)/limit:0),rail.y,w,rail.h};
    }
    int drag(int origin,int dx,bool onRail)const{
        if(onRail&&limit)dx=-int(std::lround(double(dx)*limit/(rail.w-thumb().w)));
        return std::clamp(origin-dx,0,limit);
    }
    int wheel(double steps)const{return std::clamp(offset-int(std::lround(steps*pixels(2))),0,limit);}
    template<class Label,class Book=play::Book>void paint(theme::Brush& g,Label label,Book book={},int editing=-1,int selected=-1,bool configButtons=true)const{
        using namespace theme;
        g.frame(frame,well);
        for(bool sharp:{false,true})for(int j=0;j<count;++j){
            auto [r,dark]=keys[j];
            if(dark!=sharp)continue;
            int end=std::min(r.x+r.w,area.x+area.w);
            r.x=std::max(r.x,area.x);r.w=end-r.x;
            if(r.w<3)continue;
            if(!dark){r.x++;r.w-=2;}
            auto [midi,shortcut,stroke,phrase,unused,lit,chosen,part]=label(j);
            char code[16]{};
            if(book.data){
                auto route=book.route(midi);
                if(route.assigned()){
                    part=route.part;unused=phrase=false;chosen=part==selected;
                    if(shortcut=='+')shortcut=0;
                    std::snprintf(code,sizeof code,"%02d",route.index+1);
                    stroke=code;
                }else if(route.silent()){unused=true;part=-1;stroke=nullptr;shortcut=0;}
            }
            auto tag=configure(j);
            if(configButtons&&tag.w>=5){
                Rect pad{tag.x+1,area.y,tag.w-2,12};
                g.fill(pad,editing==midi?paper:unused?raised:0x455157,3);
                if(editing==midi)g.fill(pad.inset(2),partColor(part),2);
            }
            unsigned face=lit?amber:unused?(dark?well:raised):dark?well:phrase?teal:0xece6d9;
            unsigned accent=partColor(part);
            unsigned text=lit?ink:unused?muted:dark?(phrase?paper:accent):ink;
            g.fill(r,unused?edge:lit?0xbf6c25:accent,3);
            if(chosen&&!unused){
                g.fill({r.x,r.y,r.w,r.h-(dark?3:5)},dark?paper:ink,3);
                g.fill({r.x+1,r.y+1,r.w-2,r.h-(dark?5:7)},face,2);
            }else g.fill({r.x,r.y,r.w,r.h-(dark?3:5)},face,3);
            if(r.w<12)continue;
            bool showStroke=stroke&&!dark&&r.w>=19&&r.h>=94;
            noteName(g,r,midi,dark,lit?ink:unused?muted:dark?paper:0x454e50,showStroke);
            char s[]={shortcut,0};
            if(shortcut)g.center({r.x,r.y+r.h-19,r.w,15},s,text,mono);
            if(showStroke)g.center({r.x,r.y+r.h-31,r.w,12},stroke,lit?ink:0x787266,tiny);
        }
        if(limit){
            auto r=thumb();
            g.fill({area.x,r.cy()-3,area.w,6},surface,3);
            g.fill({r.x,r.cy()-5,r.w,10},0x424d51,5);
            for(int i:{-5,0,5})g.fill({r.cx()+i-1,r.cy()-3,2,6},teal,1);
        }
    }
    static void heading(theme::Brush& g,const char* part,const char* stroke,const char* headingText="ARTICULATION"){
        using namespace theme;
        g.frame(articulation,surface,10);
        g.text(32,663,headingText,sand,smallBold);
        g.right(260,663,part,teal);
        g.button(step(0),"<");g.button(step(1),">");
        g.center(fire,stroke,paper,title);
    }
};

// Show the complete MIDI range. Keep action numbers private to the rack.
struct RackPiano: Piano {
    int phrases,first;
    RackPiano(int start,int phraseBase,int,int,int scroll,int height=area.h,bool buttons=true)
        :Piano(0,128,scroll,height,buttons),phrases(phraseBase),first(start){}
    int action(int note)const{
        int j=note-first;
        if(j<0||j>=phrases+6)return -1;
        return j<6?phrases+j:j-6;
    }
    int actionAt(int x,int y)const{return action(indexAt(x,y));}
};

// Two banks of eight pads and a scrollable 128-note MIDI view. The host
// adapter decides what a tap or hold plays, including aliases and note-off.
struct PairPiano {
    int selected=0,stroke[2]{},shift=Piano::pixels(18)-Piano::halfSharp;
    int pianoNote=-1;
    bool scrolling=false;
    Piano keyboard()const{return {0,128,shift};}
    int noteAt(int x,int y)const{return keyboard().indexAt(x,y);}
    void select(int d,int first){
        selected=d;
        shift=keyboard().reveal(first+8*d,first+8*d+7);
    }
    int padIndex()const{return 8*selected+stroke[selected];}
    bool stepStroke(int x,int y){
        for(int i=0;i<2;++i)if(dockArrow(i).contains(x,y)){
            stroke[selected]=(stroke[selected]+(i?1:7))%8;
            return true;
        }
        return false;
    }
    bool beginPiano(int x,int y){
        if(!Piano::area.contains(x,y))return false;
        auto p=keyboard();
        startOffset=p.offset;
        startX=x;startY=y;
        pianoNote=p.indexAt(x,y);
        scrolling=onRail=Piano::rail.contains(x,y);
        if(onRail&&!p.thumb().contains(x,y)){
            startX=p.thumb().cx();
            movePiano(x);
        }
        return true;
    }
    bool movePiano(int x){
        if(!onRail&&pianoNote<0)return false;
        if(scrolling||std::abs(x-startX)>=5){
            scrolling=true;
            shift=keyboard().drag(startOffset,x-startX,onRail);
        }
        return true;
    }
    void cancelPiano(){
        pianoNote=-1;
        onRail=scrolling=false;
    }
    int endPiano(int x,int y){
        bool tap=movePiano(x)&&!scrolling&&std::abs(y-startY)<6;
        int note=tap&&pianoNote==noteAt(x,y)?pianoNote:-1;
        cancelPiano();
        return note;
    }
    static constexpr Dial gestureDial(){
        auto d=dockChoice();d.cc={};return d;
    }
    static void gesture(theme::Brush& g,int index,int count,const char* label,const char* selectorLabel="Gesture"){
        using namespace theme;
        g.center(dockLabel(0),selectorLabel,sand);
        gestureDial().paint(g,Entry{},-2,index+1,1,count,{});
        g.center(dockChoice().cc,label,teal,tiny);
    }
    void heading(theme::Brush& g,const char* part,const char* name,int midi,char key,
                 int index,int count,const char* selectorLabel="Gesture")const{
        using namespace theme;
        g.frame(Piano::articulation,surface,10);
        g.button(dockArrow(0),"<");g.button(dockArrow(1),">");
        char titleText[64],label[24];
        std::snprintf(titleText,sizeof titleText,"%s · %s",part,name);
        g.center(dockName,titleText,paper,bold);
        std::snprintf(label,sizeof label,"%d / %c",midi,key);
        gesture(g,index,count,label,selectorLabel);
    }
    // Compact aliases use the same IDs and edit state as the main panel.
    static void playControl(theme::Brush& g,const Entry& input,int j,const char* label,
                            int id,float v,float lo,float hi,Scale scale,int depth,float amount){
        g.center(dockLabel(j),label,theme::sand);
        dockDial(j).paint(g,input,id,v,lo,hi,scale);
        dockDial(j,true).paint(g,input,depth,amount,0,100,{"%"});
    }
    template<class Write>
    static bool playPress(int x,int y,bool right,Entry& input,Turn& turn,int& drag,int j,
                          int id,float v,float initial,Scale scale,int depth,float amount,Write write){
        bool outer=dockDial(j,true).contains(x,y);
        auto dial=dockDial(j,outer);
        if(!dial.contains(x,y))return false;
        int i=outer?depth:id;
        if(!dial.start(input,i,x,y,outer?Scale{"%"}:scale)){
            if(right)write(i,outer?0.f:initial);
            else{drag=i;turn={y,outer?amount:v};}
        }
        return true;
    }
private:
    int startOffset=0,startX=0,startY=0;
    bool onRail=false;
};

} // namespace pm::ui
