// SPDX-License-Identifier: MIT
#pragma once
#include "../play/execution_model.hpp"

namespace pm::ui {
struct SurfaceMap {
    execution::Surface surface;
    bool physical=true;
    using Point=execution::Point;
    static constexpr double tau=6.283185307179586;
    static double width(double v){return std::isfinite(v)?std::clamp(v,.001,1.):1;}
    double span(double y)const {
        for(std::size_t i=1;i<surface.rows.size();i++){auto a=surface.rows[i-1],b=surface.rows[i];if(y>=std::min(a.y,b.y)&&y<=std::max(a.y,b.y)&&a.y!=b.y)return width(a.width+(b.width-a.width)*(y-a.y)/(b.y-a.y));}
        return width(surface.bottomWidth)+(width(surface.topWidth)-width(surface.bottomWidth))*y;
    }
    double exponent()const{return std::isfinite(surface.exponent)?std::clamp(surface.exponent,1.,32.):2;}
    double inner()const{return std::isfinite(surface.innerRadius)?std::clamp(surface.innerRadius,0.,.999):.8;}
    double direction()const{return surface.angleDirection<0?-1:1;}
    double offset()const{return std::isfinite(surface.angleOffset)?surface.angleOffset:0;}
    static double bipolar(double v){return (v*127-64)/(v*127<64?64:63);}
    static double unipolar(double v){return (64+v*(v<0?64:63))/127;}
    Point forward(double x,double y)const {
        using enum execution::SurfaceShape;
        if(!physical)return {x,y};
        if(surface.shape==disk)return {.5+.5*bipolar(x),.5+.5*bipolar(y)};
        if(surface.shape==annulus){double r=.5*(inner()+(1-inner())*(surface.radialDirection<0?1-y:y)),a=offset()+direction()*tau*x;return {.5+r*std::cos(a),.5+r*std::sin(a)};}
        if(surface.shape==trapezoid)return {.5+(x-.5)*span(y),y};
        return {x,y};
    }
    Point inverse(double x,double y)const {
        using enum execution::SurfaceShape;
        if(!physical)return {std::clamp(x,0.,1.),std::clamp(y,0.,1.)};
        if(surface.shape==disk){double u=2*x-1,v=2*y-1,r=std::hypot(u,v);if(r>1){u/=r;v/=r;}return {unipolar(u),unipolar(v)};}
        if(surface.shape==annulus){double a=(std::atan2(y-.5,x-.5)-offset())/direction()/tau;a-=std::floor(a);double v=std::clamp((2*std::hypot(x-.5,y-.5)-inner())/(1-inner()),0.,1.);return {a,surface.radialDirection<0?1-v:v};}
        if(surface.shape==superellipse){double u=2*x-1,v=2*y-1,r=std::pow(std::pow(std::abs(u),exponent())+std::pow(std::abs(v),exponent()),1/exponent());if(r>1){u/=r;v/=r;}return {.5+.5*u,.5+.5*v};}
        y=std::clamp(y,0.,1.);
        if(surface.shape==trapezoid)x=.5+(x-.5)/span(y);
        return {std::clamp(x,0.,1.),y};
    }
    bool contains(double x,double y)const {
        using enum execution::SurfaceShape;
        if(x<0||x>1||y<0||y>1)return false;
        if(!physical)return true;
        double r=2*std::hypot(x-.5,y-.5);
        if(surface.shape==superellipse)return std::pow(std::abs(2*x-1),exponent())+std::pow(std::abs(2*y-1),exponent())<=1;
        if(surface.shape==disk)return r<=1;
        if(surface.shape==annulus)return r<=1&&r>=inner();
        if(surface.shape==trapezoid)return std::abs(2*x-1)<=span(y);
        return true;
    }
};
}
