// SPDX-License-Identifier: MIT
#pragma once
#include "execution_editor.hpp"

namespace pm::ui::browser {
// Returns false for unrelated actions. The product consumes editor.audition and
// sends a draft snapshot to its audio engine without changing stored profiles.
template<class Editor,class Book,class Write>
bool executionAction(Editor& editor,Book book,int action,double value,double other,Write write,int selected=0){
    if(action==20){if(value<0)editor.cancel();else if(std::isfinite(value)&&value<128){editor.choose(int(value),selected);editor.ensure(book);}return true;}
    if(action<21||action>37||action==33||action==34||action==35||action==36)return false;
    if(!editor.open()||!std::isfinite(value)||!std::isfinite(other))return true;
    editor.ensure(book);auto& d=editor.draft;auto schema=book.schema(d.part);
    switch(action){
    case 21:{int part=int(std::clamp(value,0.,double(std::max(0,book.slots-1))));int count;if constexpr(requires{book.profileCount(part);})count=book.profileCount(part);else count=book.profileCount();d.assign(book,part,int(std::clamp(other,0.,double(std::max(0,count-1)))));editor.page=editor.fieldPage=0;editor.drag=-1;break;}
    case 22:if(value>=0&&value<book.layoutCount()&&book.layoutUsed(int(value))){d.layout=int(value);d.dirty=true;}break;
    case 23:d.mode=int(std::clamp(value,0.,2.));d.dirty=true;break;
    case 24:if(value>=0&&value<schema.count){int f=int(value);if(d.recipe.enabled(f))d.edit(f,schema.fields[f].clean(other));}break;
    case 25:break; // Reserved for compatibility with the original browser bridge.
    case 26:d.copy=value!=0;d.copyLayout=other!=0;break;
    case 27:if(value>=0&&value<pm::execution::nameWords)pm::execution::nameWord(d.name,int(value),other);break;
    case 28:if(value>=0&&value<pm::execution::nameWords)pm::execution::nameWord(d.layoutName,int(value),other);break;
    case 29:if(d.save(book,write))editor.cancel();break;
    case 30:editor.audition=true;break;
    case 31:editor.sceneEdit=value!=0&&(schema.hasPosition()||schema.sceneAudition);break;
    case 32:d.silent=value!=0;d.dirty=true;break;
    case 37:editor.place(book,value,other);break;
    default:break;
    }
    return true;
}
} // namespace pm::ui::browser
