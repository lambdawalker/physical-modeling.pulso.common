// SPDX-License-Identifier: MIT
#pragma once
#include "../midi/file.hpp"
#include "../engines/strike/hand.hpp"
#include <chrono>
#include <cstdio>

namespace pm::ui {
// Editor gestures only. Timestamp here, outside the real-time callback.
struct HandTake {
    using Clock=std::chrono::steady_clock;
    using Event=pm::midi::TrackEvent;
    std::vector<Event> events;
    Clock::time_point start;
    double bpm=0;
    const char* status="Record MIDI";
    int tick()const{
        return int(std::min(100000000.,std::chrono::duration<double>(Clock::now()-start).count()*8*bpm));
    }
    void begin(double tempo){
        events.clear();bpm=tempo;start=Clock::now();status="Stop & save";
    }
    void pressure(int part,float percent){
        if(bpm)events.push_back({tick(),Event::control,1,int(std::lround(percent*1.27)),part});
    }
    void add(const pm::engines::strike::hand::Touch& touch,int key,bool fingers=true){
        if(!bpm)return;
        int t=tick(),ch=touch.part;
        auto cc=[&](int k,int v){events.push_back({t,Event::control,k,v,ch});};
        auto p=touch.aim.point;
        if(!touch.velocity){
            if(!p.face)cc(121,0);
            else {cc(106,p.x);cc(107,p.y);}
            return;
        }
        cc(104,p.face==1?0:p.face==2?64:127);
        cc(102,p.x);cc(103,p.y);
        if(fingers){cc(108,touch.aim.turn);cc(109,touch.aim.spread);}
        events.push_back({t,Event::note,key,touch.velocity,ch});
        events.push_back({t+38,Event::note,key,0,ch});
    }
    bool finish(const char* path){
        auto bytes=pm::midi::encodeTrack(events,bpm,tick());
        bpm=0;status="Save failed";
        if(bytes.empty()||!path)return false;
        if(auto out=std::fopen(path,"wb")){
            bool ok=std::fwrite(bytes.data(),1,bytes.size(),out)==bytes.size();
            if(!std::fclose(out)&&ok){status="Saved / Record";return true;}
        }
        return false;
    }
};
}
