// SPDX-License-Identifier: MIT
#pragma once
#include "hand.hpp"
#include "../../audio/event_queue.hpp"

namespace pm::engines::strike {
// Channel-local targets for sticks and mallets. Resolve learned CCs before
// calling control(). Copy the current location at note-on, never at tick().
struct StickInput {
    hand::Aim channels[16]{};
    audio::EventQueue<hand::Touch,64> auditions;
    void reset(){for(auto& item:channels)item={};}
    bool control(int ch,int cc,int value){
        if(cc==20||cc==121)channels[ch]={};
        if(cc<102||cc>104)return false;
        channels[ch].position(cc-102,value);
        return true;
    }
    bool submit(const char* key,const char* value,int parts,int strokes){
        hand::Touch tap;
        return key&&!std::strcmp(key,"surfaceStrike")&&tap.decode(value,parts,strokes)&&auditions.push(tap);
    }
};
}
