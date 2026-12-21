// SPDX-License-Identifier: MIT
#pragma once
#include <emscripten.h>
#include "pm/ui/studio.hpp"
namespace pm::ui::browser {
inline void recording(StudioPanel& p,MicStrip m,bool catalog,bool visible,int polarity=-1,int delay=-1){
 namespace fx=pm::dsp::studio;
 if(catalog){
  EM_ASM({Module.pulsoRecording=({pages:{},fields:{}});});
  auto field=[&](const char* key,int id,const char* label,const char* const* choices=nullptr,int count=0){
   if(id<0)return;
   EM_ASM({Module.pulsoRecording.fields[UTF8ToString($0)]=({id:String($1),label:UTF8ToString($2),choices:[]});},key,id,label);
   for(int n=0;n<count;n++)EM_ASM({Module.pulsoRecording.fields[UTF8ToString($0)].choices.push(UTF8ToString($1));},key,choices[n]);
  };
  for(int i=0;i<fx::globalCount;i++){auto& f=fx::extra[i];field(f.symbol,p.global(i),i==fx::impulse?"Room level":f.name,f.choices,f.choices?int(f.hi)+1:0);}
  for(int i=0;i<fx::localCount;i++){auto& f=fx::strip[i];field(f.symbol,p.local(m,i),f.name,f.choices,f.choices?int(f.hi)+1:0);}
  field("model_a",m.model,"Mic A model",fx::models+m.first,4-m.first);field("distance_a",m.cm,"Distance A");field("angle_a",m.axis,"Angle A");
  field("polarity_a",polarity,"Invert A");field("delay_a",delay,"Phase delay A");
  field("bypass",p.base+fx::bypass,"Bypass FX");field("custom_ir",p.options.base+pm::model::customIR,"Imported room");
  auto old=p.page;bool secondary=p.secondary;
  for(int page=0;page<4;page++)for(int b=0;b<(page==1?2:1);b++){
   p.page=StudioPanel::Page(page);p.secondary=b;EM_ASM({Module.pulsoRecording.pages[$0+'-'+$1]=[];},page,b);
   for(int j=0;j<p.knobs();j++){auto k=p.knob(j,m);EM_ASM({Module.pulsoRecording.pages[$0+'-'+$1].push({id:String($2),label:UTF8ToString($3)});},page,b,k.id,k.label);}
  }p.page=old;p.secondary=secondary;
 }
 EM_ASM({Object.assign(Module.pulsoRecording,{secondary:!!$0,bank:$1,section:$2,recall:$3,message:UTF8ToString($4)});},p.secondary,p.bank,p.section,p.recall,p.message);
 if(!visible)return;
 auto placement=p.values.place(std::max(0,m.slot),p.secondary);double angle=(p.secondary?p.read(p.local(m,fx::angleB)):m.angle)*acoustic::rad;
 if(placement.v[acoustic::reverse])angle+=3.14159265358979;double az=placement.v[acoustic::azimuth]*acoustic::rad;
 EM_ASM({Module.pulsoRecording.polar=({enabled:!!$0,pattern:$0,points:[],capsule:[$1,$2]});},placement.type(),std::cos(placement.v[acoustic::elevation]*acoustic::rad)*std::sin(az),-std::cos(placement.v[acoustic::elevation]*acoustic::rad)*std::cos(az));
 for(int i=0;i<=96;i++){double t=i*6.28318530718/96,gain=acoustic::polar(placement.type(),std::cos(t-angle));EM_ASM({Module.pulsoRecording.polar.points.push([$0,$1,$2]);},std::abs(gain)*std::sin(t+az),-std::abs(gain)*std::cos(t+az),gain);}
}
template<class Write>bool recordingAction(StudioPanel& p,MicStrip m,int action,float value,Write write){
 switch(action){
 case 36:p.recordingPreset(m,int(value),write);break;
 case 40:{int next=std::clamp(int(value),0,1);auto& bank=p.memory[std::max(0,m.slot)];if(next!=p.bank){bank[p.bank]=p.capture(m);if(bank[next].valid)p.apply(m,bank[next],RecordingPreset::all,write);p.bank=next;}break;}
 case 41:p.memory[std::max(0,m.slot)][1-p.bank]=p.capture(m);p.message="Copied current sound";break;
 case 42:p.section=std::clamp(int(value),0,3);break;
 case 43:p.recall=std::clamp(int(value),0,2);break;
 case 44:p.message=p.capture(m).file(p.section,p.recall,true)?"Preset saved":"Unable to save preset";break;
 case 45:{RecordingPreset preset;if(preset.file(p.section,p.recall,false)){p.apply(m,preset,p.section,write);p.message="Preset loaded";}else p.message="Empty or unreadable preset";break;}
 case 46:p.secondary=value!=0;break;
 default:return false;
 }return true;
}
inline void studio(StudioPanel& panel,bool catalog){
    namespace md=pm::model;namespace fx=pm::dsp::studio;
    int base=panel.options.base;
    if(catalog){
        EM_ASM({Module.pulsoStudio=({fields:{},meters:{bands:[]}});});
        for(int f=0;f<md::fields;f++){
            if(!panel.options.exposes(f))continue;
            if(!panel.options.multi&&(f==md::routing||f==md::independentOut))continue;
            auto& s=md::specs[f];
            const char* label=f==md::damper?"Auxiliary pad":f==md::pressure?"Pad pressure":s.label;
            EM_ASM({Module.pulsoStudio.fields[UTF8ToString($0)]=({id:String($1),label:UTF8ToString($2),toggle:!!$3,choices:[]});},s.symbol,base+f,label,md::toggle(f));
            if(s.choices)for(int n=0;n<=s.high;n++)EM_ASM({Module.pulsoStudio.fields[UTF8ToString($0)].choices.push(UTF8ToString($1));},s.symbol,s.choices[n]);
        }
        EM_ASM({Object.assign(Module.pulsoStudio,{match:String($0),bypass:String($1),roomLevel:String($2),modelStart:$3,modelEnd:$4,multi:!!$5});Module.pulsoStudio.meters.peak=$6;Module.pulsoStudio.meters.irReady=$7;},panel.global(fx::match),panel.base+fx::bypass,panel.global(fx::impulse),base,base+md::count,panel.options.multi,base+md::peakHz,base+md::irReady);
        for(int n=0;n<md::bands;n++)EM_ASM({Module.pulsoStudio.meters.bands.push($0);},base+md::fields+n);
    }
    if(!EM_ASM_INT({return !!Module.pulsoStudio;}))return;
    int signature=int(panel.options.v[md::mode])+32*int(panel.membraneMode());
    if(EM_ASM_INT({return Module.pulsoStudio.modeMesh?.signature!==$0;},signature)){
        EM_ASM({Module.pulsoStudio.modeMesh=({signature:$0,label:$1?'Membrane · approximate mode':'Body · approximate mode',rows:[]});},signature,panel.membraneMode());
        for(int row=0;row<=18;row++){
            EM_ASM({Module.pulsoStudio.modeMesh.rows.push([]);});
            for(int col=0;col<=64;col++){
                auto point=panel.modePoint(row/18.,col/64.);
                EM_ASM({Module.pulsoStudio.modeMesh.rows[$0].push([$1,$2,$3]);},row,point[0],point[1],point[2]);
            }
        }
    }
}

}
