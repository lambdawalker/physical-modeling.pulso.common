// SPDX-License-Identifier: MIT
#pragma once
// The native editor owns the event loop. Yield to the browser between turns
// without copying its interaction logic into a second implementation.
#include <SDL.h>
#include <emscripten.h>
#include <functional>
inline int pulsoWait(SDL_Event* event,int milliseconds) {
    emscripten_sleep(emscripten_run_script_int("document.hidden") ? 250 : (milliseconds > 0 ? milliseconds : 1));
    return SDL_PollEvent(event);
}
inline void pulsoDelay(Uint32 milliseconds) { emscripten_sleep(emscripten_run_script_int("document.hidden") ? 250 : (milliseconds ? milliseconds : 1)); }
#define SDL_WaitEventTimeout pulsoWait
#define SDL_Delay pulsoDelay

namespace pulso_web {
struct Packet { unsigned char bytes[3]; };
inline Packet midi[256];
inline unsigned read=0,write=0;
inline bool panic=false;
inline std::function<void()> save;
inline SDL_AudioDeviceID device=0;
template<class Event>void drain(Event* events,unsigned& count,unsigned capacity) {
    if(panic) {
        count=0;read=write;panic=false;
        for(unsigned ch=0;ch<16 && count<capacity;++ch)
            events[count++]={0,3,{static_cast<unsigned char>(0xb0|ch),120,0}};
    }
    while(read!=write && count<capacity) {
        const auto& p=midi[read++%256];
        events[count++]={0,3,{p.bytes[0],p.bytes[1],p.bytes[2]}};
    }
}
}
extern "C" {
EMSCRIPTEN_KEEPALIVE inline void pulso_editor_stop() { pulso_web::panic=true; }
EMSCRIPTEN_KEEPALIVE inline void pulso_editor_midi(int status,int key,int value) {
    if(status<128||status>=240||key<0||key>127||value<0||value>127)return;
    if(pulso_web::write-pulso_web::read==256){pulso_web::panic=true;return;}
    pulso_web::midi[pulso_web::write++%256]={{static_cast<unsigned char>(status),static_cast<unsigned char>(key),static_cast<unsigned char>(value)}};
}
}
extern "C" EMSCRIPTEN_KEEPALIVE inline void pulso_editor_drop(const char* path) {
    SDL_Event event{};event.type=SDL_DROPFILE;event.drop.file=SDL_strdup(path);
    if(SDL_PushEvent(&event)<0)SDL_free(event.drop.file);
}

extern "C" EMSCRIPTEN_KEEPALIVE inline void pulso_editor_save() { if(pulso_web::save)pulso_web::save(); }

inline SDL_AudioDeviceID pulsoOpenAudio(const char* name,int capture,const SDL_AudioSpec* desired,SDL_AudioSpec* obtained,int changes) {
    return pulso_web::device=SDL_OpenAudioDevice(name,capture,desired,obtained,changes);
}
#define SDL_OpenAudioDevice pulsoOpenAudio
extern "C" EMSCRIPTEN_KEEPALIVE inline void pulso_editor_pause(int paused) {
    if(pulso_web::device)SDL_PauseAudioDevice(pulso_web::device,paused);
}
