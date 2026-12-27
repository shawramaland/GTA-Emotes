// The wheel on the screen, drawn with the game's own two-dimensional triangles
// and its own font, in the colours of its own screen.
struct Paint {
    struct Vertex { float x,y,z,w; unsigned color; float u,v; };
    static constexpr int most=900;
    Vertex buffer[most]{}; int used=0; float z=0,w=1,fade=1;
    static void state(int what,unsigned v) { at<int(__cdecl*)(int,unsigned)>(g.set)(what,v); }
    void flush() { if(used) at<int(__cdecl*)(int,void*,int)>(g.indexed)(3,buffer,used); used=0; }
    void corner(float x,float y,unsigned c) { buffer[used++]={x,y,z,w,c,0,0}; }
    unsigned ink(unsigned rgb,float a) const { return unsigned(std::clamp(a*fade,0.f,1.f)*255.f)<<24|rgb; }
    void quad(const float* p,unsigned a,unsigned b) {       // p: four corners, the first two in colour a
        if(used+6>most) flush();
        corner(p[0],p[1],a); corner(p[2],p[3],a); corner(p[4],p[5],b);
        corner(p[0],p[1],a); corner(p[4],p[5],b); corner(p[6],p[7],b);
    }
    void ring(float cx,float cy,float r0,float r1,float a0,float a1,unsigned inner,unsigned outer,int parts) {
        for(int i=0;i<parts;++i) {
            const float a=a0+(a1-a0)*float(i)/float(parts),b=a0+(a1-a0)*float(i+1)/float(parts);
            const float sa=std::sin(a),ca=-std::cos(a),sb=std::sin(b),cb=-std::cos(b);
            const float p[8]={cx+sa*r0,cy+ca*r0,cx+sb*r0,cy+cb*r0,cx+sb*r1,cy+cb*r1,cx+sa*r1,cy+ca*r1};
            quad(p,inner,outer);
        }
    }
    void stick(float x0,float y0,float x1,float y1,float half,unsigned c) {
        float dx=x1-x0,dy=y1-y0; const float n=std::sqrt(dx*dx+dy*dy);
        if(n<.01f) return;
        dx*=half/n; dy*=half/n;
        const float p[8]={x0-dy-dx*.5f,y0+dx-dy*.5f,x0+dy-dx*.5f,y0-dx-dy*.5f,x1+dy+dx*.5f,y1-dx+dy*.5f,x1-dy+dx*.5f,y1+dx+dy*.5f};
        quad(p,c,c);
    }
};
Paint paint{};
#ifdef EM_III
// Stars and clock, health, armour: the three colours of GTA III's screen.
constexpr unsigned plainInk=0xC1A478,pickInk=0xBA6532,partyInk=0x7C8C5F,backInk=0x000000,figureInk=0xD8C49C;
constexpr Word fontState=0x8F317C; constexpr int fontSize=0x38;
void colour(unsigned rgb,float a) { const Byte v[4]={Byte(rgb>>16),Byte(rgb>>8),Byte(rgb),Byte(std::clamp(a,0.f,1.f)*255.f)}; at<void(__cdecl*)(const Byte*)>(0x501BD0)(v); }
void fontSetup(float w,float sx,float sy,bool) {
    at<void(__cdecl*)()>(0x501CF0)(); at<void(__cdecl*)()>(0x501D70)(); at<void(__cdecl*)()>(0x501DA0)();
    at<void(__cdecl*)()>(0x501C90)();                       // centred
    at<void(__cdecl*)(float)>(0x501CC0)(w); at<void(__cdecl*)(float)>(0x501CD0)(w);
    at<void(__cdecl*)(int)>(0x501DB0)(2); at<void(__cdecl*)(float,float)>(0x501B80)(sx,sy);
}
void print(float x,float y,const wchar_t* s) { at<void(__cdecl*)(float,float,const wchar_t*)>(0x500F50)(x,y,s); }
#else
// Money, time and health: green, blue and pink.
constexpr unsigned plainInk=0x61C2F7,pickInk=0xFF96E1,partyInk=0x00CF85,backInk=0x140A28,figureInk=0xFFFFFF;
constexpr Word fontState=0x97F820; constexpr int fontSize=0x48;
void colour(unsigned rgb,float a) { const Byte v[4]={Byte(rgb>>16),Byte(rgb>>8),Byte(rgb),Byte(std::clamp(a,0.f,1.f)*255.f)}; at<void(__cdecl*)(const Byte*)>(0x550170)(v); }
// The name of a dance is written like the name of a district.
void fontSetup(float w,float sx,float sy,bool title) {
    at<void(__cdecl*)()>(0x5500D0)(); at<void(__cdecl*)()>(0x550080)(); at<void(__cdecl*)()>(0x550020)();
    at<void(__cdecl*)(float)>(0x550100)(w); at<void(__cdecl*)(float)>(0x5500F0)(w);
    at<void(__cdecl*)(int)>(0x54FFE0)(title?0:1); at<void(__cdecl*)(int)>(0x54FF20)(0);
    at<void(__cdecl*)(float,float)>(0x550230)(sx,sy); at<void(__cdecl*)()>(0x550120)();
}
void print(float x,float y,const wchar_t* s) { at<void(__cdecl*)(float,float,const wchar_t*)>(0x551040)(x,y,s); }
#endif
void words(float x,float y,const char* s,unsigned rgb,float a,float line) {
    wchar_t text[32]{};
    for(int i=0;i<31 && s[i];++i) {
        char c=s[i];
#ifdef EM_III
        if(c>='a' && c<='z') c=char(c-32);                  // capitals are the upright half of this font
#endif
        text[i]=wchar_t(static_cast<unsigned char>(c));
    }
    constexpr signed char dx[]={-1,0,1,-1,1,-1,0,1},dy[]={-1,-1,-1,0,0,1,1,1};
    colour(0,a*a);
    for(int k=0;k<8;++k) print(x+line*float(dx[k]),y+line*float(dy[k]),text);
    colour(rgb,a);
    print(x,y,text);
}
// A small person, moved by the same code as the big ones.
const Build& little() {
    static Build b{}; static bool done=false;
    if(!done) {
        std::memcpy(b.parent,treeIII,sizeof(b.parent)); b.hang=.975f;
        const struct { int j; Vec off; } parts[]={{Hips,{}},{Spine,{.09f,0,0}},{Chest,{.18f,0,0}},{Head,{.44f,.02f,0}},{ArmR,{.26f,0,-.20f}},{ForeR,{.27f,0,0}},{HandR,{.25f,0,0}},
            {ArmL,{.26f,0,.20f}},{ForeL,{.27f,0,0}},{HandL,{.25f,0,0}},{LegR,{-.03f,0,-.10f}},{CalfR,{.43f,0,0}},{FootR,{.42f,0,0}},{LegL,{-.03f,0,.10f}},{CalfL,{.43f,0,0}},{FootL,{.42f,0,0}}};
        for(const auto& p:parts) { b.has[p.j]=true; b.off[p.j]=p.off; }
        done=true;
    }
    return b;
}
void figure(int which,double beat,float cx,float cy,float size,unsigned c,float alpha) {
    static Body body;
    const Build& b=little();
    solve(b,dances[which].at(float(std::fmod(beat,double(dances[which].beats)))),body);
    // Seen from the front and a little from the side. He stands about two high.
    const auto see=[&](Vec v,float& x,float& y) { const float s=size*.5f; x=cx-(v.x*.92f+v.y*.39f)*s; y=cy-(v.z-.06f)*s+(v.y*.12f)*s; };
    // Limbs lie over each other: darker instead of see-through.
    const auto dim=[&](int shift) { return unsigned(float(c>>shift&255u)*alpha)<<shift; };
    const unsigned ink=paint.ink(dim(16)|dim(8)|dim(0),1.f);
    const float half=std::max(1.f,size*.034f);
    const auto line=[&](int a,int d,float w) { float x0,y0,x1,y1; see(body.j[a].p,x0,y0); see(body.j[d].p,x1,y1); paint.stick(x0,y0,x1,y1,half*w,ink); };
    const Vec neck=body.j[Chest].p+body.j[Chest].r(Vec{.27f,0,0});
    float x0,y0,x1,y1; see(body.j[Hips].p,x0,y0); see(neck,x1,y1); paint.stick(x0,y0,x1,y1,half*1.9f,ink);
    for(int s:{ArmR,ArmL}) { see(neck,x0,y0); see(body.j[s].p,x1,y1); paint.stick(x0,y0,x1,y1,half*1.1f,ink); line(s,s+1,1.f); line(s+1,s+2,.9f); }
    for(int s:{LegR,LegL}) {
        line(Hips,s,1.2f); line(s,s+1,1.25f); line(s+1,s+2,1.05f);
        see(body.j[s+2].p,x0,y0); see(body.j[s+2].p+body.j[s+2].r(Vec{.02f,.15f,0}),x1,y1); paint.stick(x0,y0,x1,y1,half*.9f,ink);
    }
    see(body.j[Head].p+body.j[Head].r(Vec{.08f,.01f,0}),x0,y0);
    paint.ring(x0,y0,0,size*.066f,0,2*pi,ink,ink,10);
}
void drawWheel() {
    if(wheel.grown<.02f || read<Byte>(g.cutscene) || stopped()) return;
    const float w=float(read<int>(g.width)),h=float(read<int>(g.height));
    if(!(w>=320.f && h>=200.f && w<16384.f && h<16384.f)) return;
    const float grow=ease(wheel.grown),cx=std::floor(w*.5f),cy=std::floor(h*.5f),outer=h*.335f*(.86f+.14f*grow),inner=outer*.42f;
    paint.used=0; paint.fade=grow;
#ifdef EM_III
    paint.z=at<float(__cdecl*)()>(0x5A43A0)(); paint.w=read<float>(0x880DB4);
#else
    paint.z=read<float>(0x97F05C); paint.w=read<float>(0x94DB54);
#endif
    Byte kept[fontSize]; std::memcpy(kept,at<const void*>(fontState),sizeof(kept));
    const int kinds[]={1,6,7,8,10,11,12,14,20};
    unsigned was[9]{};
    for(int i=0;i<9;++i) at<int(__cdecl*)(int,unsigned*)>(g.get)(kinds[i],&was[i]);
    const auto plain=[] { Paint::state(1,0); Paint::state(6,0); Paint::state(8,0); Paint::state(7,2); Paint::state(14,0); Paint::state(12,1); Paint::state(10,5); Paint::state(11,6); Paint::state(20,1); };
    plain();
    const float slice=2*pi/slots,gap=.022f;
    const double t=double(GetTickCount()%600000u)*.001;
    Dancer* hero=heroDancer();
    const int current=hero && !hero->leaving?hero->dance:-1;
    const int base=wheel.page*slots;
    for(int i=0;i<slots;++i) {
        if(base+i>=danceCount) break;
        const float mid=float(i)*slice+wheel.turned*.35f,a0=mid-slice*.5f+gap,a1=mid+slice*.5f-gap,on=wheel.glow[i],push=outer*.045f*on;
        const float ox=std::sin(mid)*push,oy=-std::cos(mid)*push;
        paint.ring(cx+ox,cy+oy,inner,outer,a0,a1,paint.ink(backInk,.42f),paint.ink(backInk,.66f),7);
        if(on>.01f) paint.ring(cx+ox,cy+oy,inner,outer,a0,a1,paint.ink(pickInk,.22f*on),paint.ink(pickInk,.62f*on),7);
        const float rim=outer*.016f;
        paint.ring(cx+ox,cy+oy,outer-rim,outer,a0,a1,paint.ink(base+i==current?partyInk:on>.3f?pickInk:plainInk,.95f),paint.ink(base+i==current?partyInk:on>.3f?pickInk:plainInk,.95f),7);
        const float r=(inner+outer)*.5f;
        figure(base+i,t*dances[base+i].bpm/60.0,cx+ox+std::sin(mid)*r,cy+oy-std::cos(mid)*r,outer*.36f*(1.f+.12f*on),figureInk,.62f+.38f*on);
    }
    paint.ring(cx,cy,0,inner*.93f,0,2*pi,paint.ink(backInk,.62f),paint.ink(backInk,.52f),28);
    // One dot for every page.
    const int pages=::em::pages();
    if(pages<=6) for(int i=0;i<pages;++i) {
        const float r=inner*(i==wheel.page?.055f:.036f),x=cx+(float(i)-float(pages-1)*.5f)*inner*.24f,y=cy+inner*.66f;
        const unsigned c=paint.ink(i==wheel.page?pickInk:plainInk,i==wheel.page?1.f:.7f);
        paint.ring(x,y,0,r,0,2*pi,c,c,10);
    }
    paint.flush();
    const float ux=h/480.f,uy=h/448.f,line=std::max(1.f,std::floor(h/540.f+.5f));
#ifdef EM_III
    fontSetup(w*1.5f,ux*.62f,uy*1.05f,true);
#else
    fontSetup(w*1.5f,ux*.92f,uy*1.65f,true);
#endif
#ifdef EM_III
    const float up=17.f;
#else
    const float up=25.f;
#endif
    const int shown=wheel.slot>=0?wheel.dance():current;
    if(shown>=0) words(cx,cy-uy*up,dances[shown].name,wheel.slot>=0?pickInk:partyInk,grow,line);
    else words(cx,cy-uy*up,"Dance",plainInk,grow,line);
#ifdef EM_III
    fontSetup(w*1.5f,ux*.38f,uy*.66f,false);
#else
    fontSetup(w*1.5f,ux*.40f,uy*.80f,false);
#endif
    char text[32],key[2]={cfg.partyKey>='A' && cfg.partyKey<='Z'?char(cfg.partyKey):' ',0};
    const int n=dancing(true);
    if(pages>6) { char place[16]; std::snprintf(place,sizeof(place),"%d - %d",wheel.page+1,pages); words(cx,cy+uy*22.f,place,plainInk,grow*.85f,line); }
    if(show.partyOn && n>0) std::snprintf(text,sizeof(text),"%s  Party  %d",key,n); else std::snprintf(text,sizeof(text),"%s  Party %s",key,show.partyOn?"on":"off");
    if(cfg.partyKey) words(cx,cy+uy*7.f,text,show.partyOn?partyInk:plainInk,grow,line);
    for(int i=0;i<9;++i) Paint::state(kinds[i],was[i]);
    std::memcpy(at<void*>(fontState),kept,sizeof(kept));
}
using Hud=void(__cdecl*)();
Hud originalHud{};
void __cdecl drawHud() { originalHud(); drawWheel(); }
