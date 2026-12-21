// SPDX-License-Identifier: MIT
#pragma once
#include <emscripten.h>
#include "pm/ui/execution_actions.hpp"
#include "surface-map.hpp"

namespace pm::ui::browser {
// Publish after browserAction and from browserLayout. Attach this object as
// key: Module.pulsoExecution in the existing onLayout payload.
template<class Editor,class Book>void execution(Editor& editor,Book book){
    if(!editor.open()){EM_ASM({Module.pulsoExecution=null;});return;}
    editor.ensure(book);auto& d=editor.draft;auto schema=book.schema(d.part);
    EM_ASM({Module.pulsoExecution=({version:1,note:$0,part:$1,profile:$2,layout:$3,mode:$4,copy:!!$5,copyLayout:!!$6,silent:!!$7,scene:!!$8,name:UTF8ToString($9),layoutName:UTF8ToString($10),error:UTF8ToString($11),description:UTF8ToString($12),action:$13,values:[],specs:[],groups:[],layouts:[],profiles:[],parts:[],affected:[]});},d.note,d.part,d.profile,d.layout,d.mode,d.copy,d.copyLayout,d.silent,editor.sceneEdit,d.name.c_str(),d.layoutName.c_str(),d.error.c_str(),schema.description,schema.action);
    EM_ASM({Module.pulsoExecution.sceneAudition=!!$0;},schema.sceneAudition);
    for(int group=0;group<schema.groupCount;group++)EM_ASM({Module.pulsoExecution.groups.push(UTF8ToString($0));},schema.groups[group]);
    for(int f=0;f<schema.count;f++){
        const auto& s=schema.fields[f];
        EM_ASM({Module.pulsoExecution.values.push($0);Module.pulsoExecution.specs.push({name:UTF8ToString($1),unit:UTF8ToString($2),min:$3,max:$4,initial:$5,group:$6,symbol:UTF8ToString($7),step:$8,variation:$9,toggle:!!$10,selector:$11,hint:UTF8ToString($12),enabled:!!$13,choices:[]});},d.recipe[f],s.name,s.unit,s.lo,s.hi,s.initial,s.group,s.symbol,s.step,s.variation,s.toggle,s.selector,s.hint,d.recipe.enabled(f));
        for(int c=0;c<s.choiceCount;c++)EM_ASM({Module.pulsoExecution.specs[$0].choices.push(UTF8ToString($1));},f,s.choices[c]);
    }
    char name[128];
    for(int p=0;p<editor.profiles(book);p++){book.name({d.part,p},name);EM_ASM({Module.pulsoExecution.profiles.push({id:$0,name:UTF8ToString($1)});},p,name);}
    for(int l=0;l<book.layoutCount();l++)if(book.layoutUsed(l)){book.layoutName(l,name);EM_ASM({Module.pulsoExecution.layouts.push({id:$0,name:UTF8ToString($1)});},l,name);}
    for(int p=0;p<book.slots;p++){auto label=editor.partName(book,p);EM_ASM({Module.pulsoExecution.parts.push({id:$0,name:UTF8ToString($1)});},p,label.c_str());}
    d.affected(book,[](int layout,int note,int part){EM_ASM({Module.pulsoExecution.affected.push({layout:$0,note:$1,part:$2});},layout,note,part);});
    auto pos=schema.position;
    if(schema.hasPosition()){
        auto p=editor.point(book);
        EM_ASM({Module.pulsoExecution.position=({x:$0,y:$1,xVariation:$2,yVariation:$3,rotation:$4,shape:$5,face:$6,disk:!!$7,normalized:[$8,$9,$10,$11,$12,$13]});},pos.x,pos.y,pos.xVariation,pos.yVariation,pos.rotation,pos.shape,pos.face,p.disk(book.type(d.part)),p[play::X],p[play::Y],p[play::SpreadX],p[play::SpreadY],p[play::Rotation],p[play::Shape]);
        EM_ASM({Object.assign(Module.pulsoExecution.position,{surfaceId:$0,surfaces:[]});},p[play::Face]);
        int count=schema.valid(pos.face)?schema.fields[pos.face].choiceCount:0;
        for(int n=0;n<std::max(1,count);n++){
            int face=count?int(schema.fields[pos.face].lo+n*std::max(1.,schema.fields[pos.face].step)):p[play::Face];
            const char* label=count?schema.fields[pos.face].choices[n]:"Surface";
            auto surface=editor.surface(book,face);
            pm::ui::browser::surface(surface);
            EM_ASM({Module.pulsoExecution.position.surfaces.push(Object.assign({id:$0,name:UTF8ToString($1)},Module.pulsoSurface));},face,label);
        }
    }else EM_ASM({Module.pulsoExecution.position=null;});
    EM_ASM({Module.pulsoExecution.previews=[];});
    for(auto preview:editor.previews(book)){
        EM_ASM({Module.pulsoExecution.previews.push({title:UTF8ToString($0),xLabel:UTF8ToString($1),yLabel:UTF8ToString($2),xMax:$3,yMax:$4,yMin:$5,points:[]});},preview.title,preview.xLabel,preview.yLabel,preview.xMax,preview.yMax,preview.yMin);
        for(auto p:preview.points)if(std::isfinite(p.x)&&std::isfinite(p.y))EM_ASM({Module.pulsoExecution.previews[Module.pulsoExecution.previews.length-1].points.push([$0,$1]);},p.x,p.y);
    }
    EM_ASM({Module.pulsoExecution.preview=Module.pulsoExecution.previews[0]||null;});
}
} // namespace pm::ui::browser
