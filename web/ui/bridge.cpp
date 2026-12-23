// SPDX-License-Identifier: MIT
#include "DistrhoUI.hpp"
#include <memory>
static std::unique_ptr<DISTRHO::UI> editor;
extern "C" {
EMSCRIPTEN_KEEPALIVE void pulso_ui_layout(int catalog){if(editor)editor->browserLayout(catalog);}
EMSCRIPTEN_KEEPALIVE void pulso_ui_action(int action,float value,float other){if(editor)editor->browserAction(action,value,other);}
EMSCRIPTEN_KEEPALIVE void pulso_ui_idle(){if(editor)editor->uiIdle();}
EMSCRIPTEN_KEEPALIVE void pulso_ui_piano(){if(editor)editor->browserPiano();}
EMSCRIPTEN_KEEPALIVE int pulso_ui_piano_select(unsigned note){return editor&&editor->browserPianoSelect(note);}
EMSCRIPTEN_KEEPALIVE int pulso_ui_cc(unsigned id){return editor?editor->browserCC(id):-2;}
EMSCRIPTEN_KEEPALIVE void pulso_ui_assign_cc(unsigned id,int cc){if(editor&&cc>=-1&&cc<120)editor->browserAssignCC(id,cc);}
EMSCRIPTEN_KEEPALIVE void pulso_ui_scene_mode(int mode){pm::ui::browser::sceneOnly=mode;pulso_ui::dirty=true;}
EMSCRIPTEN_KEEPALIVE const pm::ui::browser::Vertex* pulso_ui_scene_vertices(){return pm::ui::browser::vertices.data();}
EMSCRIPTEN_KEEPALIVE unsigned pulso_ui_scene_count(){return pm::ui::browser::vertices.size();}
EMSCRIPTEN_KEEPALIVE float pulso_ui_scene_x(){return pm::ui::browser::x;}
EMSCRIPTEN_KEEPALIVE float pulso_ui_scene_y(){return pm::ui::browser::y;}
EMSCRIPTEN_KEEPALIVE float pulso_ui_scene_width(){return pm::ui::browser::width;}
EMSCRIPTEN_KEEPALIVE float pulso_ui_scene_height(){return pm::ui::browser::height;}
EMSCRIPTEN_KEEPALIVE unsigned pulso_ui_scene_revision(){return pm::ui::browser::revision;}

EMSCRIPTEN_KEEPALIVE void pulso_ui_init(int width,int height,double rate){
    pulso_ui::width=width;pulso_ui::height=height;pulso_ui::rate=rate;
    editor.reset(DISTRHO::createUI());pulso_ui::dirty=true;
}
EMSCRIPTEN_KEEPALIVE void pulso_ui_resize(int w,int h){
    if(!editor||pm::ui::browser::sceneOnly||w<560||h<520||w>1920||h>1920)return;
    pulso_ui::width=w;pulso_ui::height=h;pulso_ui::dirty=true;
}
EMSCRIPTEN_KEEPALIVE void pulso_ui_destroy(){editor.reset();}
EMSCRIPTEN_KEEPALIVE void pulso_ui_parameter(unsigned index,float value){if(editor)editor->parameterChanged(index,value);}
EMSCRIPTEN_KEEPALIVE unsigned pulso_ui_frame(){
    if(editor){editor->uiIdle();if(pulso_ui::dirty){pulso_ui::dirty=false;editor->onDisplay();}}
    return pulso_ui::revision;
}
EMSCRIPTEN_KEEPALIVE const uint32_t* pulso_ui_pixels(){return pulso_ui::pixels.data();}
EMSCRIPTEN_KEEPALIVE int pulso_ui_width(){return pulso_ui::pixelWidth;}
EMSCRIPTEN_KEEPALIVE int pulso_ui_height(){return pulso_ui::pixelHeight;}
EMSCRIPTEN_KEEPALIVE void pulso_ui_key(unsigned key,int press,unsigned mod){if(editor)editor->onKeyboard({key,mod,bool(press)});}
EMSCRIPTEN_KEEPALIVE void pulso_ui_mouse(double x,double y,int button,int press,unsigned mod){if(editor)editor->onMouse({{x,y},unsigned(button),mod,bool(press)});}
EMSCRIPTEN_KEEPALIVE void pulso_ui_motion(double x,double y,unsigned mod){if(editor)editor->onMotion({{x,y},mod});}
EMSCRIPTEN_KEEPALIVE void pulso_ui_scroll(double x,double y,double dx,double dy,unsigned mod){if(editor)editor->onScroll({{x,y},{dx,dy},mod});}
EMSCRIPTEN_KEEPALIVE void pulso_ui_focus(int focus){if(editor)editor->uiFocus(focus,DGL::kCrossingNormal);}
}
