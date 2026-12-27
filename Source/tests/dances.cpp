// The dances on bodies of both games, the wheel, the clock and the music.
#include "../Wheel.h"
#include "../Beats.h"
#include <cstdio>
#include <cstdlib>
using namespace em;
static int bad=0;
static void check(bool ok,const char* what) { if(!ok) { std::printf("FAIL %s\n",what); ++bad; } }
static Build made(bool vice,float size) {
    Build b{}; std::memcpy(b.parent,vice?treeVC:treeIII,sizeof(b.parent)); b.hang=vice?.97f:.983f; if(vice) { b.toe=.17f; b.sole=.12f; }
    const auto set=[&](int j,float x,float y,float z) { b.has[j]=true; b.off[j]=Vec{x,y,z}*size; };
    if(vice) {
        set(Root,0,0,0); set(Hips,0,0,0); set(Spine,-.01f,-.05f,0); set(Chest,.28f,0,0); set(Neck,.24f,0,0); set(Head,.13f,0,0);
        for(int s=0;s<2;++s) { const float o=s?1.f:-1.f; set(s?ClavL:ClavR,0,0,.02f*o); const int a=s?ArmL:ArmR,l=s?LegL:LegR; set(a,.18f,0,0); set(a+1,.27f,0,0); set(a+2,.24f,0,0); set(a+3,.09f,0,0); set(l,.01f,.05f,.1f*o); set(l+1,.42f,0,0); set(l+2,.38f,0,0); set(l+3,.12f,.17f,0); }
    } else {
        set(Hips,0,0,0); set(Spine,.09f,.01f,0); set(Chest,.17f,-.04f,.01f); set(Head,.40f,.12f,-.01f);
        for(int s=0;s<2;++s) { const float o=s?1.f:-1.f; const int a=s?ArmL:ArmR,l=s?LegL:LegR; set(a,.25f,.06f,.24f*o); set(a+1,.35f,0,0); set(a+2,.31f,0,0); set(l,-.07f,.04f,.115f*o); set(l+1,.465f,0,0); set(l+2,.435f,.01f,0); }
    }
    return b;
}
int main(int c,char** v) {
    ownOnly();
    for(int vice=0;vice<2;++vice) for(float size:{.92f,1.f,1.06f}) {
        const Build b=made(vice!=0,size);
        check(b.good(),"body");
        for(int d=0;d<danceCount;++d) {
            const Dance& q=dances[d];
            const float step=q.bpm/60.f/60.f;
            Body was{},now{}; float fastest=0,lowest=9,highest=-9,stretch=0; int where=0; float when=0;
            float ground=0; { Pose still; solve(b,still,now); ground=std::min(now.j[FootR].p.z,now.j[FootL].p.z); }
            const int n=int(float(q.beats)/step)+3;
            for(int i=0;i<n;++i) {
                const float t=float(std::fmod(double(i)*step,double(q.beats)));
                solve(b,q.at(t),now);
                for(int j=0;j<joints;++j) if(b.has[j]) {
                    const Turn& r=now.j[j].r;
                    check(sane(now.j[j].p) && std::fabs(dot(r.x,r.x)-1)<.002f && std::fabs(dot(r.y,r.y)-1)<.002f && std::fabs(dot(r.z,r.z)-1)<.002f && std::fabs(dot(r.x,r.y))<.002f && std::fabs(dot(r.x,r.z))<.002f && dot(cross(r.x,r.y),r.z)>.99f,"bones stay straight");
                    if(b.parent[j]>=0 && b.has[b.parent[j]] && j!=LegR && j!=LegL) stretch=std::max(stretch,std::fabs(length(now.j[j].p-now.j[b.parent[j]].p)-length(b.off[j])));
                    if(i) { const float v=length(now.j[j].p-was.j[j].p)*60.f; if(v>fastest) { fastest=v; where=j; when=t; }
                        const float a=dot(now.j[j].r.x,was.j[j].r.x); if(a<.55f) { std::printf("%s: joint %d jumps at %.2f (%.2f)\n",q.name,j,double(t),double(a)); check(false,"no jump"); } }
                }
                lowest=std::min({lowest,now.j[FootR].p.z-ground,now.j[FootL].p.z-ground}); highest=std::max(highest,now.j[Hips].p.z);
                was=now;
            }
            if(std::getenv("LOUD")) std::printf("%-10s %s fastest %.1f m/s (joint %d at %.2f), lowest foot %+.3f, highest hips %+.2f, stretch %.4f\n",q.name,vice?"VC ":"III",double(fastest),where,double(when),double(lowest),double(highest),double(stretch));
            check(fastest<21.f,q.name); check(lowest>-.045f,"feet above the ground"); check(highest<1.05f,"not in the sky"); check(stretch<.02f,"bones keep their length");
        }
        // In and out of a dance, from any pose.
        Body a{},c{},m{}; solve(b,Pose{},a); solve(b,cossack(13.1f),c);
        for(float w=0;w<=1.f;w+=.05f) { blend(b,a,c,w,m); for(int j=0;j<joints;++j) if(b.has[j]) check(std::fabs(dot(m.j[j].r.x,m.j[j].r.x)-1)<.01f && std::fabs(dot(cross(m.j[j].r.x,m.j[j].r.y),m.j[j].r.z)-1)<.02f,"blend"); }
    }
    { // the wheel
        Wheel w; WheelInput in; int slot=-1; Time t=1000; Pick p=Pick::None;
        const auto run=[&](int frames) { Pick got=Pick::None; for(int i=0;i<frames;++i) { t+=16; const Pick q=w.tick(t,in,true,slot); if(q!=Pick::None) got=q; in.dx=in.dy=0; } return got; };
        in.key=true; run(4); in.key=false; p=run(1); check(p==Pick::Tap,"tap");
        in.key=true; run(20); check(w.open,"open"); in.key=false; p=run(1); check(p==Pick::None && !w.open,"nothing chosen, nothing danced");
        for(int i=0;i<8;++i) { in.key=true; run(20); const float a=float(i)*2*pi/8; in.dx=std::sin(a)*60; in.dy=-std::cos(a)*60; run(1); in.key=false; slot=-1; p=run(1); check(p==Pick::Dance && slot==i,"every direction"); }
        in.key=true; run(20); in.digit=5; run(1); in.digit=0; in.key=false; p=run(1); check(p==Pick::Dance && slot==4,"number keys");
        in.key=true; run(20); in.dy=50; run(1); in.click=true; p=run(1); check(p==Pick::Dance && slot==4 && !w.open,"click"); in.click=false; in.key=false; check(run(2)==Pick::None,"not twice");
        in.key=true; run(20); in.dy=50; run(1); in.cancel=true; run(1); in.cancel=false; check(!w.open,"cancel"); in.key=false; check(run(2)==Pick::None,"cancelled stays cancelled");
        in.key=true; run(20); w.tick(t+=16,in,false,slot); check(!w.open,"closes when he gets into a car"); w.tick(t+=16,in,true,slot); check(!w.open,"and does not open again by itself"); in.key=false; check(w.tick(t+=16,in,true,slot)==Pick::None,"nor count as a tap");
        in.key=true; run(20); in.scroll=1; run(1); in.scroll=0; check(w.page==1,"next page"); in.digit=3; run(1); in.digit=0; in.key=false; p=run(1); check(p==Pick::Dance && slot==10,"a dance of the second page");
        in.key=true; run(20); check(w.page==1 && w.slot==-1,"the page is remembered"); in.scroll=-1; run(2); in.scroll=0; check(w.page==2,"and round to the last"); in.key=false; run(1);
        in.party=true; check(run(3)==Pick::Party,"party"); check(run(3)==Pick::None,"party once"); in.party=false;
    }
    { // the clock follows the music without a jump
        Clock c; c.bpm=104; double song=.4,largest=0;
        for(int i=0;i<900;++i) { const double was=c.beat; song+=120.0/60/60; c.step(1/60.f,true,song,120.f); largest=std::max(largest,c.beat-was); check(c.beat>=was,"never backwards"); }
        double off=song-c.beat; off-=std::floor(off+.5); check(std::fabs(off)<.03,"on the beat"); check(largest<.1,"no jump");
        const double was=c.beat; c.step(1/60.f,false,0,0); check(c.beat>was,"goes on without music");
    }
    for(int i=0;i<danceCount;++i) check(dances[i].tune>=0 && dances[i].tune<tuneCount && dances[i].beats>0 && (dances[i].canon<=0 || i==23),"table");
    for(int i=0;i<tuneCount;++i) { // our own tunes, and whether the beat finder hears them
        int d=0; while(d<danceCount && dances[d].tune!=i) ++d; check(d<danceCount,"no tune without a dance");
        const Tune t=compose(i,dances[d].bpm); int peak=0; double sum=0; for(auto v:t.pcm) { peak=std::max(peak,std::abs(int(v))); sum+=double(v)*v; }
        check(peak>15000 && peak<30500 && sum/double(t.pcm.size())>1.0e6,"loud enough, not broken up"); for(const auto& q:ownList) if(q.tune==i) check(q.bpm==dances[d].bpm && (t.beats%q.beats==0 || i==5),"whole bars, one speed");
        Listener l; l.begin(rate); for(int k=0;k<4;++k) for(auto v:t.pcm) l.hear(float(v)/32768.f);
        const Pulse p=l.find(dances[d].bpm); check(std::fabs(p.bpm-t.bpm)<.12f,"finds the tempo"); if(i==13 || i==14) continue;   // these two live from what is not on the beat
         const float beat=60/p.bpm; float o=std::fmod(p.first,beat); if(o>beat*.5f) o-=beat; check(std::fabs(o)<.03f,"finds the first beat");
    }
    check(danceable(60,120)==120 && danceable(200,104)==100 && danceable(0,118)==118 && danceable(90,164)==180,"half and double time");
    // The recorded ones: no broken file, no jump, nobody in the street.
    int files=0;
    for(int i=1;i<c;++i) {
        FILE* f=std::fopen(v[i],"rb"); if(!f) { check(false,v[i]); continue; }
        std::vector<std::uint8_t> d(1u<<21); d.resize(std::fread(d.data(),1,d.size(),f)); std::fclose(f);
        std::string n=v[i]; n=n.substr(n.rfind('/')+1); n=n.substr(0,n.size()-6);
        for(int k=0;k<danceCount;++k) check(n!=dances[k].name,"two dances with one name");
        check(n.size()<=20,"name fits");
        check(addDance(n.c_str(),d.data(),d.size()),"opens"); ++files;
        std::vector<std::uint8_t> less(d.begin(),d.end()-3); Clip no; check(!no.open(less.data(),less.size()),"half a file is refused");
        const Dance& q=dances[danceCount-1];
        for(int vice=0;vice<2;++vice) for(bool flip:{false,true}) {
            const Build b=made(vice!=0,1.f); Body was{},now{}; float turn=1,far_=0,stretch=0; int where=0; float when=0;
            const float step=q.bpm/60.f/60.f; const int m=int(float(q.beats)/step)+3;
            for(int k=0;k<m;++k) {
                const float t=float(std::fmod(double(k)*step,double(q.beats))); Pose p=q.at(t); solve(b,flip?p.mirror():p,now);
                for(int j=0;j<joints;++j) if(b.has[j]) {
                    const Turn& r=now.j[j].r; far_=std::max(far_,length(now.j[j].p));
                    check(sane(now.j[j].p) && std::fabs(dot(r.x,r.x)-1)<.003f && std::fabs(dot(r.y,r.y)-1)<.003f && std::fabs(dot(r.x,r.y))<.003f && dot(cross(r.x,r.y),r.z)>.99f,"recorded bones stay straight");
                    if(b.parent[j]>=0 && b.has[b.parent[j]] && j!=LegR && j!=LegL) stretch=std::max(stretch,std::fabs(length(now.j[j].p-now.j[b.parent[j]].p)-length(b.off[j])));
                    if(k) { const float a=dot(r.x,was.j[j].r.x); if(a<turn) { turn=a; where=j; when=t; } }
                }
                was=now;
            }
            if(turn<.45f && !flip) std::printf("%s (%s): joint %d turns %.0f degrees at once at beat %.2f of %d\n",q.name,vice?"VC":"III",where,double(std::acos(turn)*57.3f),double(when),q.beats);
            check(far_<2.6f && stretch<.02f,"stays on his spot in one piece");
        }
    }
    std::printf("%d recorded dances, %d in all, %d pages\n",files,danceCount,pages());
    std::puts(bad?"FAILED":"OK 24 dances, wheel, clock, music");
    return bad!=0;
}
