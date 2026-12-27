#pragma once
// A whole body from one description of a pose. No game memory in here, so the
// same code moves the people in the game, the little figures in the wheel and
// the models in the test tools.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace em {
struct Vec { float x=0,y=0,z=0; };
inline Vec operator+(Vec a,Vec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec operator-(Vec a,Vec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec operator*(Vec a,float s) { return {a.x*s,a.y*s,a.z*s}; }
inline float dot(Vec a,Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec cross(Vec a,Vec b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline float length(Vec a) { return std::sqrt(dot(a,a)); }
inline Vec normal(Vec a,Vec other={0,0,1}) { const float n=length(a); return n>1e-5f?a*(1.f/n):other; }
inline bool sane(Vec a) { return dot(a,a)<1.0e9f; }
inline float ease(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); }

struct Turn {                       // the three axes of a frame, as columns
    Vec x{1,0,0},y{0,1,0},z{0,0,1};
    Vec operator()(Vec v) const { return x*v.x+y*v.y+z*v.z; }
    Vec back(Vec v) const { return {dot(v,x),dot(v,y),dot(v,z)}; }
    Turn operator*(const Turn& b) const { return {(*this)(b.x),(*this)(b.y),(*this)(b.z)}; }
    // yaw to the left, pitch forwards, roll to the right
    static Turn of(float yaw,float pitch,float roll) {
        const float a=std::cos(yaw),b=std::sin(yaw),c=std::cos(pitch),d=std::sin(pitch),e=std::cos(roll),f=std::sin(roll);
        const Turn w{{a,b,0},{-b,a,0},{0,0,1}},p{{1,0,0},{0,c,-d},{0,d,c}},r{{e,0,-f},{0,1,0},{f,0,e}};
        return w*p*r;
    }
    // x stays exact, y as close as possible to what is asked for
    static Turn along(Vec x,Vec y) {
        Turn t; t.x=normal(x);
        Vec side=y-t.x*dot(y,t.x);
        if(dot(side,side)<1e-6f) side=cross(t.x,std::fabs(t.x.z)<.8f?Vec{0,0,1}:Vec{0,1,0});
        t.y=normal(side); t.z=cross(t.x,t.y);
        return t;
    }
    static Turn mix(const Turn& a,const Turn& b,float t) {
        if(t<=0.f) return a;
        if(t>=1.f) return b;
        // Halves of more than a right angle would shrink to nothing on the way:
        // go through the quarter in between.
        const Vec x=a.x*(1-t)+b.x*t,y=a.y*(1-t)+b.y*t;
        if(dot(x,x)>.05f && length(cross(normal(x),normal(y)))>.2f) return along(x,y);
        const Vec z=a.z*(1-t)+b.z*t;
        const Vec zn=normal(z,b.z);
        return along(cross(y,zn),y);
    }
};

enum Joint { Root,Hips,Spine,Chest,Neck,Head, ClavR,ArmR,ForeR,HandR,FingR, ClavL,ArmL,ForeL,HandL,FingL,
             LegR,CalfR,FootR,ToeR, LegL,CalfL,FootL,ToeL, joints };

// How the bones of one body hang together. `off` is where a bone starts in the
// frame of its parent, the same numbers in every animation.
struct Build {
    int parent[joints];
    bool has[joints]{};
    Vec off[joints]{};
    float hang=.975f;               // height of the hips while standing, in leg lengths
    float toe=.16f,sole=.05f;       // from the ankle to the ball of the foot
    float leg() const { return (length(off[CalfR])+length(off[FootR])+length(off[CalfL])+length(off[FootL]))*.5f; }
    float arm(int s) const { return length(off[s?ForeL:ForeR])+length(off[s?HandL:HandR]); }
    bool good() const {
        for(int j:{Hips,Spine,Chest,Head,ArmR,ForeR,HandR,ArmL,ForeL,HandL,LegR,CalfR,FootR,LegL,CalfL,FootL}) if(!has[j]) return false;
        for(int j=0;j<joints;++j) if(has[j] && !(dot(off[j],off[j])<.8f*.8f)) return false;
        const float l=leg();
        return l>.55f && l<1.3f && arm(0)>.3f && arm(0)<1.f && arm(1)>.3f && arm(1)<1.f;
    }
};
constexpr int treeVC[joints]={-1,Root,Hips,Spine,Chest,Neck, Neck,ClavR,ArmR,ForeR,HandR, Neck,ClavL,ArmL,ForeL,HandL,
                              Spine,LegR,CalfR,FootR, Spine,LegL,CalfL,FootL};
constexpr int treeIII[joints]={-1,-1,Hips,Spine,Chest,Chest, Chest,Chest,ArmR,ForeR,HandR, Chest,Chest,ArmL,ForeL,HandL,
                               Hips,LegR,CalfR,FootR, Hips,LegL,CalfL,FootL};

// Which way each bone looks on somebody who stands up straight and faces +y.
inline Turn rest(int j) {
    switch(j) {
        case Root: return {{0,1,0},{-1,0,0},{0,0,1}};
        case Hips: case Spine: case Chest: case Neck: case Head: return {{0,0,1},{0,1,0},{-1,0,0}};
        case ClavR: return {{1,0,0},{0,-1,0},{0,0,-1}};
        case ClavL: return {{-1,0,0},{0,-1,0},{0,0,1}};
        case ArmR: case ForeR: case ArmL: case ForeL: return {{0,0,-1},{0,-1,0},{-1,0,0}};
        case HandR: case FingR: return {{0,0,-1},{-1,0,0},{0,1,0}};
        case HandL: case FingL: return {{0,0,-1},{1,0,0},{0,-1,0}};
        case ToeR: case ToeL: return {{0,1,0},{0,0,1},{1,0,0}};
        default: return {{0,0,-1},{0,1,0},{1,0,0}};
    }
}

struct Tilt {
    float yaw=0,pitch=0,roll=0;
    Turn turn() const { return Turn::of(yaw,pitch,roll); }
};
struct Arm {
    // All of it as the chest sees it: x away from the body, y forwards, z up.
    // The hand is measured from the shoulder in lengths of the whole arm.
    Vec hand{.13f,.04f,-.95f};
    Vec elbow{.35f,-1.f,0};         // where the elbow points
    Vec palm{};                     // where the palm looks, zero = as it falls
    Vec fingers{};                  // where the hand points, zero = in line with the arm
    float curl=.55f,shrug=0;
    // A hand on the floor: how much, and where, measured like the feet.
    float plant=0; Vec floor{};
};
struct Foot {
    // On the ground, in lengths of the leg: x away from the middle.
    Vec at{.125f,0,0};
    float out=.16f,heel=0;          // toes to the outside, heel off the ground
    float knee=.12f;                // knee to the outside
    // Off the ground for good: how much, and where the foot is as the hips see
    // it, from the hip joint, -z along the straight leg.
    float loose=0; Vec air{.05f,.05f,-.95f};
    // From a recording: which way the foot and the knee really looked.
    Turn sole{}; Vec toward{0,1,0};
};
struct Pose {
    Vec hips{};                     // from where they are while standing, in leg lengths
    Tilt pelvis{},chest{},head{};   // each against the ground
    float spin=0;                   // all of it, on the spot
    Arm arm[2]{};                   // right, left
    Foot foot[2]{};
    // A pose from a recording of a real person has whole turns instead of angles,
    // which also hold for somebody who stands on his head.
    bool real=false; Turn body[3]{};                        // pelvis, chest, head against the ground
    static Turn flip(const Turn& t) { return {{t.x.x,-t.x.y,-t.x.z},{-t.y.x,t.y.y,t.y.z},{-t.z.x,t.z.y,t.z.z}}; }
    Pose mirror() const {
        Pose p=*this;
        p.hips.x=-p.hips.x; p.spin=-p.spin;
        for(Tilt* t:{&p.pelvis,&p.chest,&p.head}) { t->yaw=-t->yaw; t->roll=-t->roll; }
        std::swap(p.arm[0],p.arm[1]); std::swap(p.foot[0],p.foot[1]);
        if(real) { for(Turn& t:p.body) t=flip(t); for(Foot& f:p.foot) { f.sole=flip(f.sole); f.toward.x=-f.toward.x; } }
        return p;
    }
};
struct Frame { Turn r{}; Vec p{}; };
struct Body { Frame j[joints]{}; };

// Two bones to a goal. Returns the middle joint and the end that was reached.
inline void bend(Vec from,Vec goal,float a,float b,Vec hint,Vec& mid,Vec& end) {
    Vec d=goal-from;
    const float most=(a+b)*.9985f,least=std::fabs(a-b)+.06f*(a+b);
    const float n=std::clamp(length(d),least,most);
    d=normal(d,{0,0,-1});
    end=from+d*n;
    const float c=std::clamp((a*a+n*n-b*b)/(2*a*n),-1.f,1.f);
    Vec side=hint-d*dot(hint,d);
    if(dot(side,side)<1e-5f) side=cross(d,std::fabs(d.x)<.8f?Vec{1,0,0}:Vec{0,1,0});
    mid=from+d*(a*c)+normal(side)*(a*std::sqrt(std::max(0.f,1.f-c*c)));
}

// The pose on this body. The ped stands at the origin and faces +y; `base` is
// how high his hip bone is above that while he stands.
inline void solve(const Build& b,const Pose& p,Body& out,float base=-.022f) {
    const float leg=b.leg();
    const Turn pelvis=p.real?p.body[0]:p.pelvis.turn(),chest=p.real?p.body[1]:p.chest.turn(),head=p.real?p.body[2]:p.head.turn();
    Turn way[joints];               // how far every bone has turned from rest
    way[Root]=p.real?pelvis:Turn::of(p.pelvis.yaw,0,0);
    way[Hips]=pelvis;
    way[Spine]=Turn::mix(pelvis,chest,.5f);
    way[Chest]=chest;
    way[Neck]=Turn::mix(chest,head,.45f);
    way[Head]=head;
    for(int s=0;s<2;++s) way[s?ClavL:ClavR]=chest*Turn::of(0,0,(s?1.f:-1.f)*p.arm[s].shrug);
    const auto frame=[&](int j) {
        out.j[j].r=way[j]*rest(j);
        const int up=b.parent[j];
        if(up>=0 && b.has[up]) out.j[j].p=out.j[up].p+out.j[up].r(b.off[j]);
    };
    // Where the hip joints are on somebody who stands: that decides the ground.
    const auto still=[&](int leg_) {
        Vec v{}; for(int j=leg_;j>Hips && j>=0;j=b.parent[j]) { const int up=b.parent[j]; if(up<0 || !b.has[up]) break; v=v+rest(up)(b.off[j]); }
        return v;
    };
    const Vec sr=still(LegR),sl=still(LegL),middle=(sr+sl)*.5f;
    const float ground=base+middle.z-b.hang*leg;            // height of a resting ankle
    Vec hips{p.hips.x*leg-middle.x,p.hips.y*leg-middle.y,base+p.hips.z*leg};
    // The feet first: a foot on the ground pulls the hips down, never the other way.
    Vec ankle[2]; Turn sole[2];
    for(int s=0;s<2;++s) {
        const Foot& f=p.foot[s];
        const float out_=s?-1.f:1.f;
        const Turn face=Turn::of(-f.out*out_,0,0),lift=face*Turn::of(0,f.heel,0);
        const Vec ball{0,b.toe,-b.sole};
        const Vec spot{f.at.x*leg*out_,f.at.y*leg,ground+f.at.z*leg};
        ankle[s]=f.heel>0?spot+face(ball)-lift(ball):spot;
        sole[s]=lift;
        const Vec joint=pelvis(s?sl:sr);
        if(p.real) {
            // The ball of the foot stays out of the ground as well.
            sole[s]=f.sole; ankle[s]=spot;
            ankle[s].z+=std::max(0.f,ground-b.sole-(spot+f.sole(ball)).z);
            ankle[s].z=std::max(ankle[s].z,ground);
            continue;
        }
        if(f.loose>0) {
            const Vec there=hips+joint+pelvis(Vec{f.air.x*out_,f.air.y,f.air.z})*leg;
            ankle[s]=ankle[s]*(1-f.loose)+there*f.loose;
            ankle[s].z=std::max(ankle[s].z,ground);         // nobody kicks through the street
            sole[s]=Turn::mix(sole[s],pelvis*Turn::of(0,f.heel,0),f.loose);
        }
        const Vec d{hips.x+joint.x-ankle[s].x,hips.y+joint.y-ankle[s].y,0};
        const float flat=dot(d,d),reach=leg*.9965f;
        if(f.at.z<.10f && f.loose<.02f && p.hips.z<.03f) hips.z=std::min(hips.z,ankle[s].z+std::sqrt(std::max(.02f,reach*reach-flat))-joint.z);
    }
    out.j[Root].r=way[Root]*rest(Root); out.j[Root].p=hips;
    out.j[Hips].r=way[Hips]*rest(Hips); out.j[Hips].p=hips;
    for(int j:{Spine,Chest,Neck}) frame(j);
    frame(Head);
    // Legs.
    for(int s=0;s<2;++s) {
        const int a=s?LegL:LegR,c=a+1,e=a+2,t=a+3;
        const float out_=s?-1.f:1.f;
        out.j[a].p=hips+pelvis(s?sl:sr);
        const Foot& f=p.foot[s];
        const Vec toes=sole[s](Vec{0,1,0});
        // In the air the knee stays in front of the leg, wherever that points.
        const Vec line=pelvis.back(normal(ankle[s]-out.j[a].p,{0,0,-1})),fore=pelvis(normal(Vec{0,-line.z,line.y},{0,1,0}));
        const Vec stand_=normal(normal(Vec{toes.x,toes.y,0},pelvis(Vec{0,1,0}))*.6f+pelvis(Vec{0,1,0})*.4f,pelvis(Vec{0,1,0}));
        const Vec ahead=normal(stand_*(1-f.loose)+fore*f.loose,fore);
        const Vec hint=p.real?f.toward:ahead+pelvis(Vec{f.knee*out_,0,0});
        Vec knee,end;
        bend(out.j[a].p,ankle[s],length(b.off[c]),length(b.off[e]),hint,knee,end);
        const Vec up=normal(knee-out.j[a].p),down=normal(end-knee);
        const Vec hinge=normal(cross(normal(end-out.j[a].p),hint),Vec{1,0,0});
        out.j[a].r=Turn::along(up,cross(hinge,up));
        out.j[c].r=Turn::along(down,cross(hinge,down)); out.j[c].p=knee;
        out.j[e].r=sole[s]*rest(e); out.j[e].p=end;
        // The toes stay flat while the heel comes up.
        const float turned=p.real?std::atan2(-sole[s].y.x,sole[s].y.y):-f.out*out_;
        const Turn flat=Turn::mix(sole[s],Turn::of(turned,0,0),std::clamp(1.4f-f.at.z*14.f,0.f,1.f)*(1-f.loose)*(p.real?std::clamp(sole[s].z.z*2.4f-.8f,0.f,1.f):1.f));
        out.j[t].r=flat*rest(t); out.j[t].p=end+out.j[e].r(b.off[t]);
    }
    // Arms.
    for(int s=0;s<2;++s) {
        const int c=s?ClavL:ClavR,a=c+1,f=c+2,h=c+3,g=c+4;
        const Arm& m=p.arm[s];
        const float out_=s?-1.f:1.f;
        const auto seen=[&](Vec v) { return chest(Vec{v.x*out_,v.y,v.z}); };
        if(b.has[c]) frame(c);
        const int up=b.parent[a];
        out.j[a].p=out.j[up].p+out.j[up].r(b.off[a]);
        Vec goal=out.j[a].p+seen(m.hand)*b.arm(s);
        const Vec hint=normal(seen(m.elbow));
        if(m.plant>0) goal=goal*(1-m.plant)+Vec{m.floor.x*leg*out_,m.floor.y*leg,ground-b.sole+.01f+m.floor.z*leg}*m.plant;
        Vec elbow,wrist;
        bend(out.j[a].p,goal,length(b.off[f]),length(b.off[h]),hint,elbow,wrist);
        const Vec u=normal(elbow-out.j[a].p),v=normal(wrist-elbow);
        const Vec hinge=normal(cross(normal(wrist-out.j[a].p),hint),Vec{-1,0,0});
        out.j[a].r=Turn::along(u,cross(hinge,u));
        out.j[f].r=Turn::along(v,cross(hinge,v)); out.j[f].p=elbow;
        // The shorter the wish, the more the hand just hangs on the arm.
        const float wp=std::min(1.f,length(m.fingers)),wq=std::min(1.f,length(m.palm));
        const Vec point=normal(v*(1-wp)+normal(seen(m.fingers),v)*wp,v),fall=hinge*out_;
        const Vec palm0=normal(fall*(1-wq)+normal(seen(m.palm),fall)*wq,fall);
        // On the floor the palm looks down, and the fingers away from him.
        const Vec away=normal(Vec{chest.y.x,chest.y.y,0}+Vec{chest.x.x*out_,chest.x.y*out_,0}*.5f,{0,1,0});
        const Vec palm=m.plant>0?normal(palm0*(1-m.plant)+Vec{0,0,-1}*m.plant,palm0):palm0;
        out.j[h].r=Turn::along(m.plant>0?normal(point*(1-m.plant)+away*m.plant,point):point,palm); out.j[h].p=wrist;
        const Turn& o=out.j[h].r;
        const float cc=std::cos(m.curl),cs=std::sin(m.curl);
        out.j[g].r=Turn{o.x*cc+o.y*cs,o.y*cc-o.x*cs,o.z};
        out.j[g].p=wrist+o(b.off[g]);
    }
    if(p.spin!=0.f) {
        const Turn t=Turn::of(p.spin,0,0);
        for(int j=0;j<joints;++j) { out.j[j].r=t*out.j[j].r; out.j[j].p=t(out.j[j].p); }
    }
}
// From how the game has him to how he dances. The bones keep their lengths.
inline void blend(const Build& b,const Body& from,const Body& to,float w,Body& out) {
    for(int j=0;j<joints;++j) if(b.has[j]) {
        out.j[j].r=Turn::mix(from.j[j].r,to.j[j].r,w);
        const int up=b.parent[j];
        out.j[j].p=up>=0 && b.has[up]?out.j[up].p+out.j[up].r(b.off[j]):from.j[j].p*(1-w)+to.j[j].p*w;
    }
}
} // namespace em
