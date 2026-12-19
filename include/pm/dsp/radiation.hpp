// SPDX-License-Identifier: MIT
#pragma once
#include "acoustics.hpp"

namespace pm::acoustic {
// Surface coordinates stay local to each resonator. The renderer can
// orbit and spread a kit without changing any of these sound paths.
inline Scene bell(Vec half,int face,double x,double y){
    constexpr double height[]={-1,-.98,-.94,-.91,-.20,.45,.81};
    constexpr double widths[]={.85,.865,.865,.85,.675,.51,.423};
    constexpr double depths[]={.445,.456,.456,.45,.36,.28,.235};
    double h=1.81*y-1;
    int n=0;
    while(n<5&&height[n+1]<h)++n;
    double f=std::clamp((h-height[n])/(height[n+1]-height[n]),0.,1.);
    double w=std::lerp(widths[n],widths[n+1],f)*half.x/.85;
    double z=std::lerp(depths[n],depths[n+1],f)*half.z/.445;
    double rx=.23*w,rz=.43*z,py=h*half.y;
    Source contact;
    if(face==2)contact={{-w,py,(2*x-1)*(z-rz)},Vec{-1,.17,0}.unit()};
    else if(face==3){
        double a=90*x*rad,c=std::cos(a),s=std::sin(a);
        contact={{-w+rx*(1-c),py,z-rz*(1-s)},Vec{-c,.17,s}.unit()};
    }else contact={{(2*x-1)*(w-rx),py,z},Vec{0,.17,1}.unit()};
    return {half,contact,{{0,-half.y,0},{0,-1,0}},.78};
}
inline Scene drum(double r,double height,int face,double x,double y,double offset=0){
    double h=height*.5;
    Vec normal{0,1,0},position;
    if(face==2||face==3){
        double t=(x-.5)*360*rad;
        Vec outward{std::sin(t),0,std::cos(t)};
        position=outward*r+Vec{offset,face==2?h:(2*y-1)*h,0};
        normal=face==2?(normal+outward).unit():outward;
    }else{
        auto axis=[](double f){double t=f*127-64;return t/(t<0?64.:63.);};
        double u=face?axis(x):2*x-1,v=face?-axis(y):1-2*y,scale=r/std::max(1.,std::hypot(u,v));
        position={offset+scale*u,h,scale*v};
    }
    return {{r+std::abs(offset),h,r},{position,normal},{{offset,-h,0},{0,-1,0}},.56};
}
inline Scene wood(Vec half,bool shaft,double x,double y){
    double a=360*rad*(y-.5);
    Vec axis=shaft?Vec{0,std::cos(a),std::sin(a)}:Vec{0,1,0};
    Vec contact{(2*x-1)*half.x*.968,half.y*axis.y,half.z*(shaft?axis.z:1-2*y)};
    return {half,{contact,axis},{{0,0,half.z},{0,0,1}},.57};
}
inline Scene shaker(int d,bool pull,double travel){
    double x=d?10:-10,z=(pull?-1:1)*travel;
    return {{16,8,6},{{x,0,5*z},Vec{0,.4,z}.unit()},{{x,0,0},{0,1,0}},.47};
}
inline Scene scraper(double along,double lateral,bool body){
    return {{18,6,6},{{36*along-18,6,12*lateral-6},{0,1,0}},
            {{0,0,6},{0,0,1}},body?.85:.24};
}
} // namespace pm::acoustic
