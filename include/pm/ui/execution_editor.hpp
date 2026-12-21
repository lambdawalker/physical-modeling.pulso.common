// SPDX-License-Identifier: MIT
#pragma once
#include "key_editor.hpp"
#include "surface_pad.hpp"
#include "../play/execution_model.hpp"
#include <string>
#include <vector>

namespace pm::ui {
// Book and Draft belong to the product. No parameter write occurs until Save;
// every gesture, typed value and audition uses the same isolated C++ draft.
template<class Book,class Draft>
struct ExecutionEditor:KeyEditor {
    mutable Draft draft;
    SurfacePad pad;
    bool sceneEdit=false,audition=false,physicalShape=true;
    int page=0,fieldPage=0,editName=0,affectedPage=-1,previewIndex=0;
    double dragValue=0,startX=0,startY=0;
    int dragY=0,dragX=0;
    static constexpr int fieldTag=50000;
    static constexpr Rect box{20,76,1080,690},map{40,235,310,310};
    static constexpr Rect saveBox{930,716,145,32},cancelBox{770,716,145,32};
    void ensure(Book b)const{if(open()&&draft.note!=note)draft.load(b,note,preferred);}
    void choose(int n,int selected){KeyEditor::choose(n,selected);draft.note=-1;page=fieldPage=0;sceneEdit=false;affectedPage=-1;editName=0;audition=false;}
    void cancel(){pad.up();pad.settings=false;note=draft.note=-1;sceneEdit=false;drag=-1;audition=false;guide.clear();}
    play::Route selection(Book b)const{ensure(b);return {draft.part,draft.profile};}
    auto schema(Book b)const{return b.schema(draft.part);}
    int profiles(Book b)const{if constexpr(requires{b.profileCount(draft.part);})return b.profileCount(draft.part);else return b.profileCount();}
    std::string partName(Book b,int part)const {
        if constexpr(requires{b.partName(part);})return b.partName(part);
        char text[64];std::snprintf(text,sizeof text,"%s %d",KeyEditor::partType(b.kind,part),part+1);return text;
    }
    std::vector<int> fields(Book b)const {
        auto s=schema(b);std::vector<int> out;
        for(int f=0;f<s.count;f++)if(s.fields[f].group==page&&!s.child(f)&&f!=s.action&&f!=s.position.face)out.push_back(f);
        return out;
    }
    static Rect cell(int row){return {385+(row%3)*230,235+(row/3)*108,215,101};}
    static Dial dial(int row,bool paired=false,bool outer=false){auto r=cell(row);return {{r.cx()-25,r.y+23,50,50},{r.x+12+(paired&&outer?96:0),r.y+76,paired?91:r.w-24,22},{},paired?(outer?2:1):0};}
    static int decimals(double step){return step>=1?0:step>=.1?1:step>=.01?2:3;}
    play::Profile point(Book b)const {
        ensure(b);auto s=schema(b);auto p=play::Profile{};auto pos=s.position;
        auto value=[&](int f,double fallback=0.){return s.valid(f)?double(draft.recipe[f]):fallback;};
        auto normal=[&](int f){const auto& spec=s.fields[f];return (value(f)-spec.lo)*127/std::max(1e-12,spec.hi-spec.lo);};
        p.v[play::X]=s.hasPosition()?int(std::round(normal(pos.x))):64;
        p.v[play::Y]=s.hasPosition()?int(std::round(normal(pos.y))):64;
        p.v[play::SpreadX]=int(std::round(value(pos.xVariation)*1.27));p.v[play::SpreadY]=int(std::round(value(pos.yVariation)*1.27));
        p.v[play::Rotation]=int(value(pos.rotation));p.v[play::Shape]=int(value(pos.shape));p.v[play::Face]=int(value(pos.face));
        return p;
    }
    execution::Surface surface(Book b,int face)const {
        if constexpr(requires{b.surface(draft.part,face);})return b.surface(draft.part,face);
        else {auto p=point(b);p.v[play::Face]=face;return {p.disk(b.type(draft.part))?execution::SurfaceShape::disk:execution::SurfaceShape::rectangle};}
    }
    SurfaceMap surfaceMap(Book b)const{return {surface(b,point(b)[play::Face]),physicalShape};}
    void placeMap(Book b,int x,int y){auto s=schema(b);auto p=s.position;auto xy=surfaceMap(b).inverse(double(x-map.x-4)/(map.w-8),1.-double(y-map.y-4)/(map.h-8));place(b,s.fields[p.x].lo+xy.x*(s.fields[p.x].hi-s.fields[p.x].lo),s.fields[p.y].lo+xy.y*(s.fields[p.y].hi-s.fields[p.y].lo));}
    SurfacePad::State padState(Book b)const{auto q=point(b);auto s=schema(b);auto f=s.position.face;int count=s.valid(f)?s.fields[f].choiceCount:1;return {surface(b,q[play::Face]),q[play::Face],std::max(1,count),double(q[play::X]),double(q[play::Y]),q[play::SpreadX]/1.27,q[play::SpreadY]/1.27,double(q[play::Rotation]),bool(q[play::Shape])};}
    void padEdit(Book b,SurfacePad::Event event,double value,double other){auto s=schema(b);auto p=s.position;auto edit=[&](int f,double v){if(s.valid(f)&&draft.recipe.enabled(f))draft.edit(f,s.fields[f].clean(v));};switch(event){
        case SurfacePad::Position:if(s.hasPosition())place(b,s.fields[p.x].lo+value/127*(s.fields[p.x].hi-s.fields[p.x].lo),s.fields[p.y].lo+other/127*(s.fields[p.y].hi-s.fields[p.y].lo));break;
        case SurfacePad::Face:if(s.valid(p.face))edit(p.face,s.fields[p.face].lo+value*std::max(1.,s.fields[p.face].step));break;
        case SurfacePad::Variation:edit(p.xVariation,value);edit(p.yVariation,other);break;
        case SurfacePad::Rotation:edit(p.rotation,value);break;
        case SurfacePad::Shape:edit(p.shape,value);break;
        case SurfacePad::Audition:audition=true;break;
    }}
    void placeSurface(Book b,ExecutionSurface::Point hit){auto s=schema(b);auto p=s.position;if(!s.hasPosition()||hit.face<0||!draft.recipe.enabled(p.x)||!draft.recipe.enabled(p.y))return;if(s.valid(p.face)){if(!draft.recipe.enabled(p.face)&&draft.recipe[p.face]!=hit.face)return;if(draft.recipe.enabled(p.face))draft.edit(p.face,hit.face);}auto& x=s.fields[p.x];auto& y=s.fields[p.y];place(b,x.lo+hit.x*(x.hi-x.lo)/127.,y.lo+hit.y*(y.hi-y.lo)/127.);}
    void place(Book b,double x,double y){auto s=schema(b);auto p=s.position;if(!s.hasPosition()||!draft.recipe.enabled(p.x)||!draft.recipe.enabled(p.y))return;draft.edit(p.x,x);draft.edit(p.y,y);draft.recipe.project();draft.dirty=true;}
    template<class Build>void project(theme::Brush& g,Rect view,Book b,Build build){ensure(b);if(!sceneEdit||(!schema(b).hasPosition()&&!schema(b).sceneAudition)){guide.clear();return;}guide.begin(view,draft.part);build(guide,b.type(draft.part));if(schema(b).hasPosition())guide.paint(g,point(b));}
    void legend(theme::Brush&,Book,int)const{}
    std::vector<std::string> affectedKeys(Book b)const {
        std::vector<std::string> lines;draft.affected(b,[&](int layout,int n,int part){char name[128],line[256];b.layoutName(layout,name);std::snprintf(line,sizeof line,"%s / MIDI %d / %s",name,n,partName(b,part).c_str());lines.emplace_back(line);});return lines;
    }
    auto previews(Book b)const{if constexpr(requires{b.previews(draft.recipe);})return b.previews(draft.recipe);else return std::vector<execution::Preview>{b.preview(draft.recipe)};}
    // The native graph consumes the same physical samples as the HTML view.
    static void graph(theme::Brush& g,Rect bounds,const execution::Preview& q){
        using namespace theme;
        g.frame(bounds,well,6);g.text(bounds.x+8,bounds.y+19,q.title,paper,smallBold);
        Rect plot{bounds.x+12,bounds.y+30,bounds.w-24,bounds.h-55};
        g.line(plot.x,plot.y,plot.x,plot.y+plot.h,edge);g.line(plot.x,plot.y+plot.h,plot.x+plot.w,plot.y+plot.h,edge);
        auto x=[&](double v){return plot.x+int(std::round(std::clamp(v/std::max(q.xMax,1e-12),0.,1.)*plot.w));};
        auto y=[&](double v){return plot.y+plot.h-int(std::round(std::clamp((v-q.yMin)/std::max(q.yMax-q.yMin,1e-12),0.,1.)*plot.h));};
        for(std::size_t j=1;j<q.points.size();j++){auto a=q.points[j-1],b=q.points[j];if(std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(b.x)&&std::isfinite(b.y))g.line(x(a.x),y(a.y),x(b.x),y(b.y),teal,2);}
        char label[128];std::snprintf(label,sizeof label,"0 - %.3g %s / %s",q.xMax,q.xLabel,q.yLabel);g.text(bounds.x+8,bounds.y+bounds.h-8,label,muted,tiny);
    }
    void paint(theme::Brush& g,const Entry& input,Book b){
        using namespace theme;ensure(b);auto s=schema(b);char text[256],name[128];
        if(sceneEdit){g.frame({660,74,444,498},backgroundColor,10);g.text(680,110,"Play the draft on the instrument",teal,title);g.text(680,154,s.hasPosition()?"Click to place and audition. Drag to edit position.":"Click the selected instrument to audition.",paper);g.text(680,184,"Middle-drag to orbit. Scroll to zoom.",paper);g.button({680,270,400,40},"Return to profile editor");return;}
        g.frame(box,backgroundColor,10);g.text(40,104,"Execution profile",paper,title);
        std::snprintf(text,sizeof text,"MIDI %d / %s",note,partName(b,draft.part).c_str());g.text(360,104,text,teal);g.button({720,84,355,27},draft.silent?"Key disabled":"Key enabled",!draft.silent);
        b.layoutName(draft.layout,name);g.button({40,124,210,32},draft.copyLayout?draft.layoutName.c_str():name);g.button({255,124,90,32},draft.copyLayout?"New":"Edit",draft.copyLayout);
        b.name({draft.part,draft.profile},name);g.button({370,124,230,32},draft.copy?draft.name.c_str():name);g.button({605,124,90,32},draft.copy?"Copy":"Shared",draft.copy);
        g.button({720,124,160,32},partName(b,draft.part).c_str());g.button({890,124,185,32},"Audition");
        int affected=0;draft.affected(b,[&](int,int,int){affected++;});std::snprintf(text,sizeof text,"%s / %d affected assignments",draft.copy?"New profile for this key":"Edit shared profile",draft.copy?1:affected);g.button({40,163,640,25},text);
        g.button({720,163,160,25},play::modes[std::clamp(draft.mode,0,2)]);
        if(s.valid(s.action)){const auto& f=s.fields[s.action];const char* label=f.choice(draft.recipe[s.action]);g.button({890,163,185,25},label?label:f.name);}
        int groupWidth=1035/std::max(1,s.groupCount);for(int i=0;i<s.groupCount;i++)g.button({40+i*groupWidth,194,groupWidth-8,28},s.groups[i],page==i);
        auto curves=previews(b);previewIndex=std::clamp(previewIndex,0,std::max(0,int(curves.size())-1));auto preview=curves.empty()?execution::Preview{}:curves[previewIndex];
        if(s.hasPosition()){
            pad.box=map;pad.physical=physicalShape;pad.paint(g,padState(b));
            g.button({40,550,310,30},"Edit on 3D instrument");graph(g,{40,589,310,110},preview);
        }else {graph(g,{40,235,310,300},preview);if(s.sceneAudition)g.button({40,550,310,30},"Play on 3D instrument");}
        if(curves.size()>1)g.text(45,s.hasPosition()?704:592,"Click graph for next physical curve",muted,tiny);
        auto fs=fields(b);int pages=std::max(1,(int(fs.size())+11)/12);fieldPage=std::clamp(fieldPage,0,pages-1);
        for(int row=0;row<12&&fieldPage*12+row<int(fs.size());row++){
            int f=fs[fieldPage*12+row];const auto& spec=s.fields[f];auto r=cell(row);bool enabled=draft.recipe.enabled(f);int var=spec.variation;
            g.text(r.x+8,r.y+16,spec.name,enabled?paper:muted,smallBold);
            if(s.valid(spec.selector)){const auto& select=s.fields[spec.selector];const char* label=select.choice(draft.recipe[spec.selector]);g.button({r.x+102,r.y+1,105,21},label?label:select.name);}
            if(spec.toggle){g.button({r.x+12,r.y+35,r.w-24,32},draft.recipe[f]?"On":"Off",draft.recipe[f]);continue;}
            auto control=dial(row,s.valid(var));control.paint(g,input,fieldTag+f,draft.recipe[f],spec.lo,std::max(spec.lo+1e-12,spec.hi),{spec.unit,decimals(spec.step)},-1,enabled?amber:muted);
            if(s.valid(var)){auto& v=s.fields[var];dial(row,true,true).paint(g,input,fieldTag+var,draft.recipe[var],v.lo,std::max(v.lo+1e-12,v.hi),{v.unit,decimals(v.step)});}
            if(auto label=spec.choice(draft.recipe[f])){g.fill(control.value,backgroundColor);g.center(control.value,label,enabled?amber:muted,smallBold);}
            if(s.valid(spec.selector)&&!draft.recipe[f==spec.selector?f:spec.selector]&&!enabled){g.fill(control.value,backgroundColor);g.center(control.value,"Incoming",muted,smallBold);}
        }
        if(pages>1){g.button({385,676,100,25},"Previous");g.button({490,676,100,25},"Next");}
        if(editName)g.text(600,695,editName==1?draft.name.c_str():draft.layoutName.c_str(),amber);
        else if(!draft.error.empty())g.text(385,695,draft.error.c_str(),amber);
        g.button(cancelBox,"Cancel");g.button(saveBox,"Save",true);
        if(affectedPage>=0){auto rows=affectedKeys(b);affectedPage=std::clamp(affectedPage,0,std::max(0,(int(rows.size())-1)/15));g.frame({365,230,710,470},backgroundColor,10);g.text(385,258,"Shared profile assignments",teal,title);for(int j=0;j<15&&affectedPage*15+j<int(rows.size());j++)g.text(385,287+j*24,rows[affectedPage*15+j].c_str(),paper);g.button({385,655,160,30},"Previous");g.button({555,655,160,30},"Next");g.button({890,655,160,30},"Close list");}
    }
    bool scroll(int x,int y,double step,bool ctrl,bool shift,Book b){
        if(!open()||sceneEdit){return false;}if(affectedPage>=0){affectedPage=std::max(0,affectedPage+(step>0?-1:1));return true;}
        if(pad.scroll(x,y,step,padState(b),[&](auto event,double v,double o){padEdit(b,event,v,o);}))return true;
        auto s=schema(b);auto fs=fields(b);if(ctrl)for(int row=0;row<12&&fieldPage*12+row<int(fs.size());row++)if(cell(row).contains(x,y)){int f=fs[fieldPage*12+row];if(shift&&s.valid(s.fields[f].variation))f=s.fields[f].variation;if(draft.recipe.enabled(f))draft.edit(f,s.fields[f].clean(draft.recipe[f]+(step>0?1:-1)*(s.fields[f].step>0?s.fields[f].step:1)));break;}return true;
    }
    template<class Write>bool type(unsigned key,Entry& input,Book b,Write){
        if(!open()){return false;}ensure(b);
        if(editName){auto& name=editName==1?draft.name:draft.layoutName;if(key==13||key==27)editName=0;else if(key==8||key==127){if(!name.empty())name.pop_back();}else if(key>=32&&key<127&&name.size()<24)name+=char(key);return true;}
        if(key==27){input.cancel();if(sceneEdit)sceneEdit=false;else if(affectedPage>=0)affectedPage=-1;else cancel();return true;}
        auto s=schema(b);input.key(key,[&](int id,float value){int f=id-fieldTag;if(s.valid(f)&&draft.recipe.enabled(f))draft.edit(f,s.fields[f].clean(value));},[](int,int){});return true;
    }
    template<class Write>bool move(int x,int y,Book b,Write){
        if(!open()||(sceneEdit&&drag<0)){return false;}ensure(b);auto s=schema(b);auto p=s.position;
        if(drag==1000)return pad.move(x,y,padState(b),[&](auto event,double v,double o){padEdit(b,event,v,o);});
        if(drag<0)pad.up();
        if(drag==surfaceDrag&&guide.part==draft.part){auto hit=guide.at(x,y);if(hit.face==dragFace)placeSurface(b,hit);}
        if(drag>=200&&s.valid(drag-200)){int f=drag-200;if(draft.recipe.enabled(f))draft.edit(f,s.fields[f].clean(dragValue+(dragY-y)*(s.fields[f].hi-s.fields[f].lo)/160.));}
        if(drag==100&&s.hasPosition())placeMap(b,x,y);
        if(drag==101){if(s.valid(p.xVariation)&&draft.recipe.enabled(p.xVariation))draft.edit(p.xVariation,startX+100.*(x-dragX)/map.w);if(s.valid(p.yVariation)&&draft.recipe.enabled(p.yVariation))draft.edit(p.yVariation,startY-100.*(y-dragY)/map.h);}
        return true;
    }
    template<class Write>bool down(int x,int y,bool right,Entry& input,Book b,Write write,bool viewControl=false){
        if(!open()){return false;}ensure(b);auto s=schema(b);
        if(sceneEdit){if(viewControl)return false;if(Rect{680,270,400,40}.contains(x,y))sceneEdit=false;else if(guide.part==draft.part&&guide.view.contains(x,y)){auto hit=guide.at(x,y);if(hit.face>=0){placeSurface(b,hit);audition=true;if(!right&&s.hasPosition()){drag=surfaceDrag;dragFace=hit.face;}}}return true;}
        if(affectedPage>=0){if(Rect{385,655,160,30}.contains(x,y))affectedPage=std::max(0,affectedPage-1);else if(Rect{555,655,160,30}.contains(x,y))affectedPage++;else if(Rect{890,655,160,30}.contains(x,y))affectedPage=-1;return true;}
        if(cancelBox.contains(x,y)||!box.contains(x,y)){input.cancel();cancel();return true;}
        if(saveBox.contains(x,y)){input.cancel();if(draft.save(b,write))cancel();return true;}
        if(Rect{890,124,185,32}.contains(x,y)){audition=true;return true;}
        if(Rect{40,163,640,25}.contains(x,y)){affectedPage=0;return true;}
        if(Rect{720,84,355,27}.contains(x,y)){draft.silent=!draft.silent;return true;}
        if(Rect{720,163,160,25}.contains(x,y)){draft.mode=(draft.mode+1)%3;draft.dirty=true;return true;}
        if(s.valid(s.action)&&Rect{890,163,185,25}.contains(x,y)){auto& f=s.fields[s.action];draft.edit(s.action,draft.recipe[s.action]>=f.hi?f.lo:draft.recipe[s.action]+std::max(1.,f.step));return true;}
        if(Rect{40,124,210,32}.contains(x,y)){if(draft.copyLayout)editName=2;else for(int n=1;n<=b.layoutCount();n++){int l=(draft.layout+n)%b.layoutCount();if(b.layoutUsed(l)){draft.layout=l;break;}}return true;}
        if(Rect{255,124,90,32}.contains(x,y)){draft.copyLayout=!draft.copyLayout;if(draft.copyLayout){draft.layoutName="";editName=2;}return true;}
        if(Rect{370,124,230,32}.contains(x,y)){if(draft.copy)editName=1;else draft.select(b,(draft.profile+1)%std::max(1,profiles(b)));return true;}
        if(Rect{605,124,90,32}.contains(x,y)){draft.copy=!draft.copy;if(draft.copy){draft.name="";editName=1;}return true;}
        if(Rect{720,124,160,32}.contains(x,y)){draft.assign(b,(draft.part+1)%std::max(1,b.slots),draft.profile);drag=-1;page=fieldPage=0;input.cancel();return true;}
        int groupWidth=1035/std::max(1,s.groupCount);for(int i=0;i<s.groupCount;i++)if(Rect{40+i*groupWidth,194,groupWidth-8,28}.contains(x,y)){page=i;fieldPage=0;input.cancel();return true;}
        if((s.hasPosition()||s.sceneAudition)&&Rect{40,550,310,30}.contains(x,y)){sceneEdit=true;return true;}
        if(s.hasPosition()&&map.contains(x,y)){pad.box=map;pad.physical=physicalShape;pad.down(x,y,right,padState(b),[&](auto event,double v,double o){padEdit(b,event,v,o);},shiftDialDrag);physicalShape=pad.physical;drag=pad.drag>=0?1000:-1;return true;}
        if((s.hasPosition()?Rect{40,589,310,110}:Rect{40,235,310,340}).contains(x,y)){auto curves=previews(b);if(!curves.empty())previewIndex=(previewIndex+1)%int(curves.size());return true;}
        auto fs=fields(b);if(Rect{385,676,100,25}.contains(x,y)){fieldPage=std::max(0,fieldPage-1);return true;}if(Rect{490,676,100,25}.contains(x,y)){fieldPage=std::min((int(fs.size())-1)/12,fieldPage+1);return true;}
        for(int row=0;row<12&&fieldPage*12+row<int(fs.size());row++)if(cell(row).contains(x,y)){
            int f=fs[fieldPage*12+row],var=s.fields[f].variation;auto r=cell(row);
            int select=s.fields[f].selector;if(s.valid(select)&&Rect{r.x+102,r.y+1,105,21}.contains(x,y)){if(draft.recipe.enabled(select)){auto& spec=s.fields[select];draft.edit(select,draft.recipe[select]>=spec.hi?spec.lo:draft.recipe[select]+std::max(1.,spec.step));}return true;}
            bool outer=s.valid(var)&&(shiftDialDrag||dial(row,true,true).contains(x,y));auto control=dial(row,s.valid(var),outer);if(outer)f=var;
            if(!draft.recipe.enabled(f)){return true;}const auto& spec=s.fields[f];
            if(spec.toggle)draft.edit(f,!draft.recipe[f]);
            else if(control.value.contains(x,y)&&spec.choices)draft.edit(f,draft.recipe[f]>=spec.hi?spec.lo:draft.recipe[f]+std::max(1.,spec.step));
            else if(control.value.contains(x,y))input.begin(fieldTag+f,Entry::Value,{spec.unit,decimals(spec.step)});
            else if(right)draft.edit(f,spec.initial);
            else {drag=200+f;dragY=y;dragValue=draft.recipe[f];}return true;
        }
        return true;
    }
};
} // namespace pm::ui
