// SPDX-License-Identifier: MIT
#pragma once
#include "surface.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <charconv>
#include <cstring>

namespace pm::engines::strike::hand {
// Three local charts. The instrument supplies their names and acoustic response.
enum Area { classic, head, rim, shell };
using Location = Point<Area,3>;
inline constexpr double tau = 6.283185307179586;
inline std::uint8_t byte(double value) {
    return static_cast<std::uint8_t>(std::clamp(std::lround(value),0L,127L));
}
struct Aim {
    Location point{};
    int turn=64, spread=48;
    void position(int axis,int v) {
        if(!point.face)point.face=head;
        if(axis==0)point.x=byte(v);
        if(axis==1)point.y=byte(v);
        if(axis==2)point.face=v<43?head:v<85?rim:shell;
    }
    double rotation()const{return (turn-64)*tau/128.;}
};
// 64 is the exact center. Map the enclosing square to the disk by
// projecting outside corners to the circumference. Positive y points away.
struct Disk {
    double x,y;
    Disk(double a,double b):x(a),y(b){
        double scale=std::max(1.,std::hypot(a,b));
        x/=scale;y/=scale;
    }
    static double axis(int v){return (v-64)/(v<64?64.:63.);}
    explicit Disk(Location p):Disk(axis(p.x),axis(p.y)){}
    double radius()const{return std::hypot(x,y);}
    double angle()const{return std::atan2(x,-y);}
};

// Integrate a row of finger pads. Evaluate the signed displacement at
// each pad before summing so a footprint spanning a node can cancel.
struct Fingers {
    struct Site {double r,phi;};
    std::array<Site,4> sites{};
    Fingers(const Aim& aim,double area){
        Disk center(aim.point);
        const double spacing=(.015+.16*aim.spread/127.)*std::sqrt(std::max(0.,area));
        double dx=spacing*std::cos(aim.rotation()),dy=spacing*std::sin(aim.rotation());
        int i=0;
        for(auto& site:sites){
            const double u=i++-1.5;
            Disk pad(center.x+dx*u,center.y+dy*u);
            site={.987*pad.radius(),pad.angle()};
        }
    }
    template<class Mode> double project(Mode shape)const{
        double total=0;
        for(auto site:sites)total+=shape(site.r,site.phi);
        return total*.25;
    }
};
inline double damping(Location point,int j,int order,double radial) {
    double phi=Disk(point).angle();
    double angular=j==2?std::sin(phi):std::cos(order*(phi+.15));
    return radial*radial*(.12+.88*angular*angular);
}
// The shell wraps at the back. Y follows the height of the stave or hoop.
inline double wallMode(Location p,int mode){
    const double azimuth=tau*(p.x/127.-.5),height=p.y/127.;
    return (.78+.22*std::cos((mode+2)*azimuth+.47*mode))*
           (.72+.28*std::cos((mode+1)*tau*.5*(1-height)));
}

// Single bounded editor message. A zero velocity moves the resting hand
// without exciting the body. A classic location removes that placement.
struct Touch {
    Aim aim{};
    int part=0,art=0,velocity=0;
    void encode(char (&s)[64])const{
        std::snprintf(s,sizeof s,"%u,%d,%d,%d,%d,%d",aim.point.pack(),
                      aim.turn,aim.spread,part,art,velocity);
    }
    bool decode(const char* s,int parts,int strokes){
        if(!s)return false;
        const char* end=s+std::strlen(s);
        int values[6]{};
        for(int i=0;i<6;i++){
            auto [next,error]=std::from_chars(s,end,values[i]);
            if(error!=std::errc{}||values[i]<0||values[i]>(i?127:int(Location::maxCode)))return false;
            if(i<5){if(next==end||*next!=',')return false;s=next+1;}
            else if(next!=end)return false;
        }
        aim={Location::unpack(values[0]),values[1],values[2]};
        part=values[3];art=values[4];velocity=values[5];
        return part<parts&&art<strokes&&(velocity?aim.point.face!=classic:aim.point.face<=head);
    }
};
} // namespace pm::engines::strike::hand
