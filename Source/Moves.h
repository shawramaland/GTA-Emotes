#pragma once
// Dances from recordings of real people, one file for each: `Name.dance`.
//   "EMD1", then little-endian
//   u16 keys, u16 beats, f32 beats a minute as recorded, f32 seconds
//   keys x 65 i16, each /8192 (lengths in legs, turns as quaternions w x y z)
// A key: hips 3, pelvis 4, chest 4, head 4; for each side (right, left)
//   hand 3, elbow 3, palm 3, fingers 3, plant 1, floor 2, ankle 3, sole 4, knee 3
#include "Body.h"
#include <vector>

namespace em {
inline Turn fromQuaternion(const float* q) {
    const float n=std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]),k=n>1e-5f?1.f/n:0.f,w=n>1e-5f?q[0]*k:1.f,x=q[1]*k,y=q[2]*k,z=q[3]*k;
    return {{1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)},{2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)},{2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)}};
}
struct Clip {
    static constexpr int numbers=65;
    int keys=0,beats=0; float bpm=120,seconds=0; bool floor=false;    // hands down, squatting or upside down
    std::vector<std::int16_t> data;
    bool open(const std::uint8_t* p,std::size_t size) {
        if(size<16 || std::memcmp(p,"EMD1",4)) return false;
        const auto u16=[&](std::size_t i) { return int(p[i])|int(p[i+1])<<8; };
        keys=u16(4); beats=u16(6); std::memcpy(&bpm,p+8,4); std::memcpy(&seconds,p+12,4);
        if(keys<4 || keys>4000 || beats<1 || beats>256 || !(bpm>=30.f && bpm<=300.f) || !(seconds>=.4f && seconds<=120.f) || size!=16u+std::size_t(keys)*numbers*2) { keys=0; return false; }
        data.resize(std::size_t(keys)*numbers);
        for(std::size_t i=0;i<data.size();++i) data[i]=std::int16_t(u16(16+i*2));
        for(int i=0;i<keys;++i) { const std::int16_t* k=&data[std::size_t(i)*numbers]; floor|=k[2]<-.30f*8192 || k[27]>4096 || k[52]>4096; }
        return true;
    }
    Pose at(float beat) const {
        float t=std::fmod(beat/float(beats),1.f); if(t<0) t+=1.f;
        t*=float(keys); const int a=std::min(int(t),keys-1),c=(a+1)%keys; const float w=t-float(a);
        const std::int16_t *u=&data[std::size_t(a)*numbers],*v=&data[std::size_t(c)*numbers];
        float k[numbers]; for(int i=0;i<numbers;++i) k[i]=(float(u[i])*(1-w)+float(v[i])*w)/8192.f;
        // Quaternions that lie on opposite sides mean the same turn.
        for(int q:{3,7,11,33,58}) {
            float d=0; for(int i=0;i<4;++i) d+=float(u[q+i])*float(v[q+i]);
            if(d<0) for(int i=0;i<4;++i) k[q+i]=(float(u[q+i])*(1-w)-float(v[q+i])*w)/8192.f;
        }
        Pose p; p.real=true;
        const auto vec=[&](int i) { return Vec{k[i],k[i+1],k[i+2]}; };
        p.hips=vec(0);
        for(int i=0;i<3;++i) p.body[i]=fromQuaternion(k+3+i*4);
        for(int s=0;s<2;++s) {
            const int o=15+s*25;
            Arm& m=p.arm[s]; m.hand=vec(o); m.elbow=vec(o+3); m.palm=vec(o+6); m.fingers=vec(o+9); m.plant=std::clamp(k[o+12],0.f,1.f); m.floor={k[o+13],k[o+14],0};
            m.curl=.35f*(1-m.plant); m.shrug=0;
            Foot& f=p.foot[s]; f.at=vec(o+15); f.sole=fromQuaternion(k+o+18); f.toward=vec(o+22);
        }
        return p;
    }
};
} // namespace em
