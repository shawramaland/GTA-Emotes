#pragma once
// The mod's own music, made of numbers while the game runs. Nothing recorded,
// nothing borrowed. Every tune is a loop with a whole number of bars.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace em {
constexpr int rate=32000;
struct Synth {
    std::vector<float> mix;
    float beat=0;                   // samples in one beat
    unsigned seed=0x2545F491u;
    float noise() { seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return float(int(seed&0xFFFF)-32768)/32768.f; }
    static float hertz(float note) { return 440.f*std::pow(2.f,(note-69.f)/12.f); }
    void add(int at,float v) {      // whatever rings past the end belongs to the beginning
        if(mix.empty()) return;
        mix[std::size_t(at)%mix.size()]+=v;
    }
    int start(float at) const { return int(at*beat+.5f); }
    void kick(float at,float v=1.f,float low=48.f,float len=.30f) {
        const int s=start(at),n=int(len*rate);
        float p=0;
        for(int i=0;i<n;++i) {
            const float t=float(i)/rate;
            p+=(low+150.f*std::exp(-t*42.f))/rate;
            add(s+i,v*.95f*std::sin(6.2831853f*p)*std::exp(-t*11.f)*std::min(1.f,float(n-i)/300.f)+(i<90?v*.18f*noise():0.f));
        }
    }
    void snare(float at,float v=1.f) {
        const int s=start(at),n=int(.20f*rate);
        float last=0;
        for(int i=0;i<n;++i) {
            const float t=float(i)/rate,x=noise(),high=x-last*.55f; last=x;
            add(s+i,v*(.34f*high*std::exp(-t*21.f)+.42f*std::sin(6.2831853f*185.f*t)*std::exp(-t*30.f)));
        }
    }
    void clap(float at,float v=1.f) {
        const int s=start(at),n=int(.22f*rate);
        float a=0,b=0;
        for(int i=0;i<n;++i) {
            const float t=float(i)/rate,x=noise();
            a+=.42f*(x-a); b+=.10f*(a-b);
            float e=std::exp(-t*24.f)*.7f;
            for(float k:{0.f,.011f,.022f}) if(t>=k) e=std::max(e,std::exp(-(t-k)*190.f));
            add(s+i,v*.85f*(a-b)*e);
        }
    }
    void hat(float at,float v=1.f,bool open=false) {
        const int s=start(at),n=int((open?.17f:.05f)*rate);
        float last=0,older=0;
        for(int i=0;i<n;++i) {
            const float x=noise(),h=x-2*last+older; older=last; last=x;
            add(s+i,v*.055f*h*std::exp(-float(i)/rate*(open?17.f:75.f)));
        }
    }
    void bell(float at,float v=1.f) {   // cowbell
        const int s=start(at),n=int(.16f*rate);
        for(int i=0;i<n;++i) {
            const float t=float(i)/rate;
            const float x=(std::fmod(t*562.f,1.f)<.5f?1.f:-1.f)+(std::fmod(t*845.f,1.f)<.5f?1.f:-1.f);
            add(s+i,v*.09f*x*std::exp(-t*26.f));
        }
    }
    void tom(float at,float v,float hz) {
        const int s=start(at),n=int(.34f*rate);
        float p=0;
        for(int i=0;i<n;++i) { const float t=float(i)/rate; p+=hz*(1.f+.5f*std::exp(-t*26.f))/rate; add(s+i,v*(.55f*std::sin(6.2831853f*p)+(i<160?.12f*noise():0.f))*std::exp(-t*9.5f)*std::min(1.f,float(n-i)/300.f)); }
    }
    void stick(float at,float v=1.f) {                      // claves
        const int s=start(at),n=int(.05f*rate);
        for(int i=0;i<n;++i) { const float t=float(i)/rate; add(s+i,v*.30f*std::sin(6.2831853f*2480.f*t)*std::exp(-t*95.f)); }
    }
    enum Voice { Bass,Slap,Pluck,Organ,Brass,Reed,Beep,Fuzz };
    void tone(Voice kind,float note,float at,float len,float v=1.f,float slide=0) {
        const int s=start(at),hold=int(len*beat),tail=int((kind==Pluck?.25f:.05f)*rate),n=hold+tail;
        const float f0=hertz(note);
        float p=0,low=0,low2=0;
        for(int i=0;i<n;++i) {
            const float t=float(i)/rate,f=f0*(slide!=0.f?std::pow(2.f,slide*std::min(1.f,float(i)/float(std::max(1,hold)))/12.f):1.f);
            p+=f/rate; p-=std::floor(p);
            const float w=6.2831853f*p,saw=2.f*p-1.f,box=p<.5f?1.f:-1.f;
            const float out=i>hold?std::max(0.f,1.f-float(i-hold)/float(tail)):1.f,in=std::min(1.f,float(i)/60.f);
            float x=0,cut=.2f;
            switch(kind) {
                case Bass: x=.7f*saw+.5f*std::sin(w); cut=.05f+.10f*std::exp(-t*9.f); x*=.62f*std::exp(-t*1.6f); break;
                case Slap: x=.8f*box*.6f+.6f*std::sin(w); cut=.05f+.42f*std::exp(-t*24.f); x*=.60f*std::exp(-t*4.f); break;
                case Pluck: x=saw+.4f*std::sin(2*w); cut=.10f+.55f*std::exp(-t*13.f); x*=.34f*std::exp(-t*6.5f); break;
                case Organ: x=std::sin(w)+.55f*std::sin(2*w)+.30f*std::sin(3*w)+.16f*std::sin(4*w); cut=.8f; x*=.13f; break;
                case Brass: x=saw+.7f*(2.f*std::fmod(p*1.006f+.3f,1.f)-1.f); cut=.12f+.30f*std::min(1.f,t*18.f)*std::exp(-t*2.2f); x*=.20f; break;
                case Reed: x=box*.55f+.45f*saw+.12f*std::sin(w*.5f); cut=.30f; x*=.17f*(1.f+.16f*std::sin(6.2831853f*5.6f*t)); break;
                case Fuzz: x=std::tanh(3.4f*(saw+.8f*(2.f*std::fmod(p*1.5f,1.f)-1.f)+.5f*(2.f*std::fmod(p*2.003f,1.f)-1.f))); cut=.16f; x*=.25f*std::exp(-t*.9f); break;
                case Beep: x=(p<.28f?1.f:-1.f); cut=.45f; x*=.12f*std::exp(-t*3.f); break;
            }
            low+=cut*(x-low); low2+=std::min(1.f,cut*1.8f)*(low-low2);
            add(s+i,v*low2*in*out);
        }
    }
    void chord(Voice kind,int root,bool minor,float at,float len,float v=1.f,int seventh=0) {
        tone(kind,float(root),at,len,v); tone(kind,float(root+(minor?3:4)),at,len,v*.9f); tone(kind,float(root+7),at,len,v*.9f);
        if(seventh) tone(kind,float(root+seventh),at,len,v*.75f);
    }
    // One figure per eighth: '.' rest, '-' goes on, letters a.. are steps above `base`.
    void line(Voice kind,const char* s,int base,float at,float step=.5f,float v=1.f,float gate=.9f) {
        for(int i=0;s[i];++i) {
            if(s[i]<'a' || s[i]>'z') continue;
            int n=1; while(s[i+n]=='-') ++n;
            tone(kind,float(base+s[i]-'a'),at+float(i)*step,float(n)*step*gate,v);
        }
    }
    std::vector<std::int16_t> finish() {
        // A little room, then as loud as it goes without breaking up.
        const int d=int(beat*.75f);
        std::vector<float> dry=mix;
        const std::size_t n=mix.size();
        for(int k=1;k<=3;++k) for(std::size_t i=0;i<n;++i) mix[(i+std::size_t(d*k))%n]+=dry[i]*.10f/float(k);
        std::vector<std::int16_t> out(n);
        for(std::size_t i=0;i<n;++i) out[i]=std::int16_t(std::lround(30000.f*std::tanh(mix[i]*.95f)));
        return out;
    }
    void begin(float bpm,int beats) {
        beat=60.f*rate/bpm;
        mix.assign(std::size_t(std::lround(beat*float(beats))),0.f);
        beat=float(mix.size())/float(beats);          // the loop closes exactly
    }
};
struct Tune { std::vector<std::int16_t> pcm; float bpm=120; int beats=0; };

constexpr int tuneCount=17;
inline Tune compose(int which,float bpm) {
    Synth s; int beats=32;
    if(which==5) beats=48;
    if(which==13 || which==11 || which==10) beats=64;
    s.begin(bpm,beats);
    const auto every=[&](float from,float step,auto f) { for(float b=from;b<float(beats)-.01f;b+=step) f(b); };
    switch(which) {
        case 0: {                   // a street corner funk in E minor
            every(0,4,[&](float b) { s.kick(b); s.kick(b+1.5f,.7f); s.kick(b+2.5f,.85f); });
            every(1,2,[&](float b) { s.snare(b,.9f); s.clap(b,.5f); });
            every(0,.5f,[&](float b) { s.hat(b,std::fmod(b,1.f)<.1f?.7f:1.f,std::fmod(b,4.f)>3.4f); });
            const char* low[]={"a.am.hk.","a.amkh..","f.fr.mp.","h.ht.olj"};
            for(int i=0;i<8;++i) s.line(Synth::Slap,low[(i/2)*2%4+(i&1)],40-(((i/2)&1)?12:0),float(i*4),.5f,1.05f,.75f);
            for(int i=0;i<8;++i) for(float o:{.5f,1.75f,3.25f}) {
                const bool two=i&2;
                s.chord(Synth::Organ,two?(i&1?59:57):64,!two,float(i*4)+o,.22f,1.25f,10);
            }
            s.line(Synth::Brass,"........m.pmk.h.........k.mkh.f.",64,8,.5f,.8f,.7f);
            s.line(Synth::Brass,"m.pm..t.r.pm....r.pmk.m.h-------",64,16,.5f,.8f,.7f);
            break; }
        case 1: {                   // machines in A minor
            every(0,4,[&](float b) { s.kick(b,1.1f,42,.42f); s.kick(b+.75f,.8f,42,.3f); s.kick(b+2.5f,1.f,42,.42f); });
            every(1,2,[&](float b) { s.snare(b,.75f); s.clap(b,.8f); });
            every(0,.25f,[&](float b) { const int k=int(b*4+.1f)%8; if(k!=3 && k!=6) s.hat(b,k%2?.45f:.8f); });
            every(0,4,[&](float b) { s.bell(b+.5f,.8f); s.bell(b+1.25f,.7f); s.bell(b+3.f,.8f); s.bell(b+3.75f,.6f); });
            const int root[]={45,45,41,43};
            for(int i=0;i<8;++i) {
                const int r=root[i%4];
                for(float o:{0.f,.75f,1.5f,2.5f,3.25f}) s.tone(Synth::Bass,float(r-12+(o==1.5f?12:0)),float(i*4)+o,.45f,1.15f);
                const int steps[]={0,7,12,15,12,7,15,19}; const int major[]={0,7,12,16,12,7,16,19};
                for(int k=0;k<16;++k) s.tone(Synth::Beep,float(r+12+(i%4>1?major:steps)[k%8]),float(i*4)+float(k)*.25f,.16f,(k%4?.75f:1.f));
            }
            s.line(Synth::Beep,"m...m.p.t-..r.p.m...m.p.w-..t.r.",57,16,.5f,1.5f,.6f);
            break; }
        case 2: {                   // warm night, D minor
            every(0,1,[&](float b) { s.kick(b,.95f); });
            every(0,2,[&](float b) { s.snare(b+.75f,.65f); s.snare(b+1.5f,.7f); });
            every(0,.5f,[&](float b) { s.hat(b+.25f,.55f); s.hat(b,.35f); });
            const int root[]={50,48,46,45}; const bool minor[]={true,false,false,false};
            for(int i=0;i<8;++i) {
                const int r=root[i%4];
                for(float o:{0.f,.75f,1.5f,2.f,2.75f,3.5f}) s.tone(Synth::Bass,float(r-12+(o==1.5f || o==3.5f?7:0)),float(i*4)+o,.4f,1.1f);
                for(float o:{0.f,.75f,1.5f,2.f,2.75f,3.5f}) s.chord(Synth::Pluck,r+12,minor[i%4],float(i*4)+o,.3f,.55f);
            }
            s.line(Synth::Pluck,"i-ki.fi-k-mk.h..f-hf.df-e---....",69,0,.5f,1.7f);
            s.line(Synth::Pluck,"i-ki.fi-k-mk.p..m-ki.fi-e---....",69,16,.5f,1.7f);
            break; }
        case 3: {                   // four on the floor in A minor
            every(0,1,[&](float b) { s.kick(b); s.hat(b+.5f,1.f,true); });
            every(1,2,[&](float b) { s.snare(b,.55f); s.clap(b,.75f); });
            every(0,.25f,[&](float b) { s.hat(b,.4f); });
            const int root[]={45,50,43,48,41,50,40,40}; const bool minor[]={true,true,false,false,false,true,false,false};
            for(int i=0;i<8;++i) {
                const int r=root[i];
                for(int k=0;k<8;++k) s.tone(Synth::Bass,float(r-12+(k&1?12:0)),float(i*4)+float(k)*.5f,.36f,1.05f);
                s.chord(Synth::Organ,r+24,minor[i],float(i*4),3.6f,.55f,i>5?10:0);
                for(float o:{.5f,1.25f,2.5f,3.25f}) s.chord(Synth::Pluck,r+12,minor[i],float(i*4)+o,.2f,.6f);
            }
            s.line(Synth::Brass,"m---..kmp---....o---..mok---....",57,0,.5f,1.f);
            s.line(Synth::Brass,"i---..mpr---....r.p.o.m.l-------",57,16,.5f,1.f);
            break; }
        case 4: {                   // hands up, D minor
            every(0,1,[&](float b) { s.kick(b,1.1f); s.hat(b+.5f,.9f,true); });
            every(1,2,[&](float b) { s.clap(b,1.f); });
            const int root[]={50,46,53,48}; const bool minor[]={true,false,false,false};
            for(int i=0;i<8;++i) {
                const int r=root[i%4]-(root[i%4]>50?12:0);
                for(int k=0;k<4;++k) { s.tone(Synth::Bass,float(r-12),float(i*4+k)+.5f,.32f,1.2f); s.tone(Synth::Bass,float(r-12),float(i*4+k)+.75f,.2f,.9f); }
                for(float o:{0.f,.75f,1.5f,2.5f,3.f}) s.chord(Synth::Brass,root[i%4]+(root[i%4]>50?0:12),minor[i%4],float(i*4)+o,.36f,.62f);
            }
            s.line(Synth::Brass,"m.mt.rp.m.mp.rk.",62,16,.5f,.95f,.7f); s.line(Synth::Brass,"m.mt.rp.w-tr.pr.",62,24,.5f,.95f,.7f);
            for(int k=0;k<16;++k) s.snare(28.f+float(k)*.25f,.12f+.035f*float(k));
            break; }
        case 5: {                   // twelve bars in A, quick
            const int root[]={45,45,45,45,50,50,45,45,52,50,45,52};
            for(int i=0;i<12;++i) {
                const int r=root[i]-(root[i]>50?12:0); const float b=float(i*4);
                const int walk[]={0,4,7,9,10,9,7,4};
                for(int k=0;k<4;++k) { s.tone(Synth::Bass,float(r-(r>44?12:0)+walk[(k+(i&1)*4)%8]),b+float(k),.85f,1.15f); }
                for(int k=0;k<4;++k) { s.hat(b+float(k),.8f); s.hat(b+float(k)+.67f,.5f); }
                s.kick(b,.95f); s.kick(b+2.f,.9f); s.snare(b+1.f,.85f); s.snare(b+3.f,.9f); s.clap(b+3.f,.3f);
                for(float o:{0.f,1.67f,3.f}) s.chord(Synth::Organ,r+12+(r<42?12:0),false,b+o,.3f,1.1f,10);
                // Piano on top: the shuffle.
                for(int k=0;k<2;++k) { const int q=r+24-(r>47?12:0); s.tone(Synth::Pluck,float(q+7),b+float(k*2)+.67f,.25f,1.1f); s.tone(Synth::Pluck,float(q+9),b+float(k*2)+1.f,.4f,1.2f); s.tone(Synth::Pluck,float(q+10),b+float(k*2)+1.67f,.25f,1.1f); }
            }
            const auto riff=[&](float b,int up,int then) { const struct { float at,len; int n; } k[]={{0,.6f,0},{.67f,.3f,3},{1,.6f,4},{2,.6f,7},{2.67f,.3f,4},{3,.6f,0},{4,.6f,9},{4.67f,.3f,7},{5,1.4f,4}};
                for(const auto& q:k) s.tone(Synth::Reed,float(69+(q.at<4?up:then)+q.n),b+q.at,q.len,1.35f); };
            riff(0,0,0); riff(8,0,0); riff(16,5,5); riff(24,0,0); riff(32,-5,-7); riff(40,0,-5);
            break; }
        case 6: {                   // the farm, F major, on two legs
            const int root[]={41,41,36,36,36,36,41,41};
            for(int i=0;i<8;++i) for(int h=0;h<2;++h) {
                const float b=float(i*4+h*2); const int r=root[i]+(h?(root[i]==36?7:-5):0),c=root[i]+24;
                s.tone(Synth::Bass,float(r),b,.55f,1.35f); s.kick(b,.75f,60,.2f);
                s.chord(Synth::Reed,c-(c>62?12:0),false,b+1.f,.28f,.75f,root[i]==36?10:0); s.snare(b+1.f,.5f); s.hat(b+1.5f,.5f); s.hat(b+.5f,.5f);
            }
            s.line(Synth::Reed,"a.a.e.e.h.h.e-..f.f.h.h.l.h.f-..",65,0,.5f,1.4f,.55f);
            s.line(Synth::Reed,"f.f.h.l.o.l.h-..h.h.m.m.j.l.m...",65,16,.5f,1.4f,.55f);
            // The chicken itself.
            for(float b:{7.f,15.f,23.f}) { s.tone(Synth::Beep,84,b,.10f,1.7f,5); s.tone(Synth::Beep,84,b+.25f,.10f,1.7f,5); s.tone(Synth::Beep,86,b+.5f,.38f,2.f,-9); }
            for(float b:{30.5f,30.75f,31.f}) s.clap(b,.8f);
            break; }
        case 8: {                   // warehouse, C minor
            every(0,1,[&](float b) { s.kick(b,1.05f); s.hat(b+.5f,1.f,true); }); every(1,2,[&](float b) { s.clap(b,.95f); s.snare(b,.35f); });
            every(0,.25f,[&](float b) { s.hat(b,.45f); }); every(0,4,[&](float b) { s.bell(b+.75f,.5f); s.bell(b+2.25f,.5f); s.bell(b+3.5f,.6f); });
            const int root[]={48,48,44,46};
            for(int i=0;i<8;++i) {
                const int r=root[i%4]; const bool minor=i%4<2;
                for(float o:{0.f,.5f,1.25f,1.75f,2.5f,3.f,3.75f}) s.tone(Synth::Slap,float(r-12+(o==1.25f||o==3.f?12:0)),float(i*4)+o,.3f,1.15f);
                for(float o:{.5f,1.f,2.25f,3.25f}) s.chord(Synth::Organ,r+12,minor,float(i*4)+o,.22f,1.3f,10);
            }
            s.line(Synth::Reed,"m..p..m.t.r.p...m..p..r.k-------",60,16,.5f,1.2f,.6f);
            break; }
        case 9: {                   // garage band, E
            every(0,2,[&](float b) { s.kick(b,1.05f); s.kick(b+.5f,.7f); s.snare(b+1.f,1.2f); s.kick(b+1.5f,.6f); });
            every(0,.5f,[&](float b) { s.hat(b,1.1f,std::fmod(b,16.f)<.1f); });
            const char* riff="a.aad-c-a.aaf-d-"; // chugging on the low string
            for(int i=0;i<4;++i) { s.line(Synth::Fuzz,i==3?"a.aad-c-f-f-h---":riff,40,float(i*4),.5f,1.f,.85f); s.line(Synth::Bass,i==3?"a.aad-c-f-f-h---":riff,28,float(i*4),.5f,1.2f,.85f); }
            for(int i=0;i<4;++i) { const int r=(int[]){45,43,40,40}[i]; for(int k=0;k<8;++k) { s.tone(Synth::Fuzz,float(r),16.f+float(i*4)+float(k)*.5f,.42f,.95f); s.tone(Synth::Bass,float(r-12),16.f+float(i*4)+float(k)*.5f,.42f,1.1f); } }
            s.line(Synth::Fuzz,"m-pmr-pmk-hfh---m-prt-rpm-------",64,16,.5f,.75f,.95f);
            for(int k=0;k<8;++k) s.tom(30.f+float(k)*.25f,.9f,k<3?190.f:k<6?140.f:100.f);
            break; }
        case 10: {                  // Jacques Offenbach, 1858: the galop from Orpheus. Nobody owns it any more.
            const char* part[]={"a---cfec","h-h-hjef","c-c-cfec","amljhfec"}; const int root[]={48,48,43,48}; const bool seven[]={false,false,true,false};
            for(int i=0;i<16;++i) {
                const float b=float(i*4); const int k=i%4,r=root[k]; const bool loud=i>=8;
                s.line(loud?Synth::Brass:Synth::Reed,i==15?"ahcea---":part[k],loud?72:72,b,.5f,loud?1.25f:1.35f,.72f); if(loud) s.line(Synth::Reed,i==15?"ahcea---":part[k],84,b,.5f,.7f,.6f);
                for(int q=0;q<4;++q) { s.tone(Synth::Bass,float(r-(q&1?5:0)),b+float(q),.4f,1.25f); s.kick(b+float(q),.75f,58,.18f); s.chord(Synth::Reed,r+12,false,b+float(q)+.5f,.2f,.62f,seven[k]?10:0); s.snare(b+float(q)+.5f,.45f); }
                if(k==0) s.hat(b,1.6f,true);
            }
            break; }
        case 11: {                  // Hava Nagila: an old wordless melody from Sadigura, sung since 1918.
            const char* one[]={"a-a--eba","e-e--hfe","f-f--ihf","e-b-a---"}; const char* two[]={"e-ebb-b.","f-feb---","e-ebb-b.","ebaca---"};
            const int root[]={40,40,45,40}; const bool minor[]={false,false,true,false}; const int root2[]={40,41,40,40};
            for(int i=0;i<16;++i) {
                const float b=float(i*4); const int k=i%4; const bool second=(i/4)==2,last=(i/4)==3; const int r=second?root2[k]:root[k]; const bool m=second?false:minor[k];
                s.line(Synth::Reed,second?two[k]:one[k],64+(last?12:0),b,.5f,1.3f,.85f); if(!second) s.line(Synth::Pluck,one[k],76,b,.5f,i<4?.5f:1.1f,.7f);
                for(int q=0;q<4;++q) {
                    if(!(q&1)) { s.tone(Synth::Bass,float(r-(q?5:0)),b+float(q),.7f,1.35f); s.kick(b+float(q),.95f,52,.24f); }
                    s.chord(Synth::Organ,r+12,m,b+float(q)+.5f,.22f,1.05f); s.clap(b+float(q)+(q&1?0.f:.5f),q&1?.75f:.25f); s.hat(b+float(q)+.5f,.8f);
                }
            }
            break; }
        case 12: {                  // three in the morning, F minor
            every(0,1,[&](float b) { s.kick(b,1.25f,50,.34f); s.hat(b+.5f,1.1f,true); }); every(0,.25f,[&](float b) { s.hat(b,.35f); }); every(1,2,[&](float b) { s.clap(b,.8f); });
            const int root[]={41,41,37,39};
            for(int i=0;i<8;++i) for(int k=0;k<16;++k) if(k%4) s.tone(Synth::Bass,float(root[i%4]-(root[i%4]>40?12:0)+(k%4==2?12:0)),float(i*4)+float(k)*.25f,.2f,1.15f);
            const int arp[]={0,7,12,15,19,15,12,7}; const int bright[]={0,7,12,16,19,16,12,7};
            for(int i=4;i<8;++i) for(int k=0;k<16;++k) s.tone(Synth::Beep,float(root[i%4]+24+(i%4<2?arp:bright)[k%8]),float(i*4)+float(k)*.25f,.17f,1.15f);
            s.line(Synth::Brass,"m..m..p.m..m..k.i..i..m.k..k..o.",53,0,.5f,1.f,.7f); s.line(Synth::Brass,"m..m..p.m..m..k.i..i..m.k..k..o.",65,16,.5f,.75f,.7f);
            for(int k=0;k<16;++k) s.snare(28.f+float(k)*.25f,.10f+.03f*float(k));
            break; }
        case 13: {                  // Little Havana, A minor, clave two-three
            every(0,8,[&](float b) { for(float o:{1.f,2.f,4.f,5.5f,7.f}) s.stick(b+o,1.f); });
            every(0,1,[&](float b) { s.bell(b,std::fmod(b,2.f)<.1f?.85f:.4f); s.hat(b+.5f,.7f); }); every(0,4,[&](float b) { s.tom(b+3.f,.75f,210); s.tom(b+3.5f,.8f,165); s.kick(b+1.5f,.6f); s.kick(b+3.f,.6f); s.tom(b+1.f,.35f,300); });
            const int root[]={45,50,52,45}; const bool minor[]={true,true,false,true};
            for(int i=0;i<16;++i) {
                const int r=root[i%4]; const float b=float(i*4); const int third=minor[i%4]?3:4;
                s.tone(Synth::Bass,float(r-12+7),b+1.5f,1.3f,1.3f); s.tone(Synth::Bass,float(root[(i+1)%4]-12),b+3.f,1.2f,1.35f);
                const int m[]={0,third,7,12,7,third,12,7}; for(int k=0;k<8;++k) if(k!=0 || i%2==0) { s.tone(Synth::Pluck,float(r+12+m[k]),b+float(k)*.5f,.35f,1.f); s.tone(Synth::Pluck,float(r+24+m[k]),b+float(k)*.5f,.35f,.85f); }
            }
            for(int k:{16,48}) { s.line(Synth::Brass,"m-.m.pr-..p.m...f-.f.im-..k.i...",69,float(k),.5f,.95f,.7f); }
            break; }
        case 14: {                  // cardboard on the pavement, D minor
            every(0,8,[&](float b) { for(float o:{0.f,.5f,2.5f,2.75f,4.f,4.5f,6.25f,6.75f}) s.kick(b+o,1.f); for(float o:{1.f,3.f,5.f,7.f}) s.snare(b+o,1.05f); for(float o:{1.75f,3.75f,5.75f}) s.snare(b+o,.28f); });
            every(0,.25f,[&](float b) { s.hat(b,int(b*4+.1f)%2?.4f:.85f,std::fmod(b,4.f)>2.2f && std::fmod(b,4.f)<2.3f); });
            const int root[]={38,38,43,36};
            for(int i=0;i<8;++i) { const int r=root[i%4]; for(float o:{0.f,.75f,1.5f,2.5f,3.25f}) s.tone(Synth::Slap,float(r-(r>40?12:0)+(o==1.5f?10:o==3.25f?12:0)),float(i*4)+o,.34f,1.25f); s.chord(Synth::Brass,r+24-(r>40?12:0),i%4<3,float(i*4)+.5f,.2f,.7f,10); s.chord(Synth::Brass,r+24-(r>40?12:0),i%4<3,float(i*4)+2.f,.2f,.55f,10); }
            // A record that somebody holds still.
            for(int i=0;i<4;++i) for(float o:{2.5f,2.75f,3.f,3.5f}) s.tone(Synth::Beep,62,float(i*8+4)+o,.2f,1.5f,o==3.f?14.f:-12.f);
            s.line(Synth::Reed,"m.m.p.m.r-..p.k.m.m.p.r.t-------",62,16,.5f,1.1f,.6f);
            break; }
        case 15: {                  // the graveyard shift, B minor
            every(0,4,[&](float b) { s.kick(b,1.f,42,.4f); s.kick(b+2.5f,.7f,42,.4f); s.snare(b+2.f,.7f); }); every(0,1,[&](float b) { s.stick(b+.5f,.35f); s.hat(b,.5f); });
            const int root[]={47,43,40,42}; const bool minor[]={true,false,true,false};
            for(int i=0;i<8;++i) { const int r=root[i%4]; s.tone(Synth::Bass,float(r-12),float(i*4),1.8f,1.3f); s.tone(Synth::Bass,float(r-12),float(i*4)+2.5f,1.2f,1.1f); s.chord(Synth::Organ,r+12,minor[i%4],float(i*4),3.7f,.75f); }
            s.line(Synth::Beep,"a-..d-..h-g-d...i-..h-..d-------",71,0,.5f,1.9f,.8f); s.line(Synth::Beep,"m-l-h-d-i-..g-..h-d-a-d-b-..l-..",71,16,.5f,1.9f,.8f);
            for(float b:{12.f,28.f}) s.tone(Synth::Reed,83,b,3.2f,.55f,-5);         // the wind, or something like it
            break; }
        case 16: {                  // drums and nothing else, almost
            every(0,4,[&](float b) { for(float o:{0.f,.75f,1.5f,2.f,2.75f,3.5f}) s.tom(b+o,1.05f,o==0.f||o==2.f?78.f:112.f); for(float o:{1.f,1.25f,3.f,3.25f}) s.tom(b+o,.75f,185); s.kick(b,1.1f,44,.4f); s.kick(b+2.f,1.f,44,.4f); });
            every(0,.5f,[&](float b) { s.stick(b,std::fmod(b,1.f)>.3f?.35f:.15f); s.hat(b+.25f,.5f); }); every(6,8,[&](float b) { for(int k=0;k<8;++k) s.tom(b+float(k)*.25f,.8f,90.f+18.f*float(k)); });
            for(int i=0;i<4;++i) { s.tone(Synth::Brass,38,float(i*8),1.6f,1.7f); s.tone(Synth::Brass,45,float(i*8),1.6f,1.2f); s.tone(Synth::Brass,41,float(i*8)+4.f,.8f,1.6f,-2); s.tone(Synth::Brass,38,float(i*8)+5.f,.8f,1.6f); }
            s.line(Synth::Reed,"m.m.p-..m.m.k-..m.m.p.r.p.m.....",50,16,.5f,1.5f,.7f);
            break; }
        default: {                  // a village wedding in A minor
            const int root[]={45,45,40,40,50,45,40,45}; const bool minor[]={true,true,false,false,true,true,false,true};
            for(int i=0;i<8;++i) for(int h=0;h<4;++h) {
                const float b=float(i*4+h); const int r=root[i];
                if(!(h&1)) { s.tone(Synth::Bass,float(r-(h?5:0)),b,.6f,1.35f); s.kick(b,.85f,55,.22f); } else s.clap(b,.55f);
                s.chord(Synth::Reed,r+12+(r<45?12:0),minor[i],b+.5f,.22f,.72f,minor[i]?0:10); s.hat(b+.5f,.7f); s.hat(b,.4f);
            }
            // Plucked so fast that it sings.
            const auto strings=[&](const char* q,int base,float at) { for(int i=0;q[i];++i) if(q[i]>='a') { int n=1; while(q[i+n]=='-') ++n; const int hits=n>1?n*2:1;
                for(int k=0;k<hits;++k) s.tone(Synth::Pluck,float(base+q[i]-'a'),at+float(i)*.5f+float(k)*.25f,.2f,k?1.25f:1.75f); } };
            strings("m.hkmk-.p.mpm---",57,0); strings("l.hlol-.r.oll---",57,8);
            strings("r.prtr-.m.kmp---",57,16); strings("r.olo.r-p.olm---",57,24);
            break; }
    }
    Tune t; t.pcm=s.finish(); t.bpm=60.f*rate/s.beat; t.beats=beats;
    return t;
}

// The tempo of any recording, and when its first beat falls. `env` is how much
// louder it got in every hundredth of a second.
struct Pulse { float bpm=0,first=0; };
constexpr int envRate=100;
struct Listener {
    std::vector<float> env; float fast=0,slow=0,last=0,peak=0; double fill=0; int hz=44100; float low=0;
    void begin(int sampleRate) { *this=Listener{}; hz=sampleRate; }
    void hear(float x) {
        low+=(250.f*6.2831853f/float(hz))*(x-low)*.8f;
        const float e=std::fabs(low)*1.6f+std::fabs(x-last)*.6f; last=x;
        fast+=e;
        fill+=envRate;
        if(fill>=hz) {
            fill-=hz;
            const float level=std::log(1.f+fast*envRate/float(hz)*40.f); fast=0;
            env.push_back(std::max(0.f,level-slow)); slow=level;
        }
    }
    Pulse find(float around) const {
        const int n=int(env.size());
        if(n<envRate*4) return {};
        double mean=0; for(float v:env) mean+=v; mean/=n;
        std::vector<float> e(env); for(float& v:e) v-=float(mean);
        const auto match=[&](double lag,int from=1,int to=8) {   // how well it fits itself one, two, four beats later
            double sum=0,all=0;
            for(int k=from;k<=to;k*=2) {
                const double l=lag*k; const int a=int(l); const double f=l-a; if(a+2>=n/2) break;
                double c=0; for(int i=0;i+a+1<n;++i) c+=e[i]*(e[i+a]*(1-f)+e[i+a+1]*f);
                sum+=c/(n-a)*(k==1?1.0:k==2?.9:.8); all+=1;
            }
            return all>0?sum/all:0.0;
        };
        double best=-1e9,bpm=0;
        for(double t=62;t<200;t+=.5) {
            const double octave=std::log2(t/around),v=match(6000.0/t)*std::exp(-octave*octave*.9);
            if(v>best) { best=v; bpm=t; }
        }
        // Then the same over many beats, where a small mistake shows.
        for(const auto& [step,to]:{std::pair<double,int>{.2,8},{.06,16},{.02,32},{.006,64}}) {
            double b=bpm; best=-1e9;
            for(int k=-5;k<=5;++k) { const double v=match(6000.0/(bpm+k*step),2,to); if(v>best) { best=v; b=bpm+k*step; } }
            bpm=b;
        }
        if(!(bpm>50)) return {};
        // The offset that puts the most hits on the beat, from the first half minute.
        const double lag=6000.0/bpm; const int m=std::min(n,envRate*30);
        double top=-1e9,first=0;
        for(double o=0;o<lag;o+=.5) {
            double v=0; for(double p=o;p+1<m;p+=lag) { const int i=int(p); v+=e[i]+.5*(i+1<m?e[i+1]:0)+.5*(i?e[i-1]:0); }
            if(v>top) { top=v; first=o; }
        }
        return {float(bpm),float((first+.5)/envRate)};
    }
};
// The song at the speed people dance to: half or double if that is closer.
inline float danceable(float bpm,float want) {
    if(!(bpm>20.f)) return want;
    while(bpm<want*.70f) bpm*=2.f;
    while(bpm>want*1.42f) bpm*=.5f;
    return bpm;
}
} // namespace em
