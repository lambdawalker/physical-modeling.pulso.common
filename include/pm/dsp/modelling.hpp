// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace pm::model {
enum Family { legacy, bell, wood, conga, bongo, steel, grain, ridge };
enum Field {
    sources, sympathy, contact, matter, persist, damper,
    hands, alternate, human, profiles, style, leftPower, rightPower, leftSpread, rightSpread,
    leftTouch, rightTouch, mass, elasticity, diameter, angle, duration, rebound,
    humidity, temperature, wear, grainAngle, thickness, tension,
    restSlot, restX, restY, pressure,
    routing, polar, customIR, irLevel, analyzer, modes, mode, independentOut, fields,
    bands=32, peakHz=fields+bands, irReady, count
};
constexpr const char* styles[]={"Precise","Relaxed","Aggressive","Experienced","Beginner"};
constexpr const char* routes[]={"One mix","By instrument","By mic"};
constexpr const char* touches[]={"Balanced","Soft","Sharp"};
struct Spec {
    const char *label,*symbol;
    float low=0,high=1,initial=1;
    const char* unit="";
    const char* const* choices=nullptr;
};
inline constexpr Spec specs[]={
    {"Radiation","radiation"},{"Sympathetic","sympathy"},{"Contact","contact"},{"Material","material"},
    {"Persistence","persistence"},{"Damper","damper"},
    {"Two hands","hands",0,1,0},{"Alternate","alternate",0,1,0},
    {"Humanize","humanize"},{"Profiles","profiles"},{"Style","style",0,4,3,"",styles},
    {"L strength","left_power",50,130,94,"%"},{"R strength","right_power",50,130,100,"%"},
    {"L scatter","left_scatter",0,100,24,"%"},{"R scatter","right_scatter",0,100,14,"%"},
    {"L touch","left_touch",0,2,1,"",touches},{"R touch","right_touch",0,2,0,"",touches},
    {"Mass","mass",4,150,42,"g"},{"Elasticity","elastic",0,100,52,"%"},
    {"Diameter","diameter",2,50,13,"mm"},{"Angle","angle",0,80,18,"deg"},
    {"Touch time","time",.1f,8,.65f,"ms"},{"Rebound","bounce",0,100,26,"%"},
    {"Humidity","humidity",10,95,50,"%"},{"Temperature","temp",-10,45,21,"C"},
    {"Wear","wear",0,100,8,"%"},{"Grain","grain",0,90,20,"deg"},
    {"Wall","wall",50,180,100,"%"},{"Tension","tension",50,160,100,"%"},
    {"Part","rest_part",1,13,1},{"Damper X","rest_x",0,100,50,"%"},
    {"Damper Y","rest_y",0,100,50,"%"},{"Pressure","pressure",0,100,0,"%"},
    {"Routing","route",0,2,0,"",routes},{"Pickup 3D","polar",0,1,0},
    {"Custom IR","custom_ir",0,1,0},{"IR level","ir_level",0,100,22,"%"},
    {"Spectrum","analyzer"},{"Modes 3D","modes"},{"Mode","mode",1,16,1},
    {"Independent outs","independent_out"}
};
static_assert(std::size(specs)==fields);
constexpr bool toggle(unsigned f){return f<fields&&specs[f].low==0&&specs[f].high==1;}
constexpr int parts(Family f){return f==wood||f==bell?13:f==conga?7:f==bongo?3:2;}
constexpr bool applies(Family f,int i){
    const bool continuous=f==grain||f==ridge;
    if(i==sympathy||i==persist||i==damper||(i>=restSlot&&i<=pressure))return !continuous;
    if(i==grainAngle)return f==wood||f==ridge||f==grain||f==conga||f==bongo;
    if(i==tension)return f==conga||f==bongo||f==steel;
    if(i==humidity)return f!=bell&&f!=steel;
    if(i==alternate)return !continuous;
    if(i==hands||(i>=leftPower&&i<=rightTouch))return f!=ridge;
    return true;
}
struct Options {
    Family kind=legacy;
    float v[count]{};
    int base=-1;
    bool multi=false,instrumentOwned=false;
    Options(){for(int j=0;j<fields;++j)v[j]=specs[j].initial;}
    void setup(Family f,int first,bool buses=false){kind=f;base=first;multi=buses;}
    bool exposes(int i)const{
        if(instrumentOwned&&(i==contact||i==matter||i==irLevel||i==polar||(i>=mass&&i<=tension)))return false;
        return applies(kind,i);
    }
    bool enabled(int i)const{return kind!=legacy&&applies(kind,i)&&v[i]!=0;}
    bool linked()const{return kind==legacy||enabled(sympathy);}
    bool split()const{return multi&&enabled(independentOut)&&v[routing]==2;}
    bool grouped()const{return multi&&enabled(independentOut)&&v[routing]!=0;}
    void set(unsigned i,float x){
        if(i>=count||!std::isfinite(x))return;
        if(i>=fields){v[i]=x;return;}
        auto s=specs[i];
        if(!applies(kind,i))return;
        if(toggle(i)||s.choices||i==restSlot||i==mode)x=std::round(x);
        v[i]=std::clamp(x,s.low,i==restSlot?float(parts(kind)):s.high);
    }
};
struct Gesture {
    double power=1,dx=0,dy=0,tilt=0,late=0,soft=0;
    int shift(int coordinate,double delta)const{return std::clamp(int(std::round(coordinate+delta)),0,127);}
    int velocity(int v)const{return std::clamp(int(std::round(v*power)),1,127);}
};
// One pulse of motor error affects velocity, placement, attack and timing.
// Secondary contacts never advance the hand sequence. Explicit paired shakers
// keep their authored hand and a scraper follows the direction of travel.
struct Player {
    uint32_t seed=1357911;
    int last=0;
    uint64_t time=0,previous=0;
    double drift=0;
    double draw(){seed=1664525u*seed+1013904223u;return (seed>>8)/8388608.-1;}
    Gesture hit(const Options& o,unsigned slot,double rate){
        Gesture g;
        if(o.kind==legacy)return g;
        auto v=o.v;
        int h=slot&1;
        if(o.enabled(alternate)){
            h=time+1-previous<.34*rate?1-last:int(slot&1);
            // First strike and a new phrase lead with the dominant hand.
            if(!previous||time+1-previous>.65*rate)h=1;
        }
        last=h;previous=time+1;
        struct Style {double force,scatter,lag,accent;};
        constexpr Style player[]={{1,.12,.16,0},{.93,.75,2.6,-.06},{1.10,.8,.62,.12},
                                  {1,.38,.7,.02},{.94,1.9,3.8,-.02}};
        auto styleData=o.enabled(profiles)?player[int(v[style])]:Style{1,.55,1,0};
        g.power=styleData.force;g.soft=-styleData.accent;
        double scatter=0;
        if(o.enabled(hands)){
            g.power*=.01*v[leftPower+h];
            scatter=.055*v[leftSpread+h];
            g.soft+=v[leftTouch+h]==1?.23:v[leftTouch+h]==2?-.19:0;
            g.dx=h?1.4:-1.4;
        }
        if(o.enabled(alternate)){g.dx+=h?1:-1;g.tilt=h?.035:-.035;}
        if(o.enabled(human)){
            drift=.64*drift+.36*draw();
            const double feel=styleData.scatter*(.68*draw()+.7*drift);
            g.power*=1+.083*feel;
            g.dx+=3*feel;g.dy-=2*feel;
            g.tilt+=.13*feel;
            g.late=std::clamp(styleData.lag-1.55*feel,0.,7.);
        }
        if(scatter){g.dx+=scatter*draw();g.dy+=scatter*draw();}
        return g;
    }
};
// Components come from the instrument's actual contact generator and modal
// banks, before any pickup or insert processing. Summation recovers the voice.
struct Emission {
    double contact=0,body=0,shell=0,port=0;
    double sum()const{return contact+body+shell+port;}
    Emission scaled(double x)const{return {contact*x,body*x,shell*x,port*x};}
};
// Latched per stroke. Native profile tuning remains the reference. Coefficients
// describe relative excursions, not material measurements.
struct Response {
    double drive=1,soft=0,pitch=1,loss=0,contactPole=1,bounce=0,skew=0;
    int gap=0;
    bool restart=false;
    double damp[48]{};
    double weight[48]{};
    double px=-1,py=-1,load=0,lastRate=0,lastLoss=-1;
    bool active=false;
    void update(const Options& o,int slot,double sr){
        if(o.kind==legacy)return;
        active=true;
        const auto* v=o.v;
        const double x=v[restX]*.01,y=v[restY]*.01;
        const double pressureNow=o.enabled(damper)&&slot+1==int(v[restSlot])?v[pressure]*.01:0;
        if(px==x&&py==y&&load==pressureNow&&lastRate==sr&&lastLoss==loss)return;
        lastRate=sr;lastLoss=loss;
        if(px!=x||py!=y){
            px=x;py=y;
            for(int j=0;j<48;++j){
                double phi=std::cos((j%5+1)*std::numbers::pi*x)*std::cos((j/5+1)*std::numbers::pi*y);
                if(o.kind==conga||o.kind==steel||(o.kind==bongo&&slot<2)){
                    const double r=std::min(1.,std::hypot(2*x-1,2*y-1));
                    phi=std::cos(r*std::numbers::pi*(.5+j/5))*std::cos((j%5)*std::atan2(y-.5,x-.5));
                }
                weight[j]=.18+.82*phi*phi;
            }
        }
        load=pressureNow;
        for(int j=0;j<48;++j)damp[j]=std::exp(-(loss*(1+.08*j)+load*load*155*weight[j])/sr);
    }
    double keep(int j)const{return active?damp[j%48]:1.;}
    void latch(const Options& o,int slot,double sr,const Gesture& g,bool instrumentOwned=false){
        if(o.kind==legacy)return;
        auto v=o.v;
        const bool metal=o.kind==bell||o.kind==steel||(o.kind==bongo&&slot==2);
        const bool skin=o.kind==conga||o.kind==steel||(o.kind==bongo&&slot<2);
        restart=applies(o.kind,persist)&&!o.enabled(persist);
        // An instrument with a resolved physical contact owns mass, material,
        // orientation and rebounds. Keep only the explicitly separate damper.
        if(instrumentOwned){
            drive=1;soft=g.soft;pitch=1;loss=skew=bounce=0;contactPole=1;gap=0;
            update(o,slot,sr);return;
        }
        double e=v[elasticity]*.01;
        double a=std::clamp(v[angle]*.01745329252+g.tilt,-1.48,1.48);
        double radius=v[diameter]/13.,m=v[mass]/42.;
        drive=o.enabled(contact)?std::clamp(std::sqrt(m)*(1+.25*(e-.5))*(.42+.63*std::cos(a)),.32,1.65):1;
        soft=g.soft+(o.enabled(contact)?.16*std::log(radius)+.48*(.5-e)+.025*(v[duration]-.65):0);
        double ms=v[duration]*std::sqrt(m*radius/(.55+e));
        contactPole=o.enabled(contact)?1-std::exp(-13./(.001*sr*ms)):1;
        gap=std::clamp(int(.001*sr*(3+ms+7*e)),1,4095);
        bounce=o.enabled(contact)?.003*v[rebound]*e:0;
        double moist=metal?0:(v[humidity]-50)*.01,heat=v[temperature]-21;
        double grain=metal?0:std::sin(.01745329252*v[grainAngle]);
        pitch=o.enabled(matter)?std::clamp((1-.00035*heat-.047*moist+.012*grain)*
            (skin?std::sqrt(v[tension]*.01):std::pow(v[thickness]*.01,metal?.28:.13)),.68,1.36):1;
        skew=o.enabled(matter)?.028*grain+.0007*(v[thickness]-100):0;
        loss=o.enabled(matter)?std::max(0.,.2+.04*heat+2*moist+v[wear]*.067+1.2*grain):0;
        update(o,slot,sr);
    }
    // Rotate the complex mode state without adding energy.
    void rotate(double& x,double& y,int n,double radians)const{
        if(!active)return;
        double t=std::clamp(radians*(pitch-1+(n%2?skew:-skew)),-.22,.22);
        double c=1-.5*t*t,s=t*(1-t*t/6);
        double k=keep(n)*(1-t*t*t*t/24.);
        double a=x;x=(a*c+y*s)*k;y=(y*c-a*s)*k;
    }
};
} // namespace pm::model
