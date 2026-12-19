// SPDX-License-Identifier: MIT
// Included after Studio.hpp by the two struck-object racks. Preserve the
// released parameter IDs, including the contact meters after the kit data.
enum SurfaceField { TargetX=3000, TargetY, Velocity };
using Depths=pm::dsp::DepthBank<total+maxSlots,maxSlots,
    TargetX,TargetY,Velocity,21,30,100+openingDelay,100+endGrip,
    100+handArea,100+edgeDepth,100+slideSpeed,100+pairSensitivity,
    200+frictionId,200+flexId,200+glanceId,200+releaseId,200+doubleId>;
constexpr int shapeId(int part){return Depths::end+part;}
constexpr int parameterCount=Depths::end+maxSlots;

constexpr int rackSource(int b,int field){
    if(field>=TargetX)return -1;
    if(field>=200)return part(b,field-200);
    if(field>=100)return gestureId(b,field-100);
    return baseFor(b)+field;
}
constexpr int variationFor(int b,int i){
    for(int j=0;j<7;++j)if(i==baseFor(b)+rows[j])return baseFor(b)+variations[j];
    if(i==gestureId(b,openingMs))return gestureId(b,openingVar);
    for(int f:Depths::fields)if(i>=0&&rackSource(b,f)==i)return Depths::id(f,b);
    return -1;
}
constexpr const char* depthName(int f){
    if(f>=TargetX)return f==TargetX?"X":f==TargetY?"Y":"Velocity";
    if(f>=200)return parts[f-200].name;
    if(f>=100)return gestureControls[f-100].name;
    return controls[f].name;
}

// Keep the randomized contact local to this excitation. The voice continues
// to see the live patch for subsequent damping, pedal and CC changes.
template<class VoiceType,class Point,class Hit>
void varyContact(VoiceType& voice,const float* a,int b,int art,Point& point,double& velocity,
                 pm::dsp::Performance& random,Hit strike){
    if(art==4){strike();return;}
    float control[stride],motion[gestureFields],extraPart[perBell];
    auto p=voice.p,g=voice.gesture,e=voice.ext;
    std::copy_n(p,stride,control);
    std::copy_n(g,gestureFields,motion);
    std::copy_n(e,perBell,extraPart);
    for(int f:Depths::fields){
        double depth=a[Depths::id(f,b)];
        if(f==Velocity)velocity=random.apply(velocity,1./127.,1.,depth);
        else if(f==TargetX){
            if(point.face)random.point(point.x,point.y,depth,a[Depths::id(TargetY,b)],int(a[shapeId(b)]));
        }else if(f!=TargetY){
            auto& v=f>=200?extraPart[f-200]:f>=100?motion[f-100]:control[f];
            const auto& k=f>=200?parts[f-200]:f>=100?gestureControls[f-100]:controls[f];
            v=float(random.apply(v,k.low,k.high,depth));
        }
    }
    voice.p=control;voice.gesture=motion;voice.ext=extraPart;
    strike();
    voice.p=p;voice.gesture=g;voice.ext=e;
}
