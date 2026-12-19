// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

namespace pm::engines::strike::gesture {

// 0..15 stay available to the instrument's original strokes. These new
// actions are also their fixed MIDI keys on the respective drum channel.
enum Action { flat=16, palm, heel, tips, slap, press, rub, thumb };
inline constexpr int cc=110;
inline constexpr const char* names[]={"Classic stroke","Flat fingers","Palm","Heel",
                                      "Fingertips","Slap","Press","Rub","Thumb"};
inline constexpr const char* symbols[]={"F","P","H","Ft","S","Pr","Ru","Th"};

// Use one bit of the hit counter for the action bank. Every event still
// fits exactly in a 24-bit float mantissa, with the radius and hand intact.
constexpr unsigned feedback(unsigned serial,bool left,int radius,int action,int velocity){
    return ((serial&7)<<20)|((action&16)<<19)|(int(left)<<19)|
           (radius<<11)|((action&15)<<7)|velocity;
}
constexpr int actionOf(int code){return ((code>>7)&15)|((code>>19)&16);}

// A finite train of stick-slip impulses, driven by slide speed.
inline double friction(int& remaining,double& phase,double rate,double speed,
                       double amplitude,double& displacement,double& noise){
    const double u=remaining/(rate*(.28-.0015*speed));
    phase+=(105+2*speed+145*(1-u))/rate;
    if(phase>=1){
        phase-=1;
        displacement-=.061*amplitude*std::sin(std::numbers::pi*std::clamp(u,0.,1.));
        noise+=.24*amplitude;
    }
    --remaining;
    return .29*(1-std::clamp(u,0.,1.));
}

// The host parameter is appended after all released IDs. Zero follows the
// old stroke parameter, so a v1 project can restore it in either order.
template<int First, int Drums, int Last=rub>
struct Bank {
    static_assert(Last>=rub && Last<=thumb);
    static constexpr int count=Last-flat+1, end=First+Drums, total=end+2*Drums;
    static constexpr bool drum(int d){return d>=0&&d<Drums;}
    static constexpr int id(int d){return First+d;}
    static constexpr bool selector(int i){return i>=First&&i<end;}
    static constexpr bool direct(int n){return n>=flat&&n<=Last;}
    static constexpr int fromCC(int v){return 1+v*count/128;}
    static constexpr int step(int value,int direction){
        if(!value)return direction>0?1:count;
        return 1+(value-1+direction+count)%count;
    }
    static int selected(const float* a,int d,int classic){
        int v=drum(d)?int(a[id(d)]):0;
        return v?flat+v-1:classic;
    }

    // A step's velocity, timing and four-bit stroke field retain their
    // original ranges. One 16-bit word per bar distinguishes gesture keys
    // from classic strokes without rescaling existing host automation.
    static constexpr int mask(int d,int s){return end+2*d+s/16;}
    static constexpr int bit(int s){return 1<<(s%16);}
    static int decode(const float* a,int d,int s,int stroke){
        if(drum(d)&&(int(a[mask(d,s)])&bit(s))&&direct(flat+stroke))return flat+stroke;
        return stroke;
    }
    template<class Write>
    static void mark(const float* a,int d,int s,int action,Write write){
        if(!drum(d))return;
        int i=mask(d,s),word=int(a[i]);
        write(i,direct(action)?word|bit(s):word&~bit(s));
    }
};

// Gestures supply the shape and texture of contact only. Keep the local
// surface transfer (especially the shell), but never import the classic
// stroke's strike offset or residual hand pressure.
template<class Contact>
inline Contact contact(Contact hand,Contact surface,double radius,bool wall){
    hand.r=radius;
    hand.hold=0;
    if(wall){
        hand.tone*=surface.tone;
        hand.bright*=surface.bright;
        hand.noise=.5*(hand.noise+surface.noise);
    }
    return hand;
}

} // namespace pm::engines::strike::gesture
