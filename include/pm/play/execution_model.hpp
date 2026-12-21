// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace pm::execution {
enum class SurfaceShape {rectangle,disk,annulus,trapezoid,superellipse};
// Physical display geometry, independent of the recipe's scatter Shape.
// Coordinates remain the product's normalized chart. Annulus x is angle and
// y is radial travel; trapezoid widths are relative to the enclosing square.
struct SurfaceRow {double y=0,width=1;};
struct Surface {
    SurfaceShape shape=SurfaceShape::rectangle;
    double topWidth=1,bottomWidth=1,innerRadius=.8,angleOffset=0,angleDirection=1,radialDirection=1;
    std::vector<SurfaceRow> rows{};
    double exponent=2;
};
// Describes recipe fields, not host parameter IDs. Product Books own storage,
// migration, physical recipes and all draft commit decisions.
struct Spec {
    const char* name;
    const char* unit;
    double lo,hi,initial;
    int group;
    const char* symbol="";
    double step=1;
    int variation=-1;
    const char* const* choices=nullptr;
    int choiceCount=0;
    bool toggle=false;
    int selector=-1;
    const char* hint="";
    double clean(double value)const {
        if(!std::isfinite(value))return initial;
        value=std::clamp(value,lo,hi);
        return step>0?std::clamp(lo+std::round((value-lo)/step)*step,lo,hi):value;
    }
    const char* choice(double value)const {
        int i=int(std::round((value-lo)/(step>0?step:1)));
        return choices&&i>=0&&i<choiceCount?choices[i]:nullptr;
    }
};
struct Position {
    int x=-1,y=-1,xVariation=-1,yVariation=-1,rotation=-1,shape=-1,face=-1;
    bool available()const{return x>=0&&y>=0;}
};
struct Schema {
    const Spec* fields=nullptr;
    int count=0;
    const char* const* groups=nullptr;
    int groupCount=0;
    Position position{};
    int action=-1;
    const char* description="Edit the physical execution assigned to this key.";
    bool sceneAudition=false;
    bool valid(int field)const{return field>=0&&field<count;}
    bool hasPosition()const{return valid(position.x)&&valid(position.y);}
    bool child(int field)const {
        for(int i=0;i<count;i++)if(fields[i].variation==field||fields[i].selector==field)return true;
        return false;
    }
};
struct Point {double x=0,y=0;};
// Points are supplied by the product's actual pressure/motion function, in the
// physical units named on each axis. Signed travel can use a negative yMin.
struct Preview {
    const char* title="";
    const char* xLabel="";
    const char* yLabel="";
    double xMax=1,yMax=1;
    std::vector<Point> points{};
    double yMin=0;
};
inline constexpr int nameWords=8,nameLength=24;
inline bool validName(const std::string& text) {
    return !text.empty()&&text.size()<=nameLength&&std::all_of(text.begin(),text.end(),[](unsigned char c){return c>=32&&c<127;});
}
inline void nameWord(std::string& text,int index,double value) {
    if(index<0||index>=nameWords||!std::isfinite(value)||value<0||value>16777215)return;
    text.resize(nameLength,'\0');
    unsigned word=unsigned(value);
    for(int n=0;n<3;n++,word>>=8){unsigned ch=word&255;text[index*3+n]=ch>=32&&ch<127?char(ch):'\0';}
    if(index==nameWords-1)text.resize(text.find('\0')==std::string::npos?nameLength:text.find('\0'));
}
// Collect a complete, validated save before touching host parameters. Products
// may use this to ensure capacity/name failures cannot partially write a bank.
struct WritePlan {
    struct Change {int id;float value;};
    std::vector<Change> changes;
    void operator()(int id,double value){changes.push_back({id,float(value)});}
    template<class Write>void commit(Write write)const{for(auto c:changes)write(c.id,c.value);}
};
} // namespace pm::execution
