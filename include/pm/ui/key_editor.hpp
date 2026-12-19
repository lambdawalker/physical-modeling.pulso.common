// SPDX-License-Identifier: MIT
#pragma once
#include "../play/execution.hpp"
#include "execution_surface.hpp"

namespace pm::ui {
struct KeyEditor {
    ExecutionSurface guide;
    static constexpr int surfaceDrag=10;
    int dragRoute=-1,dragFace=-1;
    template<class Build>
    void project(theme::Brush& g,Rect view,play::Book b,Build build){
        auto r=selection(b);
        guide.begin(view,r.part);
        build(guide,b.type(r.part));
        guide.paint(g,b.read(r));
    }
    void legend(theme::Brush& g,play::Book b,int y)const{
        auto r=selection(b);auto p=b.read(r);
        char text[80];
        std::snprintf(text,sizeof text,"%s %d   /   %s",partType(b.kind,r.part),r.part+1,
                      play::surface(b.type(r.part),p[play::Face]));
        g.text(32,y,text,theme::paper,mono);
        g.fill({225,y-8,9,9},theme::amber,4);
        std::snprintf(text,sizeof text,"X %d   Y %d",p[play::X],p[play::Y]);
        g.text(242,y,text,theme::amber,mono);
        g.fill({386,y-8,12,9},theme::teal,p[play::Shape]?0:4);
        std::snprintf(text,sizeof text,"±%d   ±%d   /   %d deg",p[play::SpreadX],p[play::SpreadY],p[play::Rotation]);
        g.text(406,y,text,theme::teal,mono);
    }
    int note=-1,preferred=0,tab=0,drag=-1;
    static constexpr int nameTag=30000,fieldTag=30001;
    char buffer[13]{};
    int length=0;
    bool full=false,confirm=false;
    static constexpr Rect frame{660,74,444,436},close{1060,82,32,28};
    static constexpr Rect layout(int i){return {672+85*i,118,80,28};}
    static constexpr Rect part{672,155,148,32},preset{828,155,264,32};
    static constexpr Rect page(int i){return {672+141*i,198,138,26};}
    static constexpr Rect gestureBox{672,237,218,30},faceBox{898,237,194,30};
    static constexpr Rect pad{672,236,184,184},shape{866,236,226,26};
    static constexpr Rect plot=pad.inset(7);
    static_assert(plot.w==plot.h);
    static constexpr Rect mode(int i){return {672+141*i,240,137,32};}
    static constexpr Rect footer(int i){return {672+85*i,466,80,32};}
    static constexpr Rect row(int j,int section){
        return section?Rect{866,268+31*j,226,29}:Rect{672,276+38*j,420,32};
    }
    static constexpr Rect track(Rect r){return {r.x+(r.w>250?132:59),r.y,r.w-(r.w>250?207:117),r.h};}
    static constexpr Rect number(Rect r){return {r.x+r.w-56,r.y,56,r.h};}
    bool open()const{return note>=0;}
    void choose(int n,int d){guide.clear();note=note==n?-1:n;preferred=std::max(d,0);drag=-1;full=confirm=false;}
    play::Route selection(play::Book b)const{
        auto r=b.route(note);
        return r.assigned()?r:play::Route{std::min(preferred,b.slots-1),0};
    }
    static const char* partType(play::Kind k,int d){
        using namespace play;
        if(k==Dueto)return d==2?"Bell":d?"Hembra":"Macho";
        if(k==Chispa)return d?"Macho":"Hembra";
        if(k==Semilla)return d?"Right":"Left";
        if(k==Surco)return "Scraper";
        return k==Foundry?"Bell":k==Madera?"Slot":"Drum";
    }
    static int rows(play::Kind k,int section){return section?5:k==play::Chispa?2:3;}
    static play::Field field(int j,int section){
        using namespace play;
        constexpr Field list[]={Pressure,PressureSpread,Release,X,Y,SpreadX,SpreadY,Rotation};
        return list[(section?3:0)+j];
    }
    static const char* caption(play::Kind k,int j,int section){
        using namespace play;
        if(section){
            const char* xy[]={"X","Y","X ±","Y ±","Angle"};
            const char* motion[]={"Travel","Force","T ±","F ±","Angle"};
            return k==Semilla?motion[j]:xy[j];
        }
        if(j==0)return k==Foundry||k==Campana||k==Semilla||k==Madera?"Grip":"Pressure";
        if(j==1)return "Variation";
        return k==Semilla?"Bounce":k==Surco?"Speed":"Release (ms)";
    }
    static void chart(theme::Brush& g,play::Kind k,play::Profile p){
        using namespace play;using namespace theme;
        g.frame(pad,well,6);
        // The square is the coordinate chart. Shade unplayable corners on heads.
        g.fill(plot,0x142024);
        int dim=plot.w-1;
        double a=p[Rotation]*.017453292519943295,c=std::cos(a),s=std::sin(a);
        int x=plot.x+int(std::lround(p[X]*dim/127.)),y=plot.y+dim-int(std::lround(p[Y]*dim/127.));
        double rx=std::max(.55,p[SpreadX]*dim/127.),ry=std::max(.55,p[SpreadY]*dim/127.);
        for(int j=0;j<=dim;j++){
            double v=2.*j/dim-1;
            int cut=p.disk(k)?int(std::ceil(.5*dim*(1-std::sqrt(std::max(0.,1-v*v))))):0;
            int first=-1,last=-1;
            for(int i=cut;i<=dim-cut;i++){
                double dx=plot.x+i-x,dy=y-plot.y-j;
                double u=(dx*c+dy*s)/rx,w=(dy*c-dx*s)/ry;
                if(p[Shape]?std::max(std::abs(u),std::abs(w))<=1:u*u+w*w<=1){if(first<0)first=i;last=i;}
            }
            g.fill({plot.x+cut,plot.y+j,dim-2*cut+1,1},p.disk(k)?0x223135:0x192326);
            if(first>=0){
                g.fill({plot.x+first,plot.y+j,last-first+1,1},0x228879);
                g.fill({plot.x+first,plot.y+j,1,1},teal);g.fill({plot.x+last,plot.y+j,1,1},teal);
            }
        }
        g.line(plot.cx(),plot.y,plot.cx(),plot.y+dim,edge,1);g.line(plot.x,plot.cy(),plot.x+dim,plot.cy(),edge,1);
        g.fill({x-6,y-6,12,12},amber,6);g.fill({x-3,y-3,6,6},ink,3);
    }
    void paint(theme::Brush& g,const Entry& input,play::Book b)const{
        using namespace play;using namespace theme;
        auto r=selection(b);auto k=b.type(r.part);auto p=b.read(r);auto active=b.route(note);
        unsigned tint=partColor(r.part);
        char label[96],name[24];b.name(r,name);
        constexpr const char* pitch[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        g.frame(frame,surface,10);
        std::snprintf(label,sizeof label,"%s%d   /   MIDI %d",pitch[note%12],note/12-1,note);
        g.text(674,101,label,paper,title);
        g.right(1046,101,active.silent()?"SILENT":active.assigned()?"EXECUTION":"LIVE",active.assigned()?tint:muted,smallBold);
        g.button(close,"X");
        for(int j=0;j<5;++j)g.button(layout(j),layouts[j],b.layout()==j);
        auto picker=[&](Rect cell,const char* text,unsigned color){
            g.frame(cell,well,6,color);g.center(cell,text,color,bold);
            g.text(cell.x+7,cell.cy()+4,"<",sand);g.right(cell.x+cell.w-7,cell.cy()+4,">",sand);
        };
        std::snprintf(label,sizeof label,"%s %d",partType(b.kind,r.part),r.part+1);
        picker(part,label,tint);
        std::snprintf(label,sizeof label,"%02d   %s",r.index+1,name);
        if(input.id==nameTag){g.frame(preset,well,6,teal);g.center(preset,length?buffer:"Type a name, then Enter",teal,mono);}
        else picker(preset,label,paper);
        const char* tabs[]={"Execution",k==Semilla?"Motion":"Position","MIDI input"};
        for(int j=0;j<3;j++)g.button(page(j),tabs[j],j==tab);
        if(tab==2){
            for(int i=0;i<3;i++)g.button(mode(i),modes[i],b.mode()==i);
            g.text(678,303,k==Semilla?"CC102   Travel      CC103   Force":"CC102   X distance      CC103   Y distance",sand,mono);
            const char* line1[]={"CC112 flips X. CC113 flips Y.","64 is neutral on each axis.","CC112 subtracts from X. CC113 subtracts from Y."};
            const char* line2[]={"0 to 63 positive   /   64 to 127 negative","0 gives -64. 127 gives +63.","Each offset is the positive value minus the negative."};
            const char* motion[]={"CC112 flips travel. CC113 flips force.","64 is neutral on each axis.","CC112 reduces travel. CC113 reduces force."};
            g.text(678,336,k==Semilla?motion[b.mode()]:line1[b.mode()],paper,bold);g.text(678,363,line2[b.mode()],paper);
            g.text(678,410,"All execution keys share this MIDI mode.",teal,bold);
            g.text(678,437,"Send controllers before the note on the same channel.",muted);
        }else{
            if(tab==0){picker(gestureBox,gesture(k,p[Gesture]),sand);picker(faceBox,play::surface(k,p[Face]),sand);}
            else{chart(g,k,p);picker(shape,p[Shape]?"Rectangle":"Ellipse",teal);}
            for(int j=0;j<rows(k,tab);j++){
                auto f=field(j,tab);auto cell=row(j,tab),bar=track(cell);
                g.text(cell.x+4,cell.cy()+4,caption(k,j,tab),sand,smallBold);
                int pos=int(std::lround(double(bar.w)*p[f]/maximum(k,f)));
                g.fill({bar.x,bar.cy()-2,bar.w,4},edge,2);
                if(pos)g.fill({bar.x,bar.cy()-2,pos,4},teal,2);
                g.fill({bar.x+pos-5,bar.cy()-5,10,10},teal,5);
                std::snprintf(label,sizeof label,"%d",p[f]);
                if(input.id==fieldTag+f)input.field(g,number(cell),label,amber);
                else g.center(number(cell),label,amber,mono);
            }
            g.center({672,427,420,28},full?"All eight copies are in use. Edit an existing profile.":confirm?"Reset this profile on all keys? Click Reset again.":guide.part>=0?
                (!guide.visible?"Orbit or zoom to see the point, or click a visible surface.":
                 active.assigned()?"Drag on the model. Copy first to edit only this key.":"Drag on the model to assign this profile."):
                active.assigned()?"Copy first to edit this key independently.":"Select a profile or click Assign to use these settings.",muted,smallBold);
        }
        for(int i=0;i<5;i++){
            const char* actions[]={active.assigned()?"Default":"Assign","Copy","Rename",active.silent()?"Default":"Silence","Reset"};
            g.button(footer(i),actions[i],(i==0&&!active.assigned())||(i==4&&confirm));
        }
    }
    template<class Write>void assign(play::Book b,play::Route r,Write write){
        write(b.base+b.keyId(note),r.code());
    }
    template<class Write>void change(play::Book b,play::Field f,int v,Write write){
        auto r=selection(b);
        write(b.base+b.start(r)+int(f),1+std::clamp(v,0,play::maximum(b.type(r.part),f)));
        if(!b.route(note).assigned())assign(b,r,write);
    }
    template<class Write>bool type(unsigned key,Entry& input,play::Book b,Write write){
        if(!open()||input.id<nameTag)return false;
        if(input.id==nameTag){
            if(key==27)input.cancel();
            else if(key==8&&length)buffer[--length]=0;
            else if(key==13||key==10){
                auto r=selection(b);
                if(length)for(int i=0;i<4;i++){
                    int v=0;
                    for(int j=0;j<3;j++)v|=int(buffer[3*i+j])<<(8*j);
                    write(b.base+b.start(r)+play::Fields+i,v);
                }
                input.cancel();
            }else if(key>=32&&key<=126&&length<12){buffer[length++]=char(key);buffer[length]=0;}
        }else input.key(key,[&](int i,float v){change(b,play::Field(i-fieldTag),int(std::clamp(v,0.f,800.f)),write);},[](int,int){});
        return true;
    }
    template<class Write>bool move(int x,int y,play::Book b,Write write){
        if(!open()||drag<0)return false;
        if(drag==surfaceDrag){
            auto r=selection(b);
            if(r.code()!=dragRoute||r.part!=guide.part){drag=-1;return true;}
            auto hit=guide.at(x,y);
            if(hit.face!=dragFace)return true;
            auto p=b.read(r);
            int oldFace=p[play::Face];
            p.v[play::Face]=hit.face;
            p.v[play::X]=int(std::lround(hit.x));
            p.v[play::Y]=int(std::lround(hit.y));
            p.project(b.type(r.part));
            if(oldFace!=hit.face)change(b,play::Face,hit.face,write);
            change(b,play::X,p[play::X],write);
            change(b,play::Y,p[play::Y],write);
        }else if(drag==9){
            change(b,play::X,int(std::round(127*Track{plot.x,plot.x+plot.w-1}.fraction(x))),write);
            change(b,play::Y,int(std::round(127*Track{plot.y+plot.h-1,plot.y}.fraction(y))),write);
        }else{
            auto bar=track(row(drag,tab));auto f=field(drag,tab);
            change(b,f,int(std::round(play::maximum(b.type(selection(b).part),f)*Track{bar.x,bar.x+bar.w}.fraction(x))),write);
        }
        return true;
    }
    template<class Write>bool down(int x,int y,bool right,Entry& input,play::Book b,Write write,bool cameraControl=false){
        using namespace play;
        drag=-1;
        if(!open())return false;
        auto in=[&](Rect r){return r.contains(x,y);};
        if(in(guide.view)){
            // The viewport belongs to the editor until it closes. Never
            // audition or orbit on a missed click. Lock the face on press.
            input.cancel();confirm=full=false;
            auto r=selection(b);
            if(right||guide.part!=r.part)return true;
            bool grab=guide.visible&&std::hypot(x-guide.anchorX,y-guide.anchorY)<=5;
            dragFace=grab?b.read(r)[Face]:guide.at(x,y).face;
            if(dragFace<0)return true;
            dragRoute=r.code();drag=surfaceDrag;
            if(!grab)move(x,y,b,write);
            return true;
        }
        if(!in(frame)){
            if(!cameraControl&&(y<634||x<287)){note=-1;confirm=false;guide.clear();}
            return false;
        }
        input.cancel();
        full=false;
        if(!in(footer(4)))confirm=false;
        if(in(close)){note=-1;guide.clear();return true;}
        for(int j=0;j<5;j++)if(in(layout(j))){write(b.base,j);return true;}
        for(int j=0;j<3;j++)if(in(page(j))){tab=j;return true;}
        auto r=selection(b);auto k=b.type(r.part);auto p=b.read(r);
        auto step=[&](Rect cell,int i,int n){return (n+i+(right||x<cell.cx()?-1:1))%n;};
        if(in(part)){r.part=step(part,r.part,b.slots);assign(b,r,write);}
        else if(in(preset)){r.index=step(preset,r.index,16);assign(b,r,write);}
        else if(in(footer(0)))assign(b,b.route(note).assigned()?Route{}:r,write);
        else if(in(footer(3)))assign(b,b.route(note).silent()?Route{}:Route{-2},write);
        else if(in(footer(4))){
            if(!confirm){confirm=true;tab=0;return true;}
            for(int j=0;j<Book::words;j++)write(b.base+b.start(r)+j,0);
            confirm=false;
        }
        else if(in(footer(2))){length=0;std::memset(buffer,0,sizeof buffer);input.begin(nameTag,Entry::Value);}
        else if(in(footer(1))){
            // Never overwrite an existing personal execution.
            for(int i=8;i<16;i++){
                Route dest{r.part,i};
                int start=b.start(dest);bool used=false;
                for(int j=0;j<Book::words;j++)used|=b.data[start+j]!=0;
                for(int j=Book::keys;j<Book::profiles;j++){
                    int code=int(b.data[j])-2;
                    if(code>=0&&code%16==i&&b.type(code/16)==k)used=true;
                }
                if(used||i==r.index)continue;
                for(int j=0;j<Fields;j++)write(b.base+start+j,p.v[j]+1);
                assign(b,dest,write);return true;
            }
            full=true;tab=0;
        }else if(tab==2){
            for(int j=0;j<3;j++)if(in(mode(j)))write(b.base+Book::modeId,j);
        }else if(!tab&&in(gestureBox))change(b,Gesture,step(gestureBox,p[Gesture],gestures(k)),write);
        else if(!tab&&in(faceBox))change(b,Face,step(faceBox,p[Face],faces(k)),write);
        else if(tab&&in(shape))change(b,Shape,!p[Shape],write);
        else if(tab&&in(pad)){drag=9;move(x,y,b,write);}
        else for(int j=0;j<rows(k,tab);j++)if(in(row(j,tab))){
            if(in(number(row(j,tab))))input.begin(fieldTag+field(j,tab),Entry::Value);
            else{drag=j;move(x,y,b,write);}
        }
        return true;
    }
};
}
