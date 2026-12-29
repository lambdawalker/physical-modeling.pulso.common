// SPDX-License-Identifier: MIT
#pragma once
#include <SDL.h>
#include "native_workspace.hpp"

namespace pm::ui {
// SDL reports window coordinates even when the backing surface is HiDPI.
// Route in surface pixels, then forward only unhandled events in panel space.
struct SdlWorkspace {
    NativeWorkspace native;
    int wheelX=0,wheelY=0;
    explicit SdlWorkspace(NativeWorkspace workspace):native(std::move(workspace)){}

    template<class Panel,class Configure,class Write,class Randomize,class Select>
    bool route(SDL_Window* window,SDL_Event& e,Panel& panel,Configure configure,
               Write write,Randomize randomize,Select select,bool& dirty){
        if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_LEAVE){
            if(native.focusedPointer(-1,-1))dirty=true;
        }
        if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){
            native.blur();dirty=true;
        }
        if(e.type!=SDL_MOUSEBUTTONDOWN&&e.type!=SDL_MOUSEBUTTONUP&&e.type!=SDL_MOUSEMOTION&&
           e.type!=SDL_MOUSEWHEEL&&e.type!=SDL_KEYDOWN&&e.type!=SDL_KEYUP)return false;
        auto* surface=SDL_GetWindowSurface(window);
        if(!surface)return false;
        configure(native,panel,Canvas<>{surface->w,surface->h});
        if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){
            const auto key=e.key.keysym.sym;
            const auto mods=e.key.keysym.mod;
            const bool find=(mods&(KMOD_CTRL|KMOD_GUI))&&key==SDLK_f;
            if(!native.routeKey(key,e.type==SDL_KEYDOWN,mods&(KMOD_CTRL|KMOD_ALT|KMOD_GUI),find,panel.input))return false;
            dirty=true;return true;
        }
        int w,h,x,y;
        SDL_GetWindowSize(window,&w,&h);
        if(e.type==SDL_MOUSEWHEEL)SDL_GetMouseState(&x,&y);
        else if(e.type==SDL_MOUSEMOTION){x=e.motion.x;y=e.motion.y;}
        else{x=e.button.x;y=e.button.y;}
        x=int(double(x)*surface->w/std::max(1,w));
        y=int(double(y)*surface->h/std::max(1,h));
        if(e.type==SDL_MOUSEWHEEL){
            native.tooltip.dismiss();
            const auto mods=SDL_GetModState();
            if(native.scroll(x,y,e.wheel.y?e.wheel.y:e.wheel.x,mods&KMOD_CTRL,mods&KMOD_SHIFT,write)){
                dirty=true;return true;
            }
            const auto local=native.point(x,y);wheelX=local.first;wheelY=local.second;return false;
        }
        if(e.type==SDL_MOUSEMOTION){
            if(native.focusedPointer(x,y))dirty=true;
            if(e.motion.state)native.tooltip.dismiss();
            if(native.move(x,y,write)){dirty=true;return true;}
            const auto local=native.point(x,y,true);
            e.motion.x=local.first;e.motion.y=local.second;return false;
        }
        if(e.type==SDL_MOUSEBUTTONDOWN){
            if(native.press(x,y,e.button.button==SDL_BUTTON_RIGHT,panel.input,write,randomize)){
                select(native.pressedControl);dirty=true;return true;
            }
            native.capture(x,y);
        }else if(native.dragActive()||native.state.handle!=WorkspaceInteraction::Handle::None){
            native.release();dirty=true;return true;
        }
        const auto local=native.point(x,y,true);
        e.button.x=local.first;e.button.y=local.second;
        if(e.type==SDL_MOUSEBUTTONUP)native.release();
        return false;
    }
};
} // namespace pm::ui
