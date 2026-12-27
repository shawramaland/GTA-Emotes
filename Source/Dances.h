#pragma once
// The dances. Made for this mod out of steps everybody knows from weddings,
// discos and folk dancing. Time is counted in beats, every dance is a loop.
#include "Moves.h"
#include <string>
#include <cstdio>

namespace em {
constexpr float pi=3.14159265f;
inline float wrap(float b,float period) { b=std::fmod(b,period); return b<0?b+period:b; }
inline float mixed(float a,float b,float t) { return a+(b-a)*t; }
inline Vec mixed(Vec a,Vec b,float t) { return a+(b-a)*t; }
template<class T> struct Key { float at; T v; };
// Holds a value and moves on so that it arrives exactly on the beat. `over`
// goes a little too far first, like somebody who means it.
template<class T,int N> T hit(float b,float period,float move,const Key<T>(&k)[N],float over=0) {
    b=wrap(b,period);
    int next=0;
    while(next<N && k[next].at<=b) ++next;
    const T now=k[(next+N-1)%N].v,then=k[next%N].v;
    const float when=next<N?k[next].at:k[0].at+period;
    float t=1.f-(when-b)/move;
    if(t<=0.f) {
        // Settling after the last arrival.
        if(over<=0.f) return now;
        const T was=k[(next+N-2)%N].v;
        const float since=b-(next?k[next-1].at:k[N-1].at-period);
        return mixed(was,now,1.f+over*std::exp(-9.f*since)*std::cos(16.f*since));
    }
    t=ease(t);
    return mixed(now,then,t*(1.f+over));
}
// Never stops: runs smoothly through all of its points.
template<class T,int N> T flow(float b,float period,const Key<T>(&k)[N]) {
    b=wrap(b,period);
    int next=0;
    while(next<N && k[next].at<=b) ++next;
    const auto at=[&](int i) { return k[((i%N)+N)%N].v; };
    const float t1=k[(next+N-1)%N].at-(next?0.f:period),t2=next<N?k[next].at:k[0].at+period,t=(b-t1)/std::max(.001f,t2-t1);
    const T p0=at(next-2+N),p1=at(next-1+N),p2=at(next),p3=at(next+1);
    return p1+((p2-p0)*t+(p0*2.f-p1*5.f+p2*4.f-p3)*(t*t)+(p1*3.f-p0-p2*3.f+p3)*(t*t*t))*.5f;
}
inline float wave(float b,float period,float shift=0) { return std::sin(2*pi*(b/period+shift)); }
// Down on every beat, up in between.
inline float bounce(float b) { return .5f+.5f*std::cos(2*pi*b); }

struct Step {                       // one foot that is put down somewhere else
    static Vec go(Vec from,Vec to,float t,float high) {
        t=std::clamp(t,0.f,1.f);
        Vec v=mixed(from,to,ease(t)); v.z+=high*std::sin(pi*t);
        return v;
    }
};

inline Tilt mixed(Tilt a,Tilt b,float t) { return {mixed(a.yaw,b.yaw,t),mixed(a.pitch,b.pitch,t),mixed(a.roll,b.roll,t)}; }
inline Pose mixed(const Pose& a,const Pose& b,float t) {
    Pose p;
    p.hips=mixed(a.hips,b.hips,t); p.pelvis=mixed(a.pelvis,b.pelvis,t); p.chest=mixed(a.chest,b.chest,t); p.head=mixed(a.head,b.head,t); p.spin=mixed(a.spin,b.spin,t);
    for(int s=0;s<2;++s) {
        const Arm &c=a.arm[s],&d=b.arm[s];
        p.arm[s]={mixed(c.hand,d.hand,t),mixed(c.elbow,d.elbow,t),mixed(c.palm,d.palm,t),mixed(c.fingers,d.fingers,t),mixed(c.curl,d.curl,t),mixed(c.shrug,d.shrug,t),mixed(c.plant,d.plant,t),mixed(c.floor,d.floor,t)};
        const Foot &e=a.foot[s],&f=b.foot[s];
        p.foot[s]={mixed(e.at,f.at,t),mixed(e.out,f.out,t),mixed(e.heel,f.heel,t),mixed(e.knee,f.knee,t),mixed(e.loose,f.loose,t),mixed(e.air,f.air,t)};
    }
    return p;
}
// One half of a dance to the right and the same to the left. The change of
// sides takes `turn` beats, without stopping.
template<class F> Pose sides(float b,float half,float turn,F one) {
    const float t=wrap(b,half*2);
    const bool left=t>=half;
    const float u=left?t-half:t;
    const Pose p=one(u);
    if(turn<=0.f) return left?p.mirror():p;                // ends where the other side begins
    const float w=ease(u/turn);
    if(w>=1.f) return left?p.mirror():p;
    return left?mixed(p,p.mirror(),w):mixed(p.mirror(),p,w);
}

// 1. Side, together, side, together, and a snap on the second.
inline Pose sideStep(float b) {
    const float t=wrap(b,4);
    if(t>=2.f) return sideStep(t-2.f).mirror();
    Pose p;
    // Two beats to the right, from the left end to the right end.
    constexpr float way=.17f,stand=.10f;
    const float x=mixed(-way,way,ease(t*.62f));
    const float down=bounce(b);
    p.hips={x,0,-.035f-.035f*down};
    p.pelvis={-.12f*wave(t,4),.02f,.07f*std::sin(pi*t)};
    p.chest={-.30f*std::sin(pi*t*.5f),.05f,-.07f*std::sin(pi*t)};
    p.head={-.22f*std::sin(pi*t*.5f),.04f+.07f*down,.08f*std::sin(pi*t)};
    // The right foot goes on "one", the left one follows on "two".
    const Vec r=Step::go({-way+stand,0,0},{way+stand,.02f,0},(t+.12f)/.62f,.06f);
    const Vec l=Step::go({way+stand,0,0},{-way+stand+.01f,-.03f,0},(t-.88f)/.62f,.05f);
    p.foot[0].at=r; p.foot[1].at=l;
    p.foot[1].heel=t<.88f?.0f:.42f*ease((t-1.2f)/.4f); p.foot[0].heel=.42f*(1.f-ease((t+.12f)/.3f));
    const float s=ease(t/1.05f),back=ease((t-1.35f)/.6f),up=s*(1-back);
    p.arm[0].hand=mixed(Vec{.16f,.34f,-.62f},Vec{.62f,.30f,.10f},up);
    p.arm[0].elbow={.7f,-.6f,-1.f};
    p.arm[1].hand=mixed(Vec{.18f,.34f,-.62f},Vec{-.10f,.56f,-.34f},up);
    p.arm[1].elbow={.8f,-.5f,-1.f};
    p.arm[0].curl=t>.95f && t<1.45f?.25f:.95f; p.arm[1].curl=.9f;
    p.arm[0].shrug=.10f*up;
    return p;
}
// 2. The machine: everything on its own, everything with a jerk.
inline Pose robot(float b) {
  return sides(b,8,.45f,[](float t) {
    Pose p;
    constexpr float m=.20f,o=.10f;
    const Key<float> body[]={{0,.42f},{2,0},{3,-.42f},{5,0},{6,0}},look[]={{.5f,.75f},{1.5f,.0f},{2.5f,0},{3.5f,-.75f},{4.5f,0}},
        bow[]={{0,.03f},{6,.72f},{7,.36f},{7.5f,.03f}},tilt[]={{0,0},{1,.16f},{2,0},{4,-.16f},{5,0}},down[]={{0,-.03f},{2,-.08f},{4,-.03f},{6,-.14f},{7.5f,-.03f}},
        nod[]={{0,0},{6,.75f},{7,.15f},{7.5f,0}};
    p.chest={hit(t,8,m,body,o),hit(t,8,.35f,bow,.05f),hit(t,8,m,tilt,o)};
    p.pelvis={p.chest.yaw*.25f,p.chest.pitch*.35f,0};
    p.head={hit(t,8,.14f,look,o),hit(t,8,.3f,nod,.05f),0};
    p.hips={0,-.10f*p.chest.pitch,hit(t,8,m,down)};
    // Forearms on a hinge: up, down, or straight ahead with the elbow at the ribs.
    const Vec up{1.5f,0,0},low{-1.5f,0,0},ahead{0,1.f,0};
    const Key<Vec> right[]={{0,up},{2,low},{3,low},{4,up},{5,ahead},{6,low},{7,low},{7.5f,ahead}},
        left[]={{0,low},{1,ahead},{2,up},{4,low},{5,ahead},{6,low},{7,ahead},{7.5f,low}};
    const auto hinge=[&](Arm& arm,Vec v) {
        const Vec elbow=mixed(Vec{.52f,.10f,0},Vec{.10f,-.06f,-.52f},std::clamp(v.y,0.f,1.1f));
        arm.hand=elbow+Vec{0,std::cos(v.x)*.46f,std::sin(v.x)*.46f}; arm.elbow=elbow+Vec{.02f,-.10f,0};
    };
    hinge(p.arm[0],hit(t,8,.24f,right,.08f)); hinge(p.arm[1],hit(t,8,.24f,left,.08f));
    for(auto& a:p.arm) a.curl=.05f;
    for(auto& f:p.foot) { f.at.x=.15f; f.out=.10f; }
    return p;
  });
}
// 3. Hips in circles, hands up in the air.
inline Pose hips(float b) {
  return sides(b,8,1.f,[](float t) {
    Pose p;
    const float a=2*pi*t*.5f;                       // one circle in two beats
    p.hips={.105f*std::sin(a),.065f*std::cos(a),-.095f-.02f*std::cos(2*a)};
    p.pelvis={.20f*std::cos(a),-.16f*std::cos(a)+.06f,-.30f*std::sin(a)};
    p.chest={-.12f*std::cos(a),.05f+.05f*std::cos(a),.13f*std::sin(a)};
    p.head={.18f*std::sin(a*.5f),-.02f,-.12f*std::sin(a)};
    for(int s=0;s<2;++s) {
        const float o=s?-1.f:1.f;
        p.foot[s].at={.185f,s?.02f:-.02f,0}; p.foot[s].out=.30f; p.foot[s].knee=.22f;
        p.foot[s].heel=.30f*std::max(0.f,-o*std::sin(a));
    }
    // Four beats up high, four beats down the sides.
    const float sway=.12f*std::sin(a);
    const Key<Vec> r[]={{0,{.10f,.12f,.86f}},{1.5f,{-.02f,.20f,.80f}},{3,{.16f,.12f,.86f}},{4.5f,{.34f,.34f,.12f}},{5.5f,{.30f,.30f,-.42f}},{6.7f,{.52f,.28f,-.10f}}},
        l[]={{0,{-.02f,.20f,.80f}},{1.5f,{.14f,.10f,.86f}},{3,{-.02f,.20f,.80f}},{4.5f,{.34f,.34f,.16f}},{5.5f,{.30f,.30f,-.42f}},{6.7f,{.52f,.28f,-.06f}}};
    p.arm[0].hand=flow(t,8,r)+Vec{sway,0,0}; p.arm[1].hand=flow(t,8,l)+Vec{-sway,0,0};
    for(auto& m:p.arm) { m.elbow={1.f,.15f,-.35f}; m.curl=.35f; m.shrug=.22f*std::clamp(m.hand.z,0.f,1.f); m.palm={-.3f,.9f,.2f}; }
    return p;
  });
}
// 4. Saturday night: the finger to the ceiling and to the floor, then the reel.
inline Pose disco(float b) {
  return sides(b,8,.55f,[](float t) {
    Pose p;
    const Key<float> out[]={{0,1},{1,0},{2,1},{3,0},{4,1},{5,0}};       // 1 = the finger up
    float up=hit(t,8,.42f,out,.06f);
    const float reel=ease((t-5.4f)/.4f)*(1.f-ease((t-7.45f)/.45f));
    const float down=bounce(t);
    p.hips={mixed(.09f,-.07f,up),0,-.055f-.03f*down};
    p.pelvis={mixed(.22f,-.18f,up),.04f,mixed(-.20f,.20f,1.f-up)};
    p.chest={mixed(.42f,-.30f,up),mixed(.20f,-.04f,up),mixed(-.12f,.12f,up)};
    p.head={mixed(.30f,-.55f,up)*(1-reel),mixed(.28f,-.24f,up)*(1-reel)+.10f*reel*down,.10f*up};
    p.arm[0].hand=mixed(Vec{-.52f,.42f,-.62f},Vec{.62f,.10f,.74f},up);
    p.arm[0].elbow=mixed(Vec{.6f,.2f,.5f},Vec{.6f,-.7f,-.6f},up);
    p.arm[0].curl=.75f;
    p.arm[1].hand={.22f,.06f,-.60f}; p.arm[1].elbow={1.f,-.45f,.1f}; p.arm[1].fingers={-.55f,.75f,-.35f}; p.arm[1].palm={-.8f,-.5f,-.2f};
    if(reel>0) {
        const float a=2*pi*t*1.5f;
        for(int s=0;s<2;++s) {
            const float k=a+(s?pi:0.f);
            p.arm[s].hand=mixed(p.arm[s].hand,Vec{-.20f,.56f+.11f*std::cos(k),-.22f+.15f*std::sin(k)},reel);
            p.arm[s].elbow=mixed(p.arm[s].elbow,Vec{1.f,-.1f,-.45f},reel);
            p.arm[s].fingers=mixed(p.arm[s].fingers,Vec{-1.f,.25f,0},reel); p.arm[s].palm=mixed(p.arm[s].palm,Vec{-.1f,-1.f,0},reel);
            p.arm[s].curl=mixed(p.arm[s].curl,1.15f,reel);
        }
        p.chest.yaw*=1-reel; p.chest.pitch=mixed(p.chest.pitch,.16f,reel);
        p.hips.x=mixed(p.hips.x,.06f*std::sin(pi*t),reel);
    }
    p.foot[0].at={.17f,.03f,0}; p.foot[1].at={.17f,-.02f,0};
    p.foot[0].out=.35f; p.foot[1].out=.28f;
    p.foot[0].heel=.42f*(1-up)*(1-reel); p.foot[1].heel=.40f*up*(1-reel);
    p.foot[0].knee=mixed(-.12f,.2f,up);
    return p;
  });
}
// 5. Everybody jump.
inline Pose jump(float b) {
    const float t=wrap(b,8),f=wrap(t+.06f,1.f);     // off the ground for two thirds of the beat
    Pose p;
    const float air=f>.30f?std::sin(pi*(f-.30f)/.70f):0.f,squat=f<.30f?std::sin(pi*f/.30f):0.f;
    const int count=int(t+.06f)%8;
    const float side=count&1?-1.f:1.f;
    const bool big=count==7;
    const float high=(big?.27f:.15f)*air;
    p.hips={.02f*side*air,0,high-.03f-.13f*squat};
    p.pelvis={.10f*side*air,.06f+.10f*squat,0};
    p.chest={.16f*side*air,.05f+.16f*squat-.06f*air,.06f*side*air};
    p.head={0,.16f*squat-.14f*air,-.05f*side*air};
    for(int s=0;s<2;++s) {
        const bool mine=(s==0)==(side>0);
        const float tuck=(big?.24f:mine?.10f:.03f)*air;
        p.foot[s].at={mixed(.13f,big?.30f:.15f,air),-(big?0.f:tuck*1.1f),high*.93f+tuck*.55f};
        p.foot[s].heel=std::max(air>0?std::min(.75f,air*2.f):0.f,.0f);
        const float pump=mine || big?1.f:0.f;
        // The fist goes up with the jump.
        const float lift=ease(air*(big?1.05f:1.25f));
        p.arm[s].hand=mixed(Vec{.20f,.44f,-.20f},pump>0?Vec{.16f,.12f,.92f}:Vec{.26f,.46f,-.30f},lift);
        p.arm[s].elbow=pump>0?mixed(Vec{.55f,-.4f,-1.f},Vec{1.f,.2f,-.4f},lift):Vec{.55f,-.4f,-1.f};
        p.arm[s].curl=1.35f; p.arm[s].shrug=.30f*pump*lift;
    }
    return p;
}
// 6. The twist: on the balls of the feet, all the way down and up again.
inline Pose twist(float b) {
    const float t=wrap(b,16);
    Pose p;
    const float a=std::sin(pi*t);                   // one swing each way in two beats
    const Key<float> deep[]={{0,-.07f},{4,-.10f},{7,-.36f},{8.5f,-.36f},{11,-.09f},{13,-.08f}};
    const float low=flow(t,16,deep),lean=std::clamp((-low-.07f)*1.2f,0.f,.4f);
    p.hips={.035f*a,-lean*.18f,low};
    p.pelvis={.50f*a,.05f+lean*.5f,.05f*a};
    p.chest={-.38f*a,.08f+lean*.75f,-.07f*a};
    p.head={-.08f*a,.04f+lean*.2f,.08f*a};
    // Near the end one leg comes off the floor.
    const float kick=ease((t-12.f)/.6f)*(1.f-ease((t-14.6f)/.6f));
    for(int s=0;s<2;++s) {
        const float o=s?-1.f:1.f;
        p.foot[s].at={.145f,.02f*o,0};
        p.foot[s].out=.10f-o*.62f*a;                // both turn the same way
        p.foot[s].heel=.38f+.25f*lean; p.foot[s].knee=.10f;
        p.arm[s].hand={.20f,.52f+.20f*a*o,-.36f+.05f*std::fabs(a)}; p.arm[s].elbow={.75f,-.9f,-.45f}; p.arm[s].curl=1.25f;
        p.arm[s].fingers={}; 
    }
    p.foot[0].at=p.foot[0].at+Vec{.10f*kick,.24f*kick,.20f*kick}; p.hips.x-=.12f*kick; p.chest.roll-=.10f*kick;
    return p;
}
// 7. For Tommy: the chicken.
inline Pose chicken(float b) {
    const float t=wrap(b,8);
    Pose p;
    const float shake=ease((t-5.75f)/.35f)*(1.f-ease((t-7.45f)/.5f));    // the tail feathers
    const float f=wrap(t,1.f),peck=std::exp(-7.f*f)+(f>.8f?ease((f-.8f)/.2f):0.f);
    const float w=2*pi*t*2.f;
    p.hips={.055f*wave(t,2)*(1-shake)+.075f*std::sin(w)*shake,-.10f-.05f*shake+.03f*peck,-.12f-.13f*shake-.02f*peck};
    p.pelvis={.42f*std::sin(w)*shake,.34f+.14f*shake,.10f*wave(t,2)*(1-shake)};
    p.chest={-.12f*std::sin(w)*shake+.10f*wave(t,2)*(1-shake),.46f+.12f*shake+.05f*peck,0};
    p.head={.50f*wave(t,4,.125f)*(1-shake)*(1-peck),-.10f+.38f*peck,0};
    const float flap=mixed(.5f-.5f*std::cos(2*pi*t),.5f-.5f*std::cos(4*pi*t),shake);
    for(int s=0;s<2;++s) {
        auto& m=p.arm[s];
        m.hand={.17f+.06f*flap,.24f,-.20f+.10f*flap}; m.elbow={1.f,-.55f,mixed(-1.1f,.85f,flap)};
        m.fingers={-.45f,.15f,-.9f}; m.palm={-.75f,-.2f,.35f}; m.curl=.35f; m.shrug=.24f*flap;
        // Every second beat a foot comes up high and scratches.
        const float g=wrap(t+(s?1.f:0.f),2.f),up=g>1.f?std::sin(pi*(g-1.f)):0.f;
        p.foot[s].at={.13f,.04f+.10f*up*(1-shake),.21f*up*(1-shake)}; p.foot[s].out=.45f; p.foot[s].knee=.40f;
    }
    return p;
}
// 8. Down on the heels, arms folded, legs flying.
inline Pose cossack(float b) {
    const float t=wrap(b,16);
    Pose p;
    const float up=ease((t-12.1f)/.8f)*(1.f-ease((t-15.15f)/.8f));      // the last four beats are for the big jumps
    const float f=wrap(t,1.f),hop=std::sin(pi*f);
    const int count=int(t);
    const float side=count&1?-1.f:1.f;
    // One leg out on every beat, the other one carries.
    const float kick=std::clamp(1.25f*std::sin(pi*std::clamp((f+.02f)/.92f,0.f,1.f)),0.f,1.f);
    Pose low;
    low.hips={-.03f*side*kick,-.13f,-.47f+.055f*hop};
    low.pelvis={0,.10f,0}; low.chest={-.07f*side*kick,.10f,-.05f*side*kick}; low.head={0,-.04f,.06f*side*kick};
    for(int s=0;s<2;++s) {
        const bool mine=(s==0)==(side>0);
        const float k=mine?kick:0.f;
        low.foot[s].at=mixed(Vec{.105f,.03f,0},Vec{.15f,.70f,.15f},k);
        low.foot[s].heel=mixed(.62f,0.f,k); low.foot[s].out=mixed(.35f,.12f,k); low.foot[s].knee=mixed(.42f,.05f,k);
        if(k>0) low.foot[s].heel=-.55f*k+.62f*(1-k);
        // Folded in front of the chest, the right one on top.
        low.arm[s].hand={-.50f,.50f,s?-.17f:-.07f}; low.arm[s].elbow={1.f,.35f,s?-.32f:-.18f};
        low.arm[s].fingers={-1.f,-.20f,0}; low.arm[s].palm={-.15f,-.6f,-.8f}; low.arm[s].curl=.25f; low.arm[s].shrug=.10f;
    }
    if(up<=0) return low;
    // Up: arms wide, and a split jump on every second beat.
    const float g=wrap(t,2.f),air=g>.55f && g<1.65f?std::sin(pi*(g-.55f)/1.1f):0.f,squat=g<.55f?std::sin(pi*g/.55f):g>1.65f?std::sin(pi*(g-1.65f)/.35f)*.6f:0.f;
    Pose high;
    high.hips={0,0,.34f*air-.04f-.16f*squat};
    high.chest={0,.10f*squat-.05f*air,0}; high.head={0,-.10f*air,0};
    for(int s=0;s<2;++s) {
        high.foot[s].at={mixed(.13f,.66f,air),.10f*air,.34f*air+.30f*air*air}; high.foot[s].heel=.6f*air; high.foot[s].out=.45f; high.foot[s].knee=.3f;
        high.arm[s].hand={mixed(.70f,.86f,air),.12f,mixed(-.10f,.42f,air)}; high.arm[s].elbow={.1f,-.8f,-.7f}; high.arm[s].curl=.15f; high.arm[s].palm={0,.3f,1.f}; high.arm[s].shrug=.12f*air;
    }
    p=mixed(low,high,up);
    return p;
}
// Between two times: 0 before, 1 after.
inline float ramp(float t,float from,float to) { return ease((t-from)/(to-from)); }
inline float during(float t,float in0,float in1,float out0,float out1) { return ramp(t,in0,in1)*(1.f-ramp(t,out0,out1)); }

// ---- second page ----------------------------------------------------------
// 9. Running on the spot, one foot slides back while the other knee comes up.
inline Pose runner(float b) {
    const float t=wrap(b,8);
    Pose p;
    const float down=bounce(t+.08f),w=wave(t,2,.02f);
    p.hips={0,.03f,-.09f-.035f*down+.02f*(1-down)};
    p.pelvis={.10f*w,.10f,.03f*w}; p.chest={-.22f*w,.16f+.10f*down,0}; p.head={0,.06f+.12f*down,0};
    for(int s=0;s<2;++s) {
        const float q=wrap(t+(s?1.f:0.f),2);
        auto& f=p.foot[s];
        if(q<1.f) { f.at={.10f,mixed(.17f,-.27f,ease(q)),0}; f.heel=.55f*ramp(q,.55f,1.f); }
        else {
            const float u=q-1.f,up=std::sin(pi*std::min(1.f,u*1.02f));
            f.at={.10f,mixed(-.27f,.17f,ease(u*1.15f)),.40f*up}; f.heel=.55f*(1-ramp(u,.2f,.8f));
        }
        f.out=.08f;
        // Fists forward and back against the knees.
        const float a=std::cos(2*pi*q*.5f+pi);
        p.arm[s].hand={.12f,.40f+.24f*a,-.34f+.16f*a}; p.arm[s].elbow={.45f,-1.f,-.45f}; p.arm[s].curl=1.3f;
    }
    return p;
}
// 10. The lawn has to be watered: tick, tick, tick, and back in one go.
inline Pose sprinkler(float b) {
  return sides(b,8,.6f,[](float t) {
    Pose p;
    const Key<float> way[]={{0,-.95f},{1,-.62f},{2,-.28f},{3,.06f},{4,.40f},{5,.74f},{5.5f,.95f}};
    float a=t<5.7f?hit(t,8,.17f,way,.14f):mixed(.95f,-.95f,ramp(t,5.7f,7.6f));
    const float down=bounce(t);
    p.chest={-a*.75f,.10f+.05f*down,.05f*a}; p.pelvis={-a*.30f,.06f,.04f*a}; p.head={-a*.85f,.05f,0};
    p.hips={-.05f*a,0,-.075f-.03f*down};
    p.arm[0].hand={.10f-.05f*a,.95f,.10f}; p.arm[0].elbow={.6f,0,-1.f}; p.arm[0].curl=.10f; p.arm[0].shrug=.12f; p.arm[0].palm={-1.f,0,-.2f};
    p.arm[1].hand={-.18f,-.02f,.46f}; p.arm[1].elbow={1.f,.05f,.55f}; p.arm[1].fingers={-.8f,-.35f,.2f}; p.arm[1].palm={-.4f,.8f,0}; p.arm[1].curl=.3f; p.arm[1].shrug=.30f;
    p.foot[0].at={.16f,.03f,0}; p.foot[1].at={.16f,-.03f,0}; p.foot[0].out=.30f; p.foot[1].out=.30f;
    p.foot[1].heel=.30f*std::max(0.f,a);
    return p;
  });
}
// 11. The best guitar is the one nobody can hear.
inline Pose guitar(float b) {
    const float t=wrap(b,16);
    Pose p;
    const float mill=during(t,11.6f,12.1f,15.2f,15.8f),strum=std::sin(4*pi*t)*(1-mill),bang=bounce(t);
    const float knee=during(t,7.4f,8.2f,11.2f,11.9f);               // down on one knee for the solo
    p.hips={.03f*wave(t,4),-.02f*(1-knee),mixed(-.12f-.02f*bang,-.50f,knee)};
    p.pelvis={-.28f,-.12f*(1-knee)-.10f*knee,.05f}; p.chest={-.42f,mixed(-.16f+.14f*bang,-.30f+.05f*bang,knee),.12f};
    p.head={.10f,mixed(-.02f+.34f*bang,-.42f,knee),-.10f};
    p.arm[1].hand={.58f,.44f+.05f*wave(t,2),.02f+.03f*wave(t,1)}; p.arm[1].elbow={.5f,-.4f,-1.f}; p.arm[1].palm={-.7f,-.3f,.6f}; p.arm[1].curl=.95f;
    p.arm[0].hand={-.10f,.44f,-.60f+.10f*strum}; p.arm[0].elbow={1.f,-.5f,.1f}; p.arm[0].palm={-.3f,-1.f,0}; p.arm[0].curl=.8f;
    if(mill>0) {
        const float a=2*pi*(t-12.f)*.5f*2.f;                        // the whole arm round, once a beat
        p.arm[0].hand=mixed(p.arm[0].hand,Vec{.22f,.62f*std::sin(a)+.18f,-.70f*std::cos(a)},mill); p.arm[0].elbow=mixed(p.arm[0].elbow,Vec{1.f,-.2f,-.1f},mill);
    }
    p.foot[0].at=mixed(Vec{.23f,-.04f,0},Vec{.15f,-.42f,0},knee); p.foot[0].heel=mixed(0.f,1.15f,knee); p.foot[0].out=mixed(.40f,.10f,knee);
    p.foot[1].at=mixed(Vec{.23f,.08f,0},Vec{.16f,.34f,0},knee); p.foot[1].out=.35f; p.foot[1].heel=.25f*(1-bang)*(1-knee);
    return p;
}
// 12. Hair not needed.
inline Pose headbang(float b) {
  return sides(b,8,.8f,[](float t) {
    Pose p;
    const float f=wrap(t,1.f),down=std::pow(.5f+.5f*std::cos(2*pi*(f-.04f)),1.5f);
    p.hips={0,-.09f*down,-.12f-.05f*down};
    p.pelvis={0,.10f+.22f*down,0}; p.chest={.05f,.18f+.46f*down,0}; p.head={.10f*wave(t,4),-.12f+1.05f*down,.16f*wave(t,4,.1f)};
    p.arm[0].hand=mixed(Vec{.36f,.40f,.62f},Vec{.34f,.60f,.50f},down); p.arm[0].elbow={1.f,.1f,-.7f}; p.arm[0].curl=1.2f; p.arm[0].shrug=.25f; p.arm[0].palm={0,1.f,0};
    p.arm[1].hand={.20f,.34f-.05f*down,-.66f}; p.arm[1].elbow={.8f,-.8f,-.1f}; p.arm[1].curl=1.3f;
    p.foot[0].at={.21f,.12f,0}; p.foot[1].at={.20f,-.12f,0}; p.foot[0].out=.30f; p.foot[1].out=.40f;
    return p;
  });
}
// 13. Knee, kick, knee, kick. The skirt is up to you.
inline Pose cancan(float b) {
    const float t=wrap(b,8);
    Pose p;
    const float f=wrap(t+.08f,1.f),hop=std::sin(pi*f);
    const int count=int(t+.08f)%4;
    const bool right=count<2,high=count&1;
    p.hips={right?-.05f:.05f,0,-.03f+.045f*hop};
    p.pelvis={0,high?-.10f*hop:0,(right?-1.f:1.f)*.05f}; p.chest={(right?1.f:-1.f)*.10f*hop,high?-.12f*hop+.02f:.05f,0}; p.head={0,-.04f,(right?-1.f:1.f)*.06f};
    for(int s=0;s<2;++s) {
        auto& foot=p.foot[s];
        const bool mine=(s==0)==right;
        const float up=mine?std::pow(hop,.8f):0.f;
        foot.at={.10f,0,.045f*hop*.9f}; foot.heel=.40f; foot.out=.14f;
        foot.loose=up; foot.air=high?Vec{.04f,.84f,.30f}:Vec{.06f,.40f,-.42f}; if(mine) foot.heel=mixed(.40f,high?.75f:.95f,up); foot.knee=.10f;
        p.arm[s].hand={.26f+.10f*hop,.20f,-.52f+.10f*hop}; p.arm[s].elbow={1.f,-.45f,0}; p.arm[s].curl=1.1f; p.arm[s].palm={-.5f,0,-1.f}; p.arm[s].shrug=.08f*hop;
    }
    return p;
}
// 14. Hora: arms on the neighbours' shoulders, side, behind, side, kick.
inline Pose hora(float b) {
  return sides(b,4,0,[](float t) {
    Pose p;
    constexpr float w=.24f,st=.11f;
    const float x=mixed(-w,w,ease(t/2.9f)),f=wrap(t,1.f),hop=std::sin(pi*f),kick=during(t,2.75f,3.25f,3.6f,3.98f);
    p.hips={x,0,-.05f+.035f*hop};
    p.pelvis={-.25f*during(t,.9f,1.3f,1.7f,2.2f),0,.04f*wave(t,2)}; p.chest={0,-.04f*kick+.03f,.05f*wave(t,2)}; p.head={-.25f*(1-kick),-.05f,.06f*wave(t,2)};
    // Right foot: out on one, out again on three. Left foot: behind on two, up on four.
    const Vec r0{-w+st,0,0},r1{.02f+st,.02f,0},r2{w+st,0,0};
    p.foot[0].at=t<1.6f?Step::go(r0,r1,(t+.1f)/.6f,.07f):Step::go(r1,r2,(t-1.75f)/.55f,.07f);
    const Vec l0{w+st,0,0},l1{-.02f-st,-.17f,0},l2{-w+st,0,0};
    p.foot[1].at=t<2.4f?Step::go(l0,l1,(t-.75f)/.55f,.06f):l1;
    if(t>2.4f) { p.foot[1].at=mixed(l1,l2,ramp(t,2.5f,3.9f)); p.foot[1].at.z=0; }
    p.foot[1].loose=during(t,2.55f,3.1f,3.55f,3.95f); p.foot[1].air={-.10f,.62f,-.62f}; p.foot[1].heel=.35f*kick;
    p.foot[0].heel=.20f*hop;
    for(auto& a:p.arm) { a.hand={.88f,.10f,.10f+.03f*hop}; a.elbow={0,-.7f,-1.f}; a.curl=.45f; a.palm={0,.2f,-1.f}; a.shrug=.14f; }
    return p;
  });
}
// 15. Heel, toe, heel, toe: the floor is ice.
inline Pose shuffle(float b) {
  return sides(b,4,0,[](float t) {
    Pose p;
    const float half=wrap(t*2.f,2.f),tw=std::sin(pi*t*2.f),lift=.5f-.5f*std::cos(2*pi*t);
    const float x=mixed(-.16f,.16f,t/4.f);
    p.hips={x,0,-.07f-.02f*bounce(t*2)}; (void)half;
    p.pelvis={.30f*tw,.06f,.07f}; p.chest={-.12f*tw,.10f,-.06f}; p.head={-.12f,.05f,.05f};
    // The standing foot walks sideways on heel and toe, the other one stamps.
    p.foot[0].at={x+.11f,0,0}; p.foot[0].out=.25f+.55f*tw; p.foot[0].heel=.22f*std::max(0.f,tw);
    p.foot[1].at={.11f+.14f*lift-x,.05f*lift,.20f*lift}; p.foot[1].out=.30f; p.foot[1].heel=.30f*lift; p.foot[1].knee=.35f;
    p.arm[0].hand={.38f+.10f*lift,.26f,-.62f+.24f*lift}; p.arm[1].hand={.38f+.14f*lift,.26f,-.62f+.34f*lift};
    for(auto& a:p.arm) { a.elbow={.6f,-1.f,.1f}; a.curl=.7f; a.shrug=.08f*lift; }
    return p;
  });
}
// 16. One, two, three, hold. Five, six, seven, hold.
inline Pose salsa(float b) {
    const float t=wrap(b,8);
    Pose p;
    const Key<float> along[]={{0,.0f},{1,.115f},{2,.02f},{3,0},{5,-.115f},{6,-.02f},{7,0}},sway[]={{0,-1},{1,1},{2,-1},{3,1},{4,.6f},{5,-1},{6,1},{7,-1},{7.7f,-.7f}};
    const float y=flow(t,8,along),s=flow(t,8,sway);
    p.hips={.075f*s,y,-.065f-.015f*std::fabs(s)};
    p.pelvis={.20f*s,.02f,-.24f*s}; p.chest={-.16f*s,.02f,.12f*s}; p.head={.10f*s,-.03f,-.04f*s};
    // Left foot forward on one, right foot back on five.
    const float l=during(t,.35f,.95f,2.05f,2.75f),r=during(t,4.35f,4.95f,6.05f,6.75f);
    const float ll=std::sin(pi*std::clamp((t-.35f)/.6f,0.f,1.f))+std::sin(pi*std::clamp((t-2.05f)/.7f,0.f,1.f)),rl=std::sin(pi*std::clamp((t-4.35f)/.6f,0.f,1.f))+std::sin(pi*std::clamp((t-6.05f)/.7f,0.f,1.f));
    p.foot[1].at={.10f,.30f*l,.035f*ll}; p.foot[0].at={.10f,-.30f*r,.035f*rl};
    p.foot[0].heel=.40f*l+.30f*r+.15f*std::max(0.f,-s); p.foot[1].heel=.40f*r+.15f*std::max(0.f,s);
    for(int i=0;i<2;++i) { const float o=i?-1.f:1.f; auto& a=p.arm[i]; a.hand={.22f+.05f*s*o,.46f+.12f*s*o,-.24f+.07f*s*o}; a.elbow={.8f,-.7f,-.55f}; a.curl=.6f; a.palm={-.5f,0,-.6f}; }
    // On the last hold one hand goes up.
    const float up=during(t,6.8f,7.3f,7.7f,8.f); p.arm[0].hand=mixed(p.arm[0].hand,Vec{.24f,.20f,.80f},up); p.arm[0].elbow=mixed(p.arm[0].elbow,Vec{1.f,0,-.2f},up);
    return p;
}
// ---- third page -----------------------------------------------------------
// 17. Four times round on one foot, and stand as if it was nothing.
inline Pose tornado(float b) {
    const float t=wrap(b,16);
    Pose p;
    const float wind=during(t,2.0f,3.2f,3.4f,3.9f),go=during(t,3.6f,4.4f,10.6f,11.2f),show=during(t,10.9f,11.4f,14.6f,15.6f),down=bounce(t)*(1-go)*(1-show);
    const float u=std::clamp((t-3.6f)/7.4f,0.f,1.f);
    p.spin=-2*pi*6.f*(u<.5f?2*u*u:1-2*(1-u)*(1-u));                // six turns, slow, fast, slow
    p.hips={.05f*go+.05f*wave(t,2)*(1-go)*(1-show),0,-.05f-.03f*down-.10f*wind-.01f*go};
    p.chest={.75f*wind,.06f+.05f*down-.06f*show,0}; p.pelvis={.35f*wind,0,0}; p.head={.2f*wind,-.05f*go-.10f*show,0};
    const Vec rest{.22f,.36f,-.55f};
    const float tight=go*during(t,4.6f,5.6f,9.8f,10.8f);
    for(int s=0;s<2;++s) {
        auto& a=p.arm[s];
        a.hand=mixed(mixed(rest,Vec{.90f,.25f,-.02f},std::max(go,wind*.8f)),Vec{-.18f,.44f,-.12f},tight); a.elbow=mixed(Vec{.6f,-.8f,-.6f},Vec{1.f,.2f,-.7f},go); a.curl=mixed(.7f,.3f,go);
        a.hand=mixed(a.hand,s?Vec{.30f,.05f,.90f}:Vec{.95f,.12f,.12f},show); a.elbow=mixed(a.elbow,Vec{.4f,-.3f,-1.f},show); a.shrug=.2f*show; a.palm=Vec{0,.4f,1.f}*show;
    }
    p.foot[0].at={mixed(.12f,.03f,go),0,0}; p.foot[0].heel=.55f*go; p.foot[0].out=.1f;
    p.foot[1].loose=go; p.foot[1].air={.14f,.30f,-.40f}; p.foot[1].heel=.6f*go; p.foot[1].knee=mixed(.12f,1.1f,go);
    p.foot[1].at=mixed(Vec{.13f,-.02f,0},Vec{.10f,-.26f,0},show); p.foot[1].heel=mixed(p.foot[1].heel,.75f,show*(1-go));
    return p;
}
// Down on the belly: what the worm and nobody else needs.
inline Pose flatOut(float w) {
    Pose p;
    // w runs through him from the shoulders to the toes, once in two beats.
    const float c=std::sin(w),h=std::sin(w-1.5f),l=std::sin(w-2.8f);
    p.hips={0,.10f,-.875f+.17f*std::max(0.f,h)+.02f};
    p.chest={0,1.42f-.44f*c,0}; p.pelvis={0,1.55f+.42f*std::sin(w-.9f),0}; p.head={0,.60f-.34f*c,0};
    for(int s=0;s<2;++s) {
        p.foot[s].loose=1; p.foot[s].air={.03f,-.30f*std::max(0.f,l)-.02f,-.95f+.10f*std::max(0.f,l)}; p.foot[s].heel=1.1f; p.foot[s].knee=.05f;
        p.arm[s].plant=1; p.arm[s].floor={.27f,.62f,0}; p.arm[s].elbow={.8f,.3f,-.8f}; p.arm[s].curl=.1f;
    }
    return p;
}
inline Pose crouch() {
    Pose p;
    p.hips={0,-.05f,-.52f}; p.pelvis={0,.55f,0}; p.chest={0,.85f,0}; p.head={0,.25f,0};
    for(int s=0;s<2;++s) { p.foot[s].at={.13f,0,0}; p.foot[s].heel=.75f; p.foot[s].knee=.35f; p.arm[s].plant=1; p.arm[s].floor={.20f,.52f,0}; p.arm[s].elbow={.8f,.2f,-.5f}; p.arm[s].curl=.1f; }
    return p;
}
inline Pose groove(float t) {
    Pose p;
    const float down=bounce(t);
    p.hips={.04f*wave(t,2),0,-.05f-.035f*down}; p.pelvis={.08f*wave(t,2),.02f,-.06f*wave(t,2)}; p.chest={-.12f*wave(t,2),.06f+.05f*down,.04f*wave(t,2)}; p.head={0,.02f+.10f*down,0};
    for(int s=0;s<2;++s) { const float o=s?-1.f:1.f; p.arm[s].hand={.20f,.42f+.10f*o*wave(t,2),-.42f}; p.arm[s].elbow={.7f,-.8f,-.6f}; p.arm[s].curl=1.1f; p.foot[s].at={.14f,0,0}; }
    return p;
}
// 18. The worm.
inline Pose worm(float b) {
    const float t=wrap(b,16);
    if(t<2.f) return mixed(groove(t),crouch(),ramp(t,1.f,2.f));
    if(t>14.6f) return mixed(crouch(),groove(t),ramp(t,14.9f,15.9f));
    const Pose low=flatOut(pi*(t-3.f));
    if(t<3.2f) return mixed(crouch(),low,ramp(t,2.f,3.1f));
    if(t>13.4f) return mixed(low,crouch(),ramp(t,13.5f,14.6f));
    return low;
}
// 19. Round on the hands with flying feet, then freeze.
inline Pose breaker(float b) {
    const float t=wrap(b,16);
    Pose p;
    // The crab: hands behind, one leg out on every beat, turning all the time.
    const float f=wrap(t,1.f),kick=std::sin(pi*f);
    const bool right=int(t)%2==0;
    p.hips={0,0,-.56f+.05f*kick}; p.pelvis={0,-.62f,0}; p.chest={(right?-.18f:.18f)*kick,-.72f,0}; p.head={0,-.05f,0};
    for(int s=0;s<2;++s) {
        const bool mine=(s==0)==right;
        p.foot[s].at={.17f,.42f,0}; p.foot[s].knee=.15f; p.foot[s].out=.15f;
        p.foot[s].loose=mine?std::pow(kick,.7f):0; p.foot[s].air={.10f,.70f,-.62f}; p.foot[s].heel=mine?-.2f*kick:0;
        p.arm[s].plant=1; p.arm[s].floor={.27f,-.50f,0}; p.arm[s].elbow={.4f,-1.f,.1f}; p.arm[s].curl=.1f;
    }
    if(t>1.9f && t<10.1f) p.spin=2*pi*2.f*ramp(t,2.f,10.f)*.0f+2*pi*2.f*std::clamp((t-2.f)/8.f,0.f,1.f);
    // The freeze: head down, legs in the air, crooked on purpose.
    Pose ice;
    ice.hips={-.03f,.02f,-.20f}; ice.pelvis={.35f,2.72f,.30f}; ice.chest={.20f,2.86f,.12f}; ice.head={0,2.55f,0};
    for(int s=0;s<2;++s) { ice.foot[s].loose=1; ice.foot[s].heel=.9f; ice.arm[s].plant=1; ice.arm[s].floor={.26f,.18f,0}; ice.arm[s].elbow={1.f,-.3f,.2f}; ice.arm[s].curl=.1f; }
    ice.foot[0].air={.42f,.42f,-.52f}; ice.foot[1].air={.20f,-.38f,-.72f}; ice.foot[0].knee=.4f;
    if(t<2.f) return mixed(groove(t),p,ramp(t,1.0f,2.f));
    if(t<10.f) return p;
    p.spin=0;
    if(t<11.2f) return mixed(mixed(p,crouch(),ramp(t,10.f,10.6f)),ice,ramp(t,10.5f,11.2f));
    if(t<14.f) { ice.foot[0].air.y+=.05f*wave(t,1); return ice; }
    return mixed(mixed(ice,crouch(),ramp(t,14.f,14.9f)),groove(t),ramp(t,14.9f,15.9f));
}
// 20. On the head.
inline Pose headspin(float b) {
    const float t=wrap(b,16);
    Pose p;
    const float u=std::clamp((t-3.6f)/8.6f,0.f,1.f),fast=during(t,4.6f,6.f,10.f,11.4f),open=.5f-.5f*std::cos(2*pi*std::clamp((t-5.f)/6.f,0.f,1.f)*2.f);
    p.spin=2*pi*9.f*(u*u*(3-2*u));
    p.hips={0,0,-.125f}; p.pelvis={0,pi,0}; p.chest={0,pi,0}; p.head={0,pi,0};
    for(int s=0;s<2;++s) {
        const float o=s?-1.f:1.f;
        p.foot[s].loose=1; p.foot[s].heel=1.0f; p.foot[s].air=mixed(Vec{.08f,.12f*o,-.94f},Vec{.62f,.10f*o,-.60f},open); p.foot[s].knee=.3f;
        p.arm[s].plant=1-fast; p.arm[s].floor={.27f,.24f,0}; p.arm[s].hand={.93f,.10f,.10f}; p.arm[s].elbow={.2f,-1.f,0}; p.arm[s].curl=.2f;
    }
    if(t>3.6f && t<12.2f) return p;
    p.spin=0;
    if(t<2.f) return mixed(groove(t),crouch(),ramp(t,1.f,2.f));
    if(t<=3.6f) return mixed(crouch(),p,ramp(t,2.1f,3.5f));
    if(t<13.8f) return mixed(p,crouch(),ramp(t,12.3f,13.7f));
    return mixed(crouch(),groove(t),ramp(t,13.9f,15.f));
}
// 21. Wait for it.
inline Pose flip(float b) {
    const float t=wrap(b,8);
    Pose p=groove(t);
    const float squat=during(t,2.9f,3.75f,3.8f,4.05f),air=std::clamp((t-3.95f)/1.45f,0.f,1.f),up=std::sin(pi*air),land=during(t,5.32f,5.5f,5.6f,6.1f),proud=during(t,5.7f,6.2f,7.3f,7.95f);
    const float tuck=during(t,4.2f,4.55f,4.95f,5.3f),turn=t<5.45f?-2*pi*ramp(t,4.1f,5.32f):0.f,ready=during(t,2.6f,3.2f,7.4f,7.95f);
    const float low=std::max(squat,land);
    const Pose g=p;
    p.hips={0,mixed(-.03f,-.10f,low),1.05f*up-.05f-.36f*low}; p.pelvis={0,.30f*low,0}; p.chest={0,.55f*low-.10f*up,0}; p.head={0,-.15f*low,0};
    for(int s=0;s<2;++s) {
        const float o=s?-1.f:1.f; (void)o;
        p.foot[s].at={.14f,0,0}; p.foot[s].loose=air>0 && air<1?std::min(1.f,up*3.f):0; p.foot[s].air=mixed(Vec{.04f,.0f,-.96f},Vec{.10f,.52f,-.22f},tuck); p.foot[s].heel=.7f*std::min(1.f,up*3)+.25f*squat;
        auto& a=p.arm[s];
        // The arms swing from behind him up over the front.
        const float phi=mixed(-.75f,2.95f,ramp(t,3.35f,4.35f));
        a.hand=mixed(Vec{.18f,.93f*std::sin(phi),-.93f*std::cos(phi)},Vec{-.02f,.74f,-.40f},ramp(t,4.25f,4.7f)); a.elbow={.55f,-std::cos(phi),-std::sin(phi)};
        a.elbow=mixed(a.elbow,Vec{.7f,-.5f,-.6f},ramp(t,4.3f,4.8f));
        a.hand=mixed(a.hand,Vec{.40f,.62f,-.42f},ramp(t,4.95f,5.5f));
        a.hand=mixed(a.hand,Vec{.52f,.05f,.80f},proud); a.curl=.7f; a.shrug=.2f*proud;
    }
    p.hips.z+=proud*(.02f-.02f*bounce(t)); p.head.pitch-=.12f*proud;
    Pose out=mixed(g,p,ready);
    // One full turn backwards, all of him together.
    out.pelvis.pitch+=turn; out.chest.pitch+=turn; out.head.pitch+=turn;
    return out;
}
// 22. He has been like this since Friday.
inline Pose zombie(float b) {
  return sides(b,8,1.2f,[](float t) {
    Pose p;
    const float drag=ramp(t,1.2f,3.4f)-ramp(t,5.2f,7.2f),jerk=std::exp(-6.f*wrap(t,4.f))*std::cos(14.f*wrap(t,4.f)),sway=wave(t,8);
    p.hips={.09f*sway,.05f,-.10f-.02f*wave(t,4)};
    p.pelvis={.12f*sway,.05f,.10f*sway}; p.chest={-.16f*sway+.10f*jerk,.24f+.05f*wave(t,4),-.16f*sway}; p.head={.10f*jerk,.10f+.18f*jerk,.42f+.10f*sway};
    p.arm[0].hand={.02f,.90f,.06f+.06f*wave(t,4)+.05f*jerk}; p.arm[1].hand={.05f,.80f,-.14f+.06f*wave(t,4,.3f)};
    for(auto& a:p.arm) { a.elbow={.7f,-.1f,-1.f}; a.fingers={-.1f,.75f,-.70f}; a.palm={0,-.7f,-.8f}; a.curl=.75f; a.shrug=.16f; }
    p.foot[0].at={.13f,.10f,0}; p.foot[0].out=.15f; p.foot[1].at={.15f,-.24f+.10f*drag,0}; p.foot[1].out=.75f; p.foot[1].heel=.22f;
    return p;
  });
}
// 23. King of the block.
inline Pose gorilla(float b) {
  return sides(b,8,.7f,[](float t) {
    Pose p;
    const float roar=during(t,5.7f,6.15f,7.2f,7.8f),stomp=wave(t,2),drum=std::sin(4*pi*t);
    p.hips={.10f*stomp*(1-roar),-.10f*(1-roar),mixed(-.24f+.03f*std::fabs(stomp),-.10f,roar)};
    p.pelvis={0,.30f*(1-roar),.10f*stomp*(1-roar)}; p.chest={.10f*stomp*(1-roar),mixed(.42f,-.22f,roar),-.06f*stomp*(1-roar)}; p.head={.12f*stomp*(1-roar),mixed(-.05f,-.34f,roar),0};
    for(int s=0;s<2;++s) {
        const float o=s?-1.f:1.f,beat=.5f+.5f*drum*o;
        auto& a=p.arm[s];
        a.hand=mixed(Vec{-.12f,.36f,-.20f},Vec{.34f,.56f,-.06f},beat); a.elbow={1.f,.1f,-.25f}; a.curl=1.35f; a.palm={-.4f,-1.f,0};
        a.hand=mixed(a.hand,Vec{.86f,.10f,.36f},roar); a.elbow=mixed(a.elbow,Vec{.1f,-.6f,-1.f},roar); a.shrug=.25f;
        p.foot[s].at={.25f,.04f,.12f*std::max(0.f,-o*stomp)*(1-roar)}; p.foot[s].out=.50f; p.foot[s].knee=.40f;
    }
    return p;
  });
}
// 24. As in the stadium. The further away, the later.
inline Pose stadium(float b) {
    const float t=wrap(b,8);
    const float up=during(t,2.1f,3.0f,3.5f,4.6f),dip=during(t,1.0f,1.9f,2.0f,2.5f);
    Pose p=groove(t);
    Pose q;
    q.hips={0,0,mixed(-.05f,-.34f,dip)+.10f*std::sin(pi*std::clamp((t-2.6f)/.9f,0.f,1.f))}; q.pelvis={0,.30f*dip,0}; q.chest={0,.45f*dip-.12f*up,0}; q.head={0,-.10f*dip-.25f*up,0};
    const float off=std::sin(pi*std::clamp((t-2.6f)/.9f,0.f,1.f));
    for(int s=0;s<2;++s) {
        q.arm[s].hand=mixed(Vec{.30f,.30f,-.70f},Vec{.24f,.12f,.94f},up); q.arm[s].elbow=mixed(Vec{.6f,-.7f,-.2f},Vec{1.f,.1f,-.2f},up); q.arm[s].curl=.12f; q.arm[s].palm={0,.8f,.3f}; q.arm[s].shrug=.28f*up;
        q.foot[s].at={.14f,0,.09f*off}; q.foot[s].heel=.6f*off+.25f*dip;
    }
    return mixed(p,q,during(t,.6f,1.2f,4.4f,5.2f));
}
// `canon`: how many beats later somebody ten metres away does the same.
struct Dance {
    const char* name; Pose(*step)(float); float bpm; int beats,tune; float canon; const Clip* clip;
    Pose at(float b) const { return clip?clip->at(b):step(b); }
};
constexpr int ownDances=24,mostDances=600,slots=8;
constexpr Dance ownList[ownDances]={
    {"Side Step",sideStep,112,4,0,0,nullptr},{"Robot",robot,104,16,1,0,nullptr},{"Hips",hips,122,16,2,0,nullptr},{"Disco",disco,118,16,3,0,nullptr},
    {"Jump",jump,132,8,4,0,nullptr},{"Twist",twist,164,16,5,0,nullptr},{"Chicken",chicken,116,8,6,0,nullptr},{"Cossack",cossack,138,16,7,0,nullptr},
    {"Runner",runner,120,8,8,0,nullptr},{"Sprinkler",sprinkler,112,16,0,0,nullptr},{"Air Guitar",guitar,140,16,9,0,nullptr},{"Headbanger",headbang,140,16,9,0,nullptr},
    {"Can-Can",cancan,150,8,10,0,nullptr},{"Hora",hora,132,8,11,0,nullptr},{"Shuffle",shuffle,136,8,12,0,nullptr},{"Salsa",salsa,176,8,13,0,nullptr},
    {"Tornado",tornado,120,16,8,0,nullptr},{"Worm",worm,112,16,14,0,nullptr},{"Breaker",breaker,112,16,14,0,nullptr},{"Headspin",headspin,112,16,14,0,nullptr},
    {"Backflip",flip,132,8,4,0,nullptr},{"Zombie",zombie,108,16,15,0,nullptr},{"Gorilla",gorilla,120,16,16,0,nullptr},{"The Wave",stadium,118,8,3,2.6f,nullptr}};
// The 24 above and after them every file from the folder EmoteDances.
inline Dance dances[mostDances]; inline int danceCount=0;
inline Clip* clips[mostDances]; inline char clipNames[mostDances][24];
inline void ownOnly() { for(int i=0;i<ownDances;++i) dances[i]=ownList[i]; danceCount=ownDances; }
inline int pages() { return (danceCount+slots-1)/slots; }
// The mod's own tune that comes closest to the speed of a recorded dance.
inline int nearestTune(float bpm) {
    int best=0; float least=9;
    for(const auto& d:ownList) { float o=std::fabs(std::log2(bpm/d.bpm)); o=std::min(o,std::fabs(o-1.f)+.05f); if(o<least) { least=o; best=d.tune; } }
    return best;
}
inline float tuneBpm(int tune) { for(const auto& d:ownList) if(d.tune==tune) return d.bpm; return 120; }
inline bool addDance(const char* name,const std::uint8_t* data,std::size_t size) {
    if(danceCount>=mostDances || !*name) return false;
    Clip c; if(!c.open(data,size)) return false;
    const int i=danceCount; clips[i]=new Clip(std::move(c)); std::snprintf(clipNames[i],sizeof(clipNames[i]),"%s",name);
    dances[i]={clipNames[i],nullptr,clips[i]->bpm,clips[i]->beats,nearestTune(clips[i]->bpm+float(i%5)*4.f),0,clips[i]};
    ++danceCount;
    return true;
}
// Worm, Breaker, Headspin, Backflip and recordings near the floor need the legs themselves.
inline bool wholeBody(int d) { return (d>=17 && d<=20) || (dances[d].clip && dances[d].clip->floor); }
} // namespace em
