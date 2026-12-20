// SPDX-License-Identifier: MIT
#pragma once
// Browser adapter for the native plug-in UI. No sound engine or audio device
// is linked here; callbacks cross to the existing WAM AudioWorklet.
#include "DistrhoPluginInfo.h"
#include "DPF/dgl/Base.hpp"
#include <emscripten.h>
#include <pm/ui/web_scene.hpp>
#include <cstdint>
#include <vector>

namespace pulso_ui {
inline int width=1120,height=800,pixelWidth=0,pixelHeight=0;
inline double rate=48000;
inline bool dirty=true;
inline unsigned revision=0;
inline std::vector<uint32_t> pixels;
}
constexpr int GL_COLOR_BUFFER_BIT=1,GL_BLEND=2,GL_PROJECTION=3,GL_MODELVIEW=4,GL_UNSIGNED_BYTE=5;
inline void glClearColor(float,float,float,float){}
inline void glClear(int){}
inline void glDisable(int){}
inline void glMatrixMode(int){}
inline void glLoadIdentity(){}
inline void glRasterPos2f(float,float){}
inline void glPixelZoom(float,float){}
inline void glDrawPixels(int w,int h,int,int,const void* data){
    if(pm::ui::browser::sceneOnly)return;
    const auto* source=static_cast<const uint32_t*>(data);
    pulso_ui::pixels.resize(size_t(w)*h);
    for(size_t i=0;i<pulso_ui::pixels.size();++i){
        const uint32_t c=source[i];
        pulso_ui::pixels[i]=0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255);
    }
    pulso_ui::pixelWidth=w;pulso_ui::pixelHeight=h;++pulso_ui::revision;
}
START_NAMESPACE_DISTRHO
using namespace DGL;
struct BrowserPoint { double x=0,y=0;double getX()const{return x;}double getY()const{return y;} };
class UI {
public:
    struct KeyboardEvent { uint32_t key=0,mod=0;bool press=false; };
    struct MouseEvent { BrowserPoint pos;uint32_t button=1,mod=0;bool press=false; };
    struct MotionEvent { BrowserPoint pos;uint32_t mod=0; };
    struct ScrollEvent { BrowserPoint pos,delta;uint32_t mod=0; };
    UI(unsigned,unsigned){}
    virtual ~UI()=default;
    virtual void parameterChanged(uint32_t,float){}
    virtual void stateChanged(const char*,const char*){}
    virtual void uiIdle(){}
    virtual void uiFocus(bool,CrossingMode){}
    virtual bool onKeyboard(const KeyboardEvent&){return false;}
    virtual bool onMouse(const MouseEvent&){return false;}
    virtual bool onMotion(const MotionEvent&){return false;}
    virtual bool onScroll(const ScrollEvent&){return false;}
    virtual void onDisplay(){}
    // -2 means this native parameter has no assignable controller.
    virtual int browserCC(unsigned){return -2;}
    virtual void browserAssignCC(unsigned,int){}
    virtual void browserPiano(){}
    virtual bool browserPianoSelect(unsigned){return false;}
    virtual void browserLayout(bool){}
    virtual void browserAction(int,float,float){}
    unsigned getWidth()const{return pulso_ui::width;}
    unsigned getHeight()const{return pulso_ui::height;}
    double getSampleRate()const{return pulso_ui::rate;}
    void setGeometryConstraints(unsigned,unsigned,bool,bool,bool){}
    void repaint(){pulso_ui::dirty=true;}
    void editParameter(uint32_t,bool){}
    void setParameterValue(uint32_t index,float value){EM_ASM({Module.onParameter($0,$1);},index,value);}
    void sendNote(uint8_t channel,uint8_t note,uint8_t velocity){EM_ASM({Module.onMidi($0,$1,$2);},(velocity?0x90:0x80)|channel,note,velocity);}
    void setState(const char* key,const char* value){EM_ASM({Module.onState(UTF8ToString($0),UTF8ToString($1));},key,value);}
    void requestStateFile(const char*){EM_ASM({Module.onFileRequest();});}
};
UI* createUI();
END_NAMESPACE_DISTRHO
