// SPDX-License-Identifier: MIT
#include <pm/ui/execution_actions.hpp>
#include <cassert>
#include <limits>
#include <array>
using namespace pm;
namespace fixture {
inline constexpr const char* groups[]={"Position","Velocity","Motion"};
inline constexpr const char* source[]={"From MIDI","Fixed"};
inline constexpr execution::Spec specs[]={
    {"X","",0,127,64,0,"x",1,2},{"Y","",0,127,64,0,"y",1,3},
    {"X variation","%",0,100,0,0},{"Y variation","%",0,100,0,0},
    {"Velocity","",1,127,100,1,"velocity",1,5,nullptr,0,false,6},
    {"Velocity variation","%",0,100,0,1},{"Velocity source","",0,1,0,1,"source",1,-1,source,2},
    {"Speed","m/s",-2,2,.5,2,"speed",.1}};
struct Recipe {
    double values[8]{64,64,0,0,100,0,0,.5};
    bool positionEnabled=true;
    double operator[](int f)const{return values[f];}
    bool enabled(int f)const{return f<4?positionEnabled:f!=4||values[6]!=0;}
    void set(int f,double v){if(f>=0&&f<8)values[f]=specs[f].clean(v);}
    void project(){values[0]=std::clamp(values[0],0.,127.);values[1]=std::clamp(values[1],0.,127.);}
};
struct Store {Recipe recipes[2][48];};
struct Book {
    Store* store;int slots=2;play::Kind kind=play::Dueto;
    execution::Schema schema(int part)const{auto s=execution::Schema{specs,8,groups,3,part==0?execution::Position{0,1,2,3}:execution::Position{}};s.sceneAudition=true;return s;}
    int profileCount()const{return 48;}int layoutCount()const{return 13;}bool layoutUsed(int l)const{return l<5;}
    play::Kind type(int part)const{return part?play::Campana:play::Dueto;}
    void name(play::Route r,char* s)const{std::snprintf(s,128,"Profile %d",r.index);}
    void layoutName(int l,char* s)const{std::snprintf(s,128,"Layout %d",l);}
    execution::Preview preview(const Recipe& q)const{return {"Motion","ms","m/s",100,2,{{0,0},{50,q[7]},{100,0}},-2};}
};
struct Draft {
    int note=-1,part=0,profile=0,layout=0,mode=0;Recipe recipe;
    bool copy=false,copyLayout=false,dirty=false,silent=false;
    std::string name="Profile",layoutName="Layout",error;
    void load(Book b,int n,int selected){note=n;part=selected;recipe=b.store->recipes[part][profile];dirty=false;}
    void select(Book b,int p){profile=p;recipe=b.store->recipes[part][profile];}
    void assign(Book b,int p,int profileId){part=p;select(b,std::clamp(profileId,0,b.profileCount()-1));}
    void edit(int f,double v){recipe.set(f,v);dirty=true;}
    template<class Fn>void affected(Book,Fn fn)const{if(!copy){fn(0,36,part);fn(1,38,part);}}
    template<class Write>bool save(Book b,Write write){if(copy&&!execution::validName(name)){error="Invalid name";return false;}for(int f=0;f<8;f++)write(f,recipe[f]);b.store->recipes[part][profile]=recipe;dirty=false;return true;}
};
struct Brush:ui::theme::Brush {
    int lines=0;
    void fill(ui::Rect,unsigned,int=0)override{}
    void line(int,int,int,int,unsigned,double)override{lines++;}
    int measure(const char* s,ui::Type)override{return int(std::strlen(s))*6;}
    void text(int,int,const char*,unsigned,ui::Type)override{}
};
}
int main(){
    using namespace fixture;
    Store store;Book book{&store};ui::ExecutionEditor<Book,Draft> editor;ui::Entry input;Brush brush;
    int writes=0;auto write=[&](int,double){writes++;};
    editor.choose(36,0);editor.ensure(book);assert(editor.draft.note==36);assert(editor.profiles(book)==48);
    editor.draft.edit(0,91);editor.paint(brush,input,book);assert(writes==0&&store.recipes[0][0][0]==64);assert(brush.lines>0);
    // The physical outline toggle is view-only, independent of recipe scatter.
    const auto oldX=editor.draft.recipe[0];editor.down(50,350,false,input,book,write);assert(!editor.physicalShape&&editor.draft.recipe[0]==oldX&&writes==0);
    editor.down(50,350,false,input,book,write);assert(editor.physicalShape&&writes==0);
    // Native map, curve, number entry and cancel all share the isolated draft.
    editor.down(195,390,false,input,book,write);editor.move(300,300,book,write);assert(writes==0);editor.drag=-1;
    editor.type(27,input,book,write);assert(!editor.open());editor.choose(36,0);editor.ensure(book);assert(editor.draft.recipe[0]==64);
    // Conditional controls cannot be written while velocity comes from MIDI.
    editor.page=1;editor.scroll(400,250,1,true,false,book);assert(editor.draft.recipe[4]==100);
    editor.draft.edit(6,1);editor.scroll(400,250,1,true,false,book);assert(editor.draft.recipe[4]==101);
    editor.down(950,730,false,input,book,write);assert(!editor.open());assert(writes==8&&store.recipes[0][0][4]==101);
    // Change bank without preserving an incompatible position schema.
    editor.choose(39,0);editor.ensure(book);editor.draft.assign(book,1,47);assert(!editor.schema(book).position.available());editor.paint(brush,input,book);
    assert(editor.affectedKeys(book).size()==2);editor.draft.copy=true;assert(editor.affectedKeys(book).empty());
    // 3D picking writes only the selected visible face, never the saved bank.
    editor.draft.assign(book,0,0);editor.sceneEdit=true;editor.guide.begin({10,10,2,2},0);editor.guide.pixels[0].p={100,90,0};editor.down(10,10,false,input,book,write);assert(editor.drag==ui::KeyEditor::surfaceDrag);assert(editor.draft.recipe[0]==100&&writes==8&&editor.audition);editor.audition=false;
    editor.guide.pixels[1].p={10,20,1};editor.move(11,10,book,write);assert(editor.draft.recipe[0]==100&&!editor.audition);
    editor.drag=-1;assert(!editor.move(11,10,book,write));assert(!editor.scroll(10,10,1,false,false,book));assert(!editor.down(10,10,false,input,book,write,true));
    editor.draft.recipe.positionEnabled=false;editor.place(book,12,13);assert(editor.draft.recipe[0]==100);editor.drag=101;editor.move(30,30,book,write);assert(editor.draft.recipe[2]==0);editor.drag=-1;
    editor.down(10,10,true,input,book,write);assert(editor.audition);editor.cancel();assert(!editor.audition&&!editor.sceneEdit);
    assert(std::abs(specs[7].clean(.36)-.4)<1e-12);assert(specs[7].clean(std::numeric_limits<double>::quiet_NaN())==.5);
    std::string text;for(int n=0;n<8;n++)execution::nameWord(text,n,n==0?0x636261:0);assert(text=="abc");assert(execution::validName(text));assert(!execution::validName(""));
    // Exercise the exact browser command path with the native draft backend.
    auto command=[&](int action,double value=0,double other=0){return ui::browser::executionAction(editor,book,action,value,other,write);};
    assert(!command(36));assert(command(20,36));assert(editor.open());
    command(24,1e100,20);command(27,1e100,100);assert(editor.draft.recipe[0]==64);
    command(24,4,50);assert(editor.draft.recipe[4]==50); // fixed was saved above
    command(24,6,0);command(24,4,50);assert(editor.draft.recipe[4]==50); // disabled edit is rejected
    command(30);assert(editor.audition&&writes==8);command(20,-1);assert(!editor.audition&&!editor.open());
    command(20,36);assert(editor.draft.recipe[4]==101);command(21,1,47);assert(editor.draft.part==1&&editor.draft.profile==47);
    command(31,1);assert(editor.sceneEdit);editor.guide.begin({10,10,2,2},1);editor.guide.pixels[0].p={30,40,0};
    auto oldRecipe=editor.draft.recipe;editor.audition=false;editor.down(11,11,false,input,book,write);assert(!editor.audition);editor.down(10,10,false,input,book,write);assert(editor.audition&&editor.draft.recipe[0]==oldRecipe[0]&&writes==8);command(31,0);
    command(24,7,.36);assert(std::abs(editor.draft.recipe[7]-.4)<1e-12);command(26,1,0);command(27,0,0x636261);for(int i=1;i<8;i++)command(27,i,0);assert(editor.draft.name=="abc");
    command(29);assert(!editor.open()&&writes==16);command(20,128);assert(!editor.open());
    execution::Schema malformed{specs,8,groups,3,{99,100}};assert(!malformed.hasPosition());
    execution::WritePlan plan;plan(4,7);assert(writes==16);plan.commit(write);assert(writes==17);
}
