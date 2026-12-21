// SPDX-License-Identifier: MIT
// One module instance per AudioWorklet processor. The native DPF adapter owns
// parameter definitions and DSP; no editor or platform audio backend is linked.
#include "DistrhoPluginMain.cpp"
#include <algorithm>
#include <cmath>
#include <memory>
#include <cstring>
#include <vector>
using namespace DISTRHO;
namespace {
constexpr unsigned capacity=512;
std::unique_ptr<PluginExporter> plugin;
float samples[2][capacity]{};
float* outputs[]={samples[0],samples[1]};
MidiEvent events[capacity]{};
unsigned queued=0;
TimePosition position;
std::vector<float> snapshot;
bool changed(void*,uint32_t,float){return true;}
bool valid(unsigned i){return plugin&&i<plugin->getParameterCount();}
}
extern "C" {
int pulso_init(double rate){
    if(!std::isfinite(rate)||rate<8000||rate>192000)return 0;
    if(plugin)plugin->deactivateIfNeeded();
    plugin.reset();queued=0;
    d_nextBufferSize=capacity;d_nextSampleRate=rate;
    d_nextCanRequestParameterValueChanges=true;
    plugin=std::make_unique<PluginExporter>(nullptr,nullptr,changed,nullptr);
    plugin->activate();snapshot.resize(plugin->getParameterCount());position={};return 1;
}
void pulso_destroy(){if(plugin)plugin->deactivateIfNeeded();plugin.reset();queued=0;}
unsigned pulso_count(){return plugin?plugin->getParameterCount():0;}
const float* pulso_snapshot(){
    for(unsigned i=0;i<snapshot.size();++i)snapshot[i]=plugin->getParameterValue(i);
    return snapshot.data();
}
const char* pulso_name(unsigned i){return valid(i)?plugin->getParameterName(i).buffer():"";}
const char* pulso_symbol(unsigned i){return valid(i)?plugin->getParameterSymbol(i).buffer():"";}
const char* pulso_unit(unsigned i){return valid(i)?plugin->getParameterUnit(i).buffer():"";}
unsigned pulso_flags(unsigned i){return valid(i)?plugin->getParameterHints(i):0;}
float pulso_min(unsigned i){return valid(i)?plugin->getParameterRanges(i).min:0;}
float pulso_max(unsigned i){return valid(i)?plugin->getParameterRanges(i).max:0;}
float pulso_get(unsigned i){return valid(i)?plugin->getParameterValue(i):0;}
int pulso_set(unsigned i,float value){
    if(!valid(i)||plugin->isParameterOutput(i)||!std::isfinite(value))return 0;
    const auto& r=plugin->getParameterRanges(i);
    value=std::clamp(value,r.min,r.max);
    if(plugin->isParameterInteger(i))value=std::round(value);
    plugin->setParameterValue(i,value);return 1;
}
int pulso_midi(unsigned status,unsigned a,unsigned b){
    if(!plugin||status<0x80||status>0xef||a>127||b>127)return 0;
    if(queued==capacity){ // Panic rather than strand a note after overflow.
        queued=0;for(unsigned ch=0;ch<16;++ch)pulso_midi(0xb0|ch,120,0);return 0;
    }
    auto& e=events[queued++];e={};e.frame=0;
    e.size=((status&0xf0)==0xc0||(status&0xf0)==0xd0)?2:3;
    e.data[0]=status;e.data[1]=a;e.data[2]=b;return 1;
}
int pulso_state(const char* key,const char* value){
    if(!plugin||!key||!value||std::strlen(value)>4096)return 0;
    if(std::strcmp(key,"surfaceStrike")&&std::strcmp(key,"handContact")&&
       std::strcmp(key,"executionPreview")&&std::strcmp(key,"touchSurface")&&std::strcmp(key,"stopPlayback")&&std::strcmp(key,"pulsoIR"))return 0;
    plugin->setState(key,value);return 1;
}
void pulso_transport(double bpm,double beat,int playing){
    if(!plugin||!std::isfinite(bpm)||bpm<=0||!std::isfinite(beat)||beat<0)return;
    position.playing=playing!=0;position.bbt.valid=true;
    position.bbt.beatsPerMinute=bpm;position.bbt.beatsPerBar=4;
    position.bbt.beatType=4;position.bbt.ticksPerBeat=960;
    position.bbt.bar=1+int(beat/4);position.bbt.beat=1+int(beat)%4;
    position.bbt.tick=(beat-std::floor(beat))*960;
}
float* pulso_output(unsigned channel){return channel<2?samples[channel]:nullptr;}
int pulso_render(unsigned frames){
    if(!plugin||frames>capacity)return 0;
    plugin->setTimePosition(position);
    plugin->run(nullptr,outputs,frames,events,queued);queued=0;
    position.frame+=frames;
    if(position.playing&&position.bbt.valid){
        double beat=(position.bbt.bar-1)*4+position.bbt.beat-1+position.bbt.tick/960;
        pulso_transport(position.bbt.beatsPerMinute,beat+frames/d_nextSampleRate*position.bbt.beatsPerMinute/60,1);
    }
    return 1;
}
}
