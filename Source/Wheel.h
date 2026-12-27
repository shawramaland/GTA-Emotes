#pragma once
// The emote wheel: hold the key, point with the mouse, let go. Rules only.
#include "Dances.h"

namespace em {
using Time=std::uint32_t;
struct WheelInput {
    bool key=false,party=false,click=false,cancel=false;    // held down right now
    int digit=0;                                             // 1..8, 0 none
    int scroll=0;                                            // pages, +1 is the next one
    float dx=0,dy=0;                                         // mouse, y downwards
};
enum class Pick { None,Tap,Dance,Party };
struct Wheel {
    static constexpr Time holdFor=170;
    static constexpr float ring=130.f,dead=26.f;
    bool open=false,closed=false;                            // closed: chosen already, the key is still down
    int slot=-1,page=0;                                      // the page is kept for the next time
    float x=0,y=0,glow[slots]{},grown=0,turned=0;
    Time since=0,last=0;
    bool wasKey=false,wasClick=false,wasParty=false,wasCancel=false,fresh=false;
    int dance() const { return slot<0?-1:page*slots+slot; }
    void reset() { const bool k=wasKey; *this=Wheel{}; wasKey=k; closed=k; }
    static int aimed(float x,float y) {
        if(x*x+y*y<dead*dead) return -1;
        const float a=std::atan2(x,-y)/(2*pi)*slots+.5f;       // the first one is on top, then clockwise
        return int(std::floor(a)+slots)%slots;
    }
    Pick tick(Time now,const WheelInput& in,bool allowed,int& which) {
        const float dt=std::min(.1f,float(last?now-last:0u)*.001f); last=now;
        const bool pressed=in.key && !wasKey,let=!in.key && wasKey,click=in.click && !wasClick,party=in.party && !wasParty,cancel=in.cancel && !wasCancel;
        wasKey=in.key; wasClick=in.click; wasParty=in.party; wasCancel=in.cancel;
        Pick out=Pick::None;
        if(pressed) { since=now; closed=false; fresh=true; }
        if(!allowed) { if(open) closed=true; open=false; fresh=false; }
        if(in.key && !open && !closed && fresh && allowed && now-since>=holdFor) { open=true; slot=-1; x=y=0; }
        if(open) {
            x+=in.dx; y+=in.dy;
            const float n=std::sqrt(x*x+y*y);
            if(n>ring) { x*=ring/n; y*=ring/n; }
            if(in.dx!=0.f || in.dy!=0.f) slot=aimed(x,y);
            if(dance()>=danceCount) slot=-1;
            if(in.scroll) { page=((page+in.scroll)%pages()+pages())%pages(); if(dance()>=danceCount) slot=-1; turned=in.scroll>0?1.f:-1.f; }
            if(in.digit>=1 && in.digit<=slots) { slot=in.digit-1; const float a=float(slot)*2*pi/slots; x=std::sin(a)*ring; y=-std::cos(a)*ring; }
            if(dance()>=danceCount) slot=-1;                // the last page may not be full
            if(party) out=Pick::Party;
            if(cancel) { open=false; closed=true; }
            else if(click && slot>=0) { which=dance(); out=Pick::Dance; open=false; closed=true; }
        } else if(party) out=Pick::Party;
        if(let) {
            if(open) { if(slot>=0) { which=dance(); out=Pick::Dance; } open=false; }
            else if(!closed && fresh && allowed && now-since<holdFor) out=Pick::Tap;
            closed=false; fresh=false;
        }
        grown+=((open?1.f:0.f)-grown)*std::min(1.f,dt*16.f);
        turned-=turned*std::min(1.f,dt*11.f);
        for(int i=0;i<slots;++i) glow[i]+=((open && slot==i?1.f:0.f)-glow[i])*std::min(1.f,dt*18.f);
        return out;
    }
};
// The time of the dance, in beats. It runs by itself and leans towards the
// music, so that a hiccup of the game never makes anybody jump.
struct Clock {
    double beat=0; float bpm=120;
    void step(float seconds,bool heard,double song,float songBpm) {
        if(heard) bpm+=(songBpm-bpm)*std::min(1.f,seconds*6.f);
        beat+=double(seconds)*bpm/60.0;
        if(!heard) return;
        double off=song-beat; off-=std::floor(off+.5);          // only the place within the beat matters
        const double pull=std::min(1.0,double(seconds)*4.0);
        beat+=off*pull;
        if(beat<0) beat=0;
    }
};
// How soon somebody joins: the closest first, everybody a little different.
inline Time joinDelay(float distance,unsigned chance) { return 250u+Time(std::clamp(distance,0.f,80.f)*48.f)+chance%650u; }
} // namespace em
