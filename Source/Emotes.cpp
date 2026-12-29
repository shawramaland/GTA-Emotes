// Classic Emotes v0.4.2 - 32-bit retail 1.0 English interfaces.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <MinHook.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "Wheel.h"
#include "Sound.h"

namespace {
using namespace em;
using Word=std::uintptr_t;
using Byte=std::uint8_t;
struct Pool { void* objects; Byte* flags; int size; };
struct Map {
    Word signature,population,pool,player,timer,userPause,codePause,cutscene,mission,replay;
    Word health,state,inCar,pedType; unsigned dying;
    Word getRef,getPed,select,clear,wander,weaponInfo,gunModel,inControl;
    Word streams,models,modelObject,help;
    Word process,space,params;                              // one stock script command at a time
    Word visit,hierarchy,ltm,body;
    Word mouse,flipX,flipY;
    Word hud,hudOn,borders,width,height,get,set,indexed;
    Word slot,guns,wanted,level;
};
#ifdef EM_III
constexpr Map g={
    0x5C1E70,0x4F39A0,0x8F2C60,0x4A1150,0x885B48,0x95CD7C,0x95CDB1,0x95CCF5,0x439410,0x95CD5B,
    0x2C0,0x224,0x314,0x32C,48,
    0x4A1A80,0x4A1AA0,0x4CFA60,0x4D8DF0,0x4D2750,0x564FD0,0x4C,0x4CE6C0,
    0x40A4AD,0x40A597,0x30,0x5051E0,
    0x439500,0x74B248,0x6ED460,
    0x59EDD0,0x5B1070,0x5A1CE0,0x4D03F0,
    0x8809F0,0x95CC8C,0x95CC8D,
    0x5052A0,0x95CD89,0x6FAD68,0x8F436C,0x8F4370,0x5A4410,0x5A43C0,0x5A4430,
    0x498,0x35C,0x53C,0x18};
using Update=void(__cdecl*)();
constexpr char name[]="GTAIIIEmotes";
constexpr char sister[]="GTAIIIWarZones.asi";
constexpr float stands=.983f;
#else
constexpr Map g={
    0x667BF0,0x53E5F0,0x97F2AC,0x4BC120,0x974B2C,0xA10B36,0xA10B76,0xA10AB2,0x44FE30,0xA10AF6,
    0x354,0x244,0x3AC,0x3D4,54,
    0x4C0020,0x4C0000,0x4FF8E0,0x521720,0x4FACC0,0x5D5710,0x54,0x501950,
    0x40B6E3,0x40B824,0x28,0x55BFC0,
    0x44FBE0,0x821280,0x7D7438,
    0x640D00,0x649950,0x644D80,0x640CB0,
    0x94D788,0xA10A4C,0xA10A4D,
    0x557320,0xA10B45,0x7E46F5,0x9B48E4,0x9B48E8,0x649BF0,0x649BA0,0x649C10,
    0x504,0x408,0x5F4,0x20};
using Update=void(__cdecl*)(bool);
constexpr char name[]="ViceCityEmotes";
constexpr char sister[]="ViceCityWarZones.asi";
constexpr float stands=.97f;
#endif
constexpr Word position=0x34,facing=0x14,modelIndex=0x5C,clumpAt=0x4C,createdBy=0x160,objective=0x164;
template<class T> T at(Word a) { return reinterpret_cast<T>(a); }
template<class T> T read(Word a) { T v; std::memcpy(&v,at<const void*>(a),sizeof(T)); return v; }
template<class T> T field(const void* p,Word o) { return read<T>(Word(p)+o); }
template<class T> void put(Word a,const T& v) { std::memcpy(at<void*>(a),&v,sizeof(T)); }
bool canRead(Word a,Word bytes) {
    struct Known { Word page=0,end=0; DWORD tick=0; };
    static Known known[64]{};
    if(a<=65535) return false;
    const DWORD tick=GetTickCount();
    Known& k=known[(a>>12)&63u];
    if(k.page!=(a>>12) || k.tick!=tick || !k.end) {
        MEMORY_BASIC_INFORMATION m{};
        k={a>>12,0,tick};
        if(VirtualQuery(at<void*>(a),&m,sizeof(m))==sizeof(m) && m.State==MEM_COMMIT && !(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))) k.end=Word(m.BaseAddress)+Word(m.RegionSize);
    }
    return k.end>a && bytes<=k.end-a;
}
bool writable(Word a,Word bytes) {
    MEMORY_BASIC_INFORMATION m{};
    return !(a&3) && VirtualQuery(at<void*>(a),&m,sizeof(m))==sizeof(m) && m.State==MEM_COMMIT &&
        (m.Protect&(PAGE_READWRITE|PAGE_EXECUTE_READWRITE|PAGE_WRITECOPY|PAGE_EXECUTE_WRITECOPY)) && Word(m.BaseAddress)+Word(m.RegionSize)>=a+bytes;
}

struct Settings {
    bool enabled=true,party=true,goesOn=false,walk=true,cops=true,music=true,showSong=true,hint=true,logging=true;
    int wheelKey='B',partyKey='Y',cancelKey='X',nextKey='N',radius=45,most=40,volume=55;
} cfg;
wchar_t ini[MAX_PATH]{},journal[MAX_PATH]{},troupe[MAX_PATH]{};
Time clockMs=0;
Sound sound;
void record(const char* msg) {
    if(!cfg.logging || !*journal) return;
    static HANDLE file=INVALID_HANDLE_VALUE;
    if(file==INVALID_HANDLE_VALUE) file=CreateFileW(journal,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return;
    char line[320];
    const int n=std::snprintf(line,sizeof(line),"[%10lu] %s\r\n",static_cast<unsigned long>(clockMs),msg);
    DWORD out=0;
    if(n>0 && n<int(sizeof(line))) WriteFile(file,line,DWORD(n),&out,nullptr);
}
int option(const wchar_t* key,int fallback,int lo,int hi) {
    if(!*ini) return fallback;
    return std::clamp(int(GetPrivateProfileIntW(L"Emotes",key,fallback,ini)),lo,hi);
}
void configure(HMODULE self) {
    const DWORD n=GetModuleFileNameW(self,ini,MAX_PATH);
    if(n<5 || n>=MAX_PATH-16) { *ini=0; return; }
    std::wcscpy(sound.folder,ini);
    if(wchar_t* s=std::wcsrchr(sound.folder,L'\\')) std::wcscpy(s+1,L"EmoteMusic"); else std::wcscpy(sound.folder,L"EmoteMusic");
    std::wcscpy(troupe,ini);
    if(wchar_t* s=std::wcsrchr(troupe,L'\\')) std::wcscpy(s+1,L"EmoteDances"); else std::wcscpy(troupe,L"EmoteDances");
    std::wcscpy(ini+n-4,L".ini");
    std::wcscpy(journal,ini); std::wcscpy(journal+n-4,L".log");
    cfg.enabled=option(L"Enabled",1,0,1)!=0;
    cfg.wheelKey=option(L"WheelKey",cfg.wheelKey,1,254);
    cfg.partyKey=option(L"PartyKey",cfg.partyKey,0,254);
    cfg.party=option(L"Party",1,0,1)!=0;
    cfg.cancelKey=option(L"CancelKey",cfg.cancelKey,0,254);
    // A new name on purpose: the old PartyStays=1 kept the music on as well.
    cfg.goesOn=option(L"PartyWithoutYou",0,0,1)!=0;
    cfg.walk=option(L"WalkAndDance",1,0,1)!=0;
    cfg.cops=option(L"CopsDance",1,0,1)!=0;
    cfg.radius=option(L"PartyRadius",cfg.radius,5,80);
    cfg.most=option(L"PartyMost",cfg.most,0,60);
    cfg.music=option(L"Music",1,0,1)!=0;
    cfg.volume=option(L"MusicVolume",cfg.volume,0,100);
    cfg.nextKey=option(L"NextSongKey",cfg.nextKey,0,254);
    cfg.showSong=option(L"ShowSong",1,0,1)!=0;
    sound.external=option(L"Songs",1,0,1)!=0;
    sound.paired=option(L"SongsHaveDances",1,0,1)!=0;
    sound.shuffle=option(L"ShuffleSongs",1,0,1)!=0;
    if(!GetPrivateProfileStringW(L"Emotes",L"SongFolder",L"",sound.extra,MAX_PATH-1,ini)) *sound.extra=0;
    for(std::size_t e=std::wcslen(sound.extra);e && (sound.extra[e-1]==L'\\' || sound.extra[e-1]==L'/' || sound.extra[e-1]==L' ');) sound.extra[--e]=0;
    cfg.hint=option(L"Hint",1,0,1)!=0;
    cfg.logging=option(L"Logging",1,0,1)!=0;
}
// The optional opening motion plays once and hands off to the repeating clip.
Opening openings[mostDances];
int syncDance=-1;
double leadBeats=0;
DWORD pendingAt=0;
bool waitingForMusic=false;
void learnOpening(int index,const std::wstring& path) {
    if(!dances[index].clip) return;
    const auto split=path.find_last_of(L"\\/");
    if(split==std::wstring::npos) return;
    const auto name=path.substr(split+1,path.size()-split-7);
    const auto file=path.substr(0,split+1)+L"Intros\\"+name+L".intro";
    HANDLE h=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(h==INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER size{};
    if(GetFileSizeEx(h,&size) && size.QuadPart>=6 && size.QuadPart<=520006) {
        std::vector<unsigned char> data(static_cast<std::size_t>(size.QuadPart));
        DWORD got=0;
        if(ReadFile(h,data.data(),DWORD(data.size()),&got,nullptr) && got==data.size())
            openings[index].read(data.data(),data.size());
    }
    CloseHandle(h);
}
// Every file in EmoteDances is one more dance.
void learn() {
    struct File { std::wstring path; char name[24]; }; std::vector<File> files;
    WIN32_FIND_DATAW d{};
    HANDLE f=*troupe?FindFirstFileW((std::wstring(troupe)+L"\\*.dance").c_str(),&d):INVALID_HANDLE_VALUE;
    if(f!=INVALID_HANDLE_VALUE) {
        do {
            const std::wstring n=d.cFileName;
            if((d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || n.size()<7 || _wcsicmp(n.c_str()+n.size()-6,L".dance") || d.nFileSizeHigh || d.nFileSizeLow>1500000u || files.size()>=std::size_t(mostDances)) continue;
            File g{}; g.path=std::wstring(troupe)+L"\\"+n; int k=0;
            for(std::size_t i=0;i+6<n.size() && k<20;++i) { const wchar_t c=n[i]; if((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') || c=='-' || c=='\'') g.name[k++]=char(c); else if(k && g.name[k-1]!=' ') g.name[k++]=' '; }
            while(k && g.name[k-1]==' ') --k;
            g.name[k]=0; if(!k) std::snprintf(g.name,sizeof(g.name),"Dance %d",int(files.size())+1);
            files.push_back(g);
        } while(FindNextFileW(f,&d));
        FindClose(f);
    }
    std::sort(files.begin(),files.end(),[](const File& a,const File& b) { return _stricmp(a.name,b.name)<0; });
    std::vector<std::uint8_t> data; int bad=0;
    for(const auto& g:files) {
        HANDLE h=CreateFileW(g.path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(h==INVALID_HANDLE_VALUE) { ++bad; continue; }
        const DWORD size=GetFileSize(h,nullptr); DWORD got=0; bool ok=size>16 && size<=1500000u;
        if(ok) { data.resize(size); ok=ReadFile(h,data.data(),size,&got,nullptr) && got==size && addDance(g.name,data.data(),size); }
        CloseHandle(h);
        if(ok) learnOpening(danceCount-1,g.path);
        if(!ok) { ++bad; char line[120]; std::snprintf(line,sizeof(line),"Dances - %s is not a dance file",g.name); record(line); }
    }
    char line[120]; std::snprintf(line,sizeof(line),"Dances - %d from files, %d in all",int(files.size())-bad,danceCount); record(line);
}
void notice(const char* s) {
    if(read<Byte>(g.cutscene)) return;
    static wchar_t text[96]{};
    int i=0; for(;i<95 && s[i];++i) text[i]=wchar_t(static_cast<unsigned char>(s[i]));
    text[i]=0;
#ifdef EM_III
    at<void(__cdecl*)(wchar_t*,bool)>(g.help)(text,true);
#else
    at<void(__cdecl*)(const wchar_t*,bool,bool)>(g.help)(text,true,false);
#endif
}
// One stock script command with one number, on a thread of our own.
void command(std::uint16_t op,int ref) {
    struct alignas(4) { Byte links[8]{}; char label[8]={'E','m','o','t','e','s',0,0}; Word offset{}; Byte stack[28]{}; int locals[16]{}; Byte state[24]{}; } script{};
    static_assert(sizeof(script)==0x88);
    Byte code[8]{}; std::memcpy(code,&op,2); code[2]=1; std::memcpy(code+3,&ref,4);
    script.offset=Word(code)-g.space;
    int saved[8]; std::memcpy(saved,at<void*>(g.params),sizeof(saved));
    at<char(__thiscall*)(void*)>(g.process)(&script);
    std::memcpy(at<void*>(g.params),saved,sizeof(saved));
}
bool missionOrCutscene() { return at<bool(__cdecl*)()>(g.mission)() || read<Byte>(g.cutscene); }
bool stopped() { return read<Byte>(g.userPause) || read<Byte>(g.codePause) || read<Byte>(g.replay); }
bool modelReady(int id) {
    if(id<1 || id>=4096) return false;
    const Word stream=read<Word>(g.streams),models=read<Word>(g.models),status=stream+0x14u*Word(id)+8,entry=models+4u*Word(id);
    if(!stream || !models || !canRead(status,2) || !canRead(entry,4)) return false;
    const Word info=read<Word>(entry);
    return read<Byte>(status)==1 && info && canRead(info+g.modelObject,4) && read<Word>(info+g.modelObject);
}

struct Person { void* ptr=nullptr; int ref=-1; };
Pool* people() { return read<Pool*>(g.pool); }
bool exists(const Person& p,void* player) {
    if(p.ptr && p.ptr==player) return true;
    Pool* pool=people();
    const int slot=p.ref>>8;
    return p.ptr && p.ref>=0 && !(p.ref&0x80) && pool && pool->flags && slot<pool->size && pool->flags[slot]==Byte(p.ref) && at<void*(__cdecl*)(int)>(g.getPed)(p.ref)==p.ptr;
}
bool healthy(void* p) {
    const auto s=field<unsigned>(p,g.state); const float hp=field<float>(p,g.health);
    return s!=g.dying && s!=g.dying+1 && hp>0 && std::isfinite(hp);
}
bool inControl(void* p) { return at<bool(__thiscall*)(void*)>(g.inControl)(p); }
// Standing around or on a walk: nothing that anybody would mind being taken from.
bool calm(void* p) { const auto s=field<unsigned>(p,g.state); return s>=1 && s<=5; }
int gunInHand(void* p) { const int s=field<signed char>(p,g.slot); return s>0 && s<=12?field<int>(p,g.guns+0x18u*Word(s)):0; }
void hold(void* p,int gun) { at<void(__thiscall*)(void*,int)>(g.select)(p,gun); }

struct Dancer {
    Person who; void* clump=nullptr;
    bool hero=false,ordered=false,leaving=false,mirror=false,flat=false,crew=false;
    Time joins=0,began=0,left=0,switched=0,goes=0,ordering=0;
    float weight=0,from=0,out=.25f,hp=0,lag=0,turn=0,walk=0,canon=0;
    int dance=0,before=-1,gun=0,missed=0;
    Vec spot{};
    bool on() const { return who.ptr!=nullptr; }
};
struct Waiting { Person who; int gun=0; Time until=0; };    // gets his gun back as soon as it is there
constexpr int room=64;
Dancer list[room]{};
Waiting owed[room]{};
Clock beatClock{};
Wheel wheel{};
struct State {
    int dance=0; bool party=false,partyOn=true,closing=false; bool playing=false; Vec anchor{}; int last=-1; int peak=0; Time next=0,want=0; int wanted=-1; float volume=0;
    unsigned seed=0x9E3779B9u; int stars=0;
    unsigned roll() { seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return seed; }
} show;
int dancing(bool guests) { int n=0; for(const auto& d:list) n+=d.on() && !d.leaving && (guests?!d.hero:d.hero); return n; }
Dancer* heroDancer() { for(auto& d:list) if(d.on() && d.hero) return &d; return nullptr; }

// What War Zones knows about a gang: -2 hated .. 2 respected. GTA III only.
using Mood=int(__cdecl*)(int,int);
int mood(void* p) {
    static Mood ask=nullptr; static DWORD next=0;
    if(!ask && (!next || GetTickCount()-next<0x80000000u)) {
        next=GetTickCount()+5000;
        if(HMODULE m=GetModuleHandleA(sister)) { const FARPROC f=GetProcAddress(m,"GangMood"); std::memcpy(&ask,&f,sizeof(f)); }
    }
    const int type=field<int>(p,g.pedType);
    return ask && type>=7 && type<=13?ask(type,field<short>(p,modelIndex)):0;
}

// Somebody War Zones has put there: Tommy's men, guards, workers, gangs.
bool ofTheCrew(void* p) {
    static int(__cdecl* ask)(void*)=nullptr; static DWORD next=0;
    if(!ask && (!next || GetTickCount()-next<0x80000000u)) {
        next=GetTickCount()+5000;
        if(HMODULE m=GetModuleHandleA(sister)) { const FARPROC f=GetProcAddress(m,"IsCrew"); std::memcpy(&ask,&f,sizeof(f)); }
    }
    return ask && ask(p);
}
// Orders that nobody should be called away from: to shoot, or to run for his life.
bool serious(unsigned o) {
#ifdef EM_III
    return o==2 || (o>=7 && o<=10);
#else
    return o==2 || o==3 || (o>=8 && o<=11);
#endif
}
void armAgain(const Person& who,int gun) {
    if(!gun) return;
    for(auto& o:owed) if(!o.who.ptr) { o={who,gun,clockMs+20000u}; return; }
}
void settleGuns(void* player) {
    for(auto& o:owed) if(o.who.ptr) {
        if(!exists(o.who,player) || !healthy(o.who.ptr) || field<Byte>(o.who.ptr,g.inCar) || field<signed char>(o.who.ptr,g.slot)!=0 || clockMs-o.until<0x80000000u) { o=Waiting{}; continue; }
        const void* info=at<void*(__cdecl*)(int)>(g.weaponInfo)(o.gun);
        const int model=info?field<int>(info,g.gunModel):-1;
        if(model>0 && !modelReady(model)) continue;
        hold(o.who.ptr,o.gun); o=Waiting{};
    }
}
void drop(Dancer& d) { const Dancer none{}; d=none; }
// He stops. `fade` is how long the body takes to go back to what the game does.
void leave(Dancer& d,float fade,void* player,bool tidy=true) {
    if(!d.on() || d.leaving) return;
    d.leaving=true; d.left=clockMs?clockMs:1u; d.out=fade; d.from=d.weight;
    if(!exists(d.who,player)) { drop(d); return; }
    void* p=d.who.ptr;
    armAgain(d.who,d.gun); d.gun=0;
    if(!d.hero && tidy && d.ordered && healthy(p) && !field<Byte>(p,g.inCar) && inControl(p) && field<unsigned>(p,objective)==1) {
        at<void(__thiscall*)(void*)>(g.clear)(p);
        if(!d.crew && field<unsigned>(p,objective)==0) {        // the crew gets its orders from War Zones
#ifdef EM_III
            at<bool(__thiscall*)(void*,char)>(g.wander)(p,static_cast<char>(show.roll()&7));
#else
            at<void(__thiscall*)(void*,char)>(g.wander)(p,static_cast<char>(show.roll()&7));
#endif
        }
    }
}
Dancer* spare() { for(auto& d:list) if(!d.on()) return &d; return nullptr; }
void endParty(const char* why,void* player,float fade=.35f) {
    if(!show.party) return;
    char line[120]; std::snprintf(line,sizeof(line),"Party over - %s, %d were dancing",why,show.peak); record(line);
    show.party=show.closing=false; show.peak=0;
    for(auto& d:list) if(d.on() && !d.hero) leave(d,fade,player);
}
void heroStops(void* player,float fade=.22f) {
    if(Dancer* d=heroDancer()) leave(*d,fade,player);
    if(!show.party || cfg.goesOn) return;
    // No music, no party. They stop one after the other, not like machines.
    show.closing=true;
    for(auto& d:list) if(d.on() && !d.hero && !d.leaving) d.goes=clockMs+250u+show.roll()%1500u;
}
void begin(int dance,void* player,bool play=true) {
    Dancer* d=heroDancer();
    if(d && d->leaving) { d->leaving=false; d->from=d->weight; d->began=clockMs; }
    if(d && d->dance!=dance) { d->before=d->dance; d->switched=clockMs; d->dance=dance; }
    const Vec here=field<Vec>(player,position);
    if(!d) {
        d=spare();
        if(!d) return;
        const Dancer none{}; *d=none;
        d->who={player,-1}; d->hero=true; d->clump=field<void*>(player,clumpAt); d->dance=dance; d->joins=d->began=clockMs; d->out=.22f;
    }
    d->hp=field<float>(player,g.health); d->spot=here; show.closing=false;
    if(!d->gun) { bool waiting=false; for(auto& o:owed) if(o.who.ptr==player) { d->gun=o.gun; o=Waiting{}; waiting=true; } if(!waiting) d->gun=gunInHand(player); if(gunInHand(player)) hold(player,0); }
    const bool other=!show.playing || show.dance!=dance;
    show.dance=show.last=dance; show.anchor=here; show.playing=true;
    show.stars=0; if(const Word w=field<Word>(player,g.wanted); canRead(w+g.level,4)) show.stars=read<int>(w+g.level);
    if(other) {
        beatClock.beat=0; beatClock.bpm=dances[dance].bpm;
        syncDance=-1; leadBeats=0;
        waitingForMusic=cfg.music;
        pendingAt=GetTickCount();
        if(cfg.music && play) sound.play(dance);
    }
    for(auto& e:list) if(e.on() && !e.hero && !e.leaving && e.dance!=dance) {
        e.before=e.dance; e.dance=dance; e.switched=clockMs+Time(std::min(60.f,length(field<Vec>(e.who.ptr,position)-here))*22.f);
    }
    if(show.partyOn && !show.party && show.stars==0) { show.party=true; show.next=clockMs+300; }
    char line[120]; std::snprintf(line,sizeof(line),"Dance - %s at %.0f %.0f %.0f, party %s",dances[dance].name,double(here.x),double(here.y),double(here.z),show.party?"on":"off"); record(line);
}
bool welcome(void* p,void* player,Vec here) {
    if(p==player || !healthy(p) || !calm(p) || field<Byte>(p,g.inCar) || !inControl(p)) return false;
    const unsigned doing=field<unsigned>(p,objective);
    if((doing>1 || field<Byte>(p,createdBy)!=1) && (serious(doing) || !ofTheCrew(p))) return false;
    const Vec d=field<Vec>(p,position)-here;
    if(!sane(d) || std::fabs(d.z)>5.f || d.x*d.x+d.y*d.y>float(cfg.radius*cfg.radius)) return false;
    if(!field<void*>(p,clumpAt)) return false;
    const int type=field<int>(p,g.pedType);
    if(type==6 && !cfg.cops) return false;
    return mood(p)>=0;
}
void invite(void* player) {
    if(clockMs-show.next>=0x80000000u) return;
    show.next=clockMs+240;
    Pool* pool=people();
    if(!pool || !pool->flags || pool->size<16 || pool->size>4096) return;
    int free=cfg.most-dancing(true),now=0;
    const Vec here=show.anchor;
    for(int i=0;i<pool->size && free>0 && now<6;++i) {
        const Byte flag=pool->flags[i];
        if(flag&0x80) continue;
        const int ref=i<<8|flag;
        void* p=at<void*(__cdecl*)(int)>(g.getPed)(ref);
        if(!p || !welcome(p,player,here)) continue;
        bool known=false; for(const auto& d:list) known|=d.who.ptr==p;
        if(known) continue;
        Dancer* d=spare();
        if(!d) return;
        const Dancer none{}; *d=none;
        d->who={p,ref}; d->clump=field<void*>(p,clumpAt); d->dance=show.dance; d->hp=field<float>(p,g.health); d->crew=ofTheCrew(p);
        const unsigned chance=show.roll();
        d->joins=clockMs+joinDelay(length(field<Vec>(p,position)-here),chance);
        d->lag=.02f+.05f*float((chance>>10)%100u)*.01f; d->mirror=(chance>>18)&1u; d->out=.45f;
        --free; ++now;
    }
}
float headingOf(Vec f) { return std::atan2(-f.x,f.y); }
float around(float a) { while(a>pi) a-=2*pi; while(a<-pi) a+=2*pi; return a; }
void keepDancing(void* player,float dt) {
    int alive=0;
    const char* trouble=nullptr;
    for(auto& d:list) if(d.on()) {
        void* p=d.who.ptr;
        if(!exists(d.who,player) || field<void*>(p,clumpAt)!=d.clump) { drop(d); continue; }
        if(d.leaving) {
            const float t=float(clockMs-d.left)*.001f/std::max(.01f,d.out);
            d.weight=d.from*(1.f-ease(t));
            if(t>=1.f) drop(d);
            continue;
        }
        // Hurt, thrown over, running away or called to something else: he is free at once.
        const float hp=field<float>(p,g.health);
        if(!healthy(p) || !inControl(p) || field<Byte>(p,g.inCar)) { if(!d.hero && hp<d.hp-.5f) trouble="somebody got hurt"; leave(d,.01f,player,false); drop(d); continue; }
        if(hp<d.hp-.5f) { trouble="somebody got hurt"; leave(d,.06f,player); continue; }
        if(d.hero) {
            const Vec moved=field<Vec>(p,position)-d.spot;
            const float far_=moved.x*moved.x+moved.y*moved.y;
            // Walking is fine: the legs walk, the rest of him dances on.
            if(!calm(p) || std::fabs(moved.z)>1.2f || (!cfg.walk && far_>.10f*.10f)) { heroStops(player,calm(p)?.20f:.08f); continue; }
            const bool going=far_>.0006f*std::max(1.f,dt*60.f);
            d.walk+=((going?1.f:0.f)-d.walk)*std::min(1.f,dt*(going?9.f:7.f));
            if(cfg.walk) { d.spot=field<Vec>(p,position); show.anchor=d.spot; }
        } else {
            const auto s=field<unsigned>(p,g.state);
            const unsigned doing=field<unsigned>(p,objective);
            if(show.closing && clockMs-d.goes<0x80000000u) { leave(d,.45f,player); continue; }
            const Vec off=field<Vec>(p,position)-show.anchor;
            if(off.x*off.x+off.y*off.y>float((cfg.radius+14)*(cfg.radius+14))) { leave(d,.4f,player); continue; }     // the party has moved on
            if(d.crew && doing>1 && !serious(doing) && calm(p)) {
                if(d.began && clockMs-d.ordering>600u) { at<void(__thiscall*)(void*)>(g.clear)(p); command(0x0192,d.who.ref); d.ordered=true; d.ordering=clockMs; }
            } else if(!calm(p) || doing>1) { if(s==8 || s==9) trouble="people are running"; leave(d,.12f,player,false); continue; }
        }
        if(clockMs-d.joins>=0x80000000u) continue;          // has not made up his mind yet
        if(!d.began) {
            d.began=clockMs; d.spot=field<Vec>(p,position);
            // Who is walking gets the game's own "stay here". Who stands already gets no order at all.
            const unsigned doing=field<unsigned>(p,objective);
            if(!d.hero && ((doing==0 && field<unsigned>(p,g.state)!=1) || doing>1)) {
                if(doing>1) at<void(__thiscall*)(void*)>(g.clear)(p);
                command(0x0192,d.who.ref); d.ordered=true; d.ordering=clockMs;
            }
            if((d.gun=gunInHand(p))) hold(p,0);
            ++show.peak;
        }
        else if(!d.hero && !d.ordered && field<unsigned>(p,g.state)==5 && field<unsigned>(p,objective)==0) { command(0x0192,d.who.ref); d.ordered=true; }
        // Not before he has stopped walking.
        const Vec here=field<Vec>(p,position),step=here-d.spot; d.spot=d.hero?d.spot:here;
        const bool still=d.hero || step.x*step.x+step.y*step.y<.0004f*std::max(1.f,dt*60.f) || clockMs-d.began>1500u;
        if(still) d.weight=std::min(1.f,d.weight+dt/(d.hero?.28f:.45f));
        if(!d.hero && show.party) {
            // They turn to whoever started this.
            const Vec to=show.anchor-here;
            const float wanted=to.x*to.x+to.y*to.y>1.f?around(headingOf(to)-headingOf(field<Vec>(p,facing))):0.f;
            // Always the short way round, also when he walks past them.
            d.turn=around(d.turn+around(wanted-d.turn)*std::min(1.f,dt*3.5f));
            d.canon+=(std::min(1.6f,length(to)*.1f)-d.canon)*std::min(1.f,dt*2.f);
        }
        if(!d.hero) ++alive;
    }
    if(trouble) { endParty(trouble,player,.15f); if(Dancer* h=heroDancer(); h && !h->leaving) heroStops(player,.15f); }
    if(show.closing && !alive) { bool any=false; for(const auto& d:list) any|=d.on() && !d.hero && !d.leaving; if(!any) endParty("he stopped",player); }
}

// ---- drawing -------------------------------------------------------------
struct Matrix { Vec right; unsigned flags; Vec forward; unsigned pad1; Vec up; unsigned pad2; Vec pos; unsigned pad3; };
static_assert(sizeof(Matrix)==64);
bool rigid(const Matrix& m) {
    return sane(m.pos) && std::fabs(dot(m.right,m.right)-1)<.09f && std::fabs(dot(m.forward,m.forward)-1)<.09f && std::fabs(dot(m.up,m.up)-1)<.09f && std::fabs(dot(m.right,m.up))<.1f;
}
struct Skeleton {
    Matrix* bone[joints]{}; Matrix saved[joints]{}; Matrix base{};
    Matrix* palette=nullptr; Word hier=0,nodes=0; int size=0; bool changed=false;
    static void* __cdecl find(void* atomic,void* context) {
        if(!canRead(Word(atomic),0x70) || field<Byte>(atomic,0)!=1) return atomic;
        const auto h=at<Word(__cdecl*)(void*)>(g.hierarchy)(atomic);
        if(!canRead(h,0x38)) return atomic;
        const int n=read<int>(h+4);
        if(n<15 || n>96) return atomic;
#ifdef EM_III
        auto m=read<Matrix*>(h+0x28);
#else
        auto m=at<Matrix*(__cdecl*)(Word)>(0x646370)(h);
#endif
        if(!canRead(Word(m),Word(n)*64) || !writable(Word(m),Word(n)*64)) return atomic;
        Skeleton& out=*static_cast<Skeleton*>(context);
        Word anchor=0;
        for(unsigned o:{8u,40u}) if(canRead(h+o,16) && read<Matrix*>(h+o)==m) { anchor=h+o; break; }
        if(!anchor || !canRead(read<Word>(anchor+8),16u*Word(n))) return atomic;
        if(read<unsigned>(h)&0x4000) {
            const Word frame=read<Word>(anchor+12);
            if(!canRead(frame,0x90) || read<Byte>(frame)!=0) return atomic;
            auto t=at<Matrix*(__cdecl*)(Word)>(g.ltm)(frame);
            if(!canRead(Word(t),64) || !rigid(*t)) return atomic;
            out.base=*t;
        }
        out.palette=m; out.size=n; out.hier=h; out.nodes=read<Word>(anchor+8);
        return nullptr;
    }
    bool attach(void* clump) {
        palette=nullptr; changed=false; base=Matrix{{1,0,0},0,{0,1,0},0,{0,0,1},0,{},0};
        for(auto& b:bone) b=nullptr;
        if(!canRead(Word(clump),40) || field<Byte>(clump,0)!=2) return false;
        at<void*(__cdecl*)(void*,void*(__cdecl*)(void*,void*),void*)>(g.visit)(clump,&find,this);
        if(!palette) return false;
#ifdef EM_III
        constexpr int ids[joints]={-1,0,7,8,-1,9, -1,10,11,12,-1, -1,13,14,15,-1, 1,2,3,-1, 4,5,6,-1};
        for(int j=0;j<joints;++j) if(ids[j]>=0) for(int i=0;i<size;++i) if(read<int>(nodes+16u*Word(i))==ids[j]) { if(rigid(palette[i])) bone[j]=palette+i; break; }
#else
        constexpr int ids[joints]={0,1,2,3,4,5, 21,22,23,24,25, 31,32,33,34,35, 51,52,53,2001, 41,42,43,2000};
        for(int j=0;j<joints;++j) { const int i=at<int(__cdecl*)(Word,int)>(0x646390)(hier,ids[j]); if(i>=0 && i<size && rigid(palette[i])) bone[j]=palette+i; }
#endif
        return true;
    }
    void restore() { if(!changed) return; for(int j=0;j<joints;++j) if(bone[j]) *bone[j]=saved[j]; changed=false; }
};
Skeleton skeleton{};
bool measure(const Skeleton& k,const Turn& body,Vec origin,Build& b,Body& live) {
    // Out of the renderer's space into his own: he stands at zero and faces +y.
    const Turn base{k.base.right,k.base.forward,k.base.up};
#ifdef EM_III
    std::memcpy(b.parent,treeIII,sizeof(b.parent)); b.toe=.16f; b.sole=.05f;
#else
    std::memcpy(b.parent,treeVC,sizeof(b.parent));
#endif
    b.hang=stands;
    for(int j=0;j<joints;++j) if((b.has[j]=k.bone[j]!=nullptr)) {
        const Matrix& m=*k.bone[j];
        live.j[j].r={body.back(base(m.right)),body.back(base(m.forward)),body.back(base(m.up))};
        live.j[j].p=body.back(k.base.pos+base(m.pos)-origin);
    }
    for(int j=0;j<joints;++j) if(b.has[j] && b.parent[j]>=0 && b.has[b.parent[j]]) b.off[j]=live.j[b.parent[j]].r.back(live.j[j].p-live.j[b.parent[j]].p);
#ifndef EM_III
    if(b.has[ToeR] && b.has[ToeL]) { b.toe=std::clamp((b.off[ToeR].y+b.off[ToeL].y)*.5f,.05f,.28f); b.sole=std::clamp((b.off[ToeR].x+b.off[ToeL].x)*.5f,0.f,.22f); }
#endif
    return b.good() && length(live.j[Hips].p)<1.2f;
}
bool dance(Dancer& d) {
    void* p=d.who.ptr;
    if(!skeleton.attach(d.clump)) return false;
    const Vec f=field<Vec>(p,facing),here=field<Vec>(p,position);
    if(!sane(f) || !sane(here)) return false;
    const Vec forward=normal(Vec{f.x,f.y,0},{0,1,0});
    const Turn body{{forward.y,-forward.x,0},forward,{0,0,1}};
    static Build b; static Body live,goal,old,out;
    const Build blank{}; b=blank;
    if(!measure(skeleton,body,here,b,live)) return false;
    const auto pose=[&](int which,Body& to) {
        const Dance& what=dances[which];
        double t=beatClock.beat-double(d.lag*(beatClock.bpm/60.f)+(d.hero?0.f:what.canon*d.canon));
        // Only the current take has an opening. Never wrap a negative lead
        // into the last seconds of a loop or replay it on every repeat.
        Pose q;
        if(which==syncDance && t<0) {
            const Opening& intro=openings[which];
            q=leadBeats>0 && intro.clip.keys?intro.at(1.+t/leadBeats):what.at(0);
        } else {
            t=std::fmod(t,double(what.beats));
            if(t<0) t+=double(what.beats);
            q=what.at(float(t));
        }
        solve(b,d.mirror && what.canon<=0.f?q.mirror():q,to);
    };
    const float change=d.before>=0?float(int(clockMs-d.switched))*.001f/.35f:1.f;
    if(change>=1.f) { d.before=-1; pose(d.dance,goal); }
    else if(change<=0.f) pose(d.before,goal);
    else { pose(d.before,old); pose(d.dance,goal); Body mixed_; blend(b,old,goal,ease(change),mixed_); goal=mixed_; }
    if(std::fabs(d.turn)>.001f) {
        const Turn t=Turn::of(d.turn,0,0);
        for(int j=0;j<joints;++j) if(b.has[j]) { goal.j[j].r=t*goal.j[j].r; goal.j[j].p=t(goal.j[j].p); }
    }
    if(d.walk>.01f && !wholeBody(d.dance)) {
        // On his way: the legs the game has just moved, under the dance.
        const float w=ease(d.walk);
        goal.j[Hips].p=goal.j[Hips].p*(1-w)+live.j[Hips].p*w;
        if(b.has[Root]) goal.j[Root].p=goal.j[Hips].p;
        for(int j=0;j<joints;++j) if(b.has[j]) {
            const bool leg=j>=LegR,hip=j==Hips || j==Root;
            if(leg || hip) goal.j[j].r=Turn::mix(goal.j[j].r,live.j[j].r,leg?w:w*.55f);
            const int up=b.parent[j];
            if(up>=0 && b.has[up]) goal.j[j].p=goal.j[up].p+goal.j[up].r(b.off[j]);
        }
    }
    blend(b,live,goal,ease(d.weight),out);
    const Turn base{skeleton.base.right,skeleton.base.forward,skeleton.base.up};
    for(int j=0;j<joints;++j) if(skeleton.bone[j]) {
        const Frame& q=out.j[j];
        if(!sane(q.p) || !(dot(q.p,q.p)<16.f)) return false;
    }
    skeleton.changed=true;
    for(int j=0;j<joints;++j) if(Matrix* m=skeleton.bone[j]) {
        skeleton.saved[j]=*m;
        const Frame& q=out.j[j];
        m->right=base.back(body(q.r.x)); m->forward=base.back(body(q.r.y)); m->up=base.back(body(q.r.z));
        m->pos=base.back(here+body(q.p)-skeleton.base.pos);
    }
    return true;
}
bool prepare(void* clump) {
    Dancer* d=nullptr;
    for(auto& e:list) if(e.clump==clump && e.on()) { d=&e; break; }
    if(!d || d->weight<.004f || d->flat || stopped()) return false;
    void* player=at<void*(__cdecl*)()>(g.player)();
    if(!exists(d->who,player) || field<void*>(d->who.ptr,clumpAt)!=clump) return false;
    if(dance(*d)) { d->missed=0; return true; }
    if(++d->missed<20) return false;                        // a jump of the camera or a lift, not his bones
    static bool told=false;
    if(!told) { told=true; char line[120]; std::snprintf(line,sizeof(line),"This skin cannot dance, it has other bones (model %d)",int(field<short>(d->who.ptr,modelIndex))); record(line); }
    d->flat=true;
    return false;
}
#ifdef EM_III
using RenderBody=void(__fastcall*)(void*,void*);
RenderBody renderBody{};
void __fastcall drawBody(void* ped,void* edx) {
    void* clump=ped && canRead(Word(ped)+clumpAt,4)?field<void*>(ped,clumpAt):nullptr;
    const bool posed=clump && prepare(clump);
    renderBody(ped,edx);
    if(posed) skeleton.restore();
}
#else
using RenderBody=void*(__cdecl*)(void*);
RenderBody renderBody{};
void* __cdecl drawBody(void* clump) {
    const bool posed=clump && prepare(clump);
    void* r=renderBody(clump);
    if(posed) skeleton.restore();
    return r;
}
#endif
#include "Screen.inl"

bool bodiesHooked=false;
void hookBodies() {
    static bool tried=false;
    if(tried) return;
    tried=true;
    void* fn=at<void*>(g.body);
    bodiesHooked=MH_CreateHook(fn,reinterpret_cast<void*>(&drawBody),reinterpret_cast<void**>(&renderBody))==MH_OK && MH_EnableHook(fn)==MH_OK;
    record(bodiesHooked?"Connected to the body renderer":"The body renderer is not available - no dancing");
}
bool down(int key,bool focus) { return focus && key && (GetAsyncKeyState(key)&0x8000); }
// The game has turned the mouse into buttons of a gamepad before this runs, and
// people read those afterwards. So the buttons are taken back there as well.
#ifdef EM_III
constexpr Word gamepad=0x6F0360,gamepadUser=0x492F6B,cycleCode=0x493922;
#else
constexpr Word gamepad=0x7DBCB0,gamepadUser=0x4AB06B,cycleCode=0x4AA372;
#endif
constexpr Word lastWeapon=0x0A,nextWeapon=0x0E,aimButton=0x0C,fireButton=0x22;
bool gamepadKnown() {
    static int known=-1;
    if(known<0) {
        constexpr Byte want[]={0x66,0x83,0x79,0x0A,0x00};
        known=canRead(gamepadUser,4) && read<Word>(gamepadUser)==gamepad && canRead(cycleCode,5) && !std::memcmp(at<const void*>(cycleCode),want,5) && writable(gamepad,0x54);
        record(known?"The wheel keeps the mouse to itself":"Other controls than expected - the mouse wheel may switch weapons too");
    }
    return known!=0;
}
void release(Word button) { put(gamepad+button,std::int16_t(0)); }
// The mouse belongs to the wheel while it is open: the camera stays where it is.
bool mouseHeld=false;
void takeMouse(WheelInput& in,bool open) {
    const float x=read<float>(g.mouse+8),y=read<float>(g.mouse+12);
    const bool left=read<Byte>(g.mouse)!=0,right=read<Byte>(g.mouse+1)!=0;
    if(open) {
        if(std::fabs(x)<4000.f && std::fabs(y)<4000.f) { in.dx=x*(read<Byte>(g.flipX)?-1.f:1.f); in.dy=y*(read<Byte>(g.flipY)?-1.f:1.f); }
        in.click=left; in.cancel=right;
        const int notch=int(read<Byte>(g.mouse+4)!=0)-int(read<Byte>(g.mouse+3)!=0);
        static DWORD last=0;
        if(notch && GetTickCount()-last>90u) { in.scroll=notch; last=GetTickCount(); }
        mouseHeld=true;
    }
    if(!open && !left && !right) mouseHeld=false;
    // A last notch may still come when the wheel has just closed.
    static DWORD shut=0; static bool wasOpen=false;
    if(open) { wasOpen=true; shut=GetTickCount(); } else if(wasOpen && GetTickCount()-shut>300u) wasOpen=false;
    if(wasOpen && gamepadKnown()) { release(lastWeapon); release(nextWeapon); }
    if((open || mouseHeld) && gamepadKnown()) { release(aimButton); release(fireButton); }
    if(open || mouseHeld) {
        // Clicks that were meant for the wheel do not shoot afterwards.
        const Byte none[7]{}; std::memcpy(at<void*>(g.mouse),none,7);
        if(open) { put(g.mouse+8,0.f); put(g.mouse+12,0.f); }
    }
}
void gameTick() {
    static void* lastObjects=nullptr; static void* lastPlayer=nullptr;
    static bool first=true,hinted=false; static Time previous=0,freeSince=0;
    clockMs=read<Time>(g.timer);
    if(first) {
        first=false; record("Game connected"); learn();
        if(cfg.music && !sound.start()) { cfg.music=false; record("No sound output - dancing in silence"); }
#ifdef EM_III
        hookBodies();                                       // after every other renderer mod
#endif
    }
    if(stopped()) return;
    sound.beat();
    if(sound.fresh) { record(sound.news); sound.fresh=false; }
    Pool* pool=people();
    void* player=at<void*(__cdecl*)()>(g.player)();
    if(!pool || !pool->objects || !pool->flags || !player) { lastPlayer=nullptr; return; }
    const Vec here=field<Vec>(player,position);
    if(!sane(here)) return;
    if(lastObjects!=pool->objects || lastPlayer!=player || clockMs-previous>30000u) {
        // Another game was loaded. Nobody from the old one is touched.
        for(auto& d:list) drop(d);
        for(auto& o:owed) o=Waiting{};
        const bool on=lastPlayer?show.partyOn:cfg.party;
        const unsigned seed=GetTickCount()|1u; const State none{}; show=none; show.partyOn=on; show.seed=seed;
        wheel.reset(); sound.stop(); freeSince=0;
        lastObjects=pool->objects; lastPlayer=player; previous=clockMs;
        return;
    }
    const float dt=std::min(.1f,float(clockMs-previous)*.001f); previous=clockMs;
    DWORD process=0; GetWindowThreadProcessId(GetForegroundWindow(),&process);
    const bool focus=process==GetCurrentProcessId();
    const bool free=healthy(player) && !missionOrCutscene();
    const bool may=cfg.enabled && bodiesHooked && free && !field<Byte>(player,g.inCar) && calm(player) && inControl(player);
    Dancer* hero=heroDancer();
    WheelInput in{};
    in.key=down(cfg.wheelKey,focus);
    in.party=down(cfg.partyKey,focus) && (wheel.open || (hero && !hero->leaving) || show.party);
    if(wheel.open) for(int i=1;i<=slots;++i) if(down('0'+i,focus)) in.digit=i;
    takeMouse(in,wheel.open);
    if(wheel.open) { static bool was=false; const bool next=down(VK_NEXT,focus),back=down(VK_PRIOR,focus); if((next || back) && !was) in.scroll=next?1:-1; was=next || back; }
    int which=0;
    switch(wheel.tick(clockMs,in,may && focus,which)) {
        case Pick::Dance: show.wanted=which; show.want=clockMs; break;
        case Pick::Tap:
            show.wanted=-1;
            if(hero && !hero->leaving) heroStops(player);
            else if(show.party && !show.closing) endParty("he ended it",player);
            else if(show.last>=0) { show.wanted=show.last; show.want=clockMs; }
            break;
        case Pick::Party:
            show.partyOn=!show.partyOn;
            if(!show.partyOn) endParty("switched off",player);
            else if(hero && !hero->leaving) { show.party=true; show.next=clockMs; }
            if(!wheel.open) notice(show.partyOn?"Party on":"Party off");
            break;
        default: break;
    }
    {   // One key for "enough".
        static bool held=false; const bool now=down(cfg.cancelKey,focus);
        if(now && !held) { show.wanted=-1; if(show.party) endParty("cancelled",player); if(hero && !hero->leaving) heroStops(player); }
        held=now;
    }
    { // Next switches both the music and the dance in paired mode.
        static bool was=false;
        const bool next=down(cfg.nextKey,focus);
        if(next && !was && cfg.music && show.playing && ((hero && !hero->leaving) || show.party) && sound.found>0) sound.play(show.dance,true);
        was=next;
    }
    if(const int came=sound.moved.exchange(-1); came>=0 && came<danceCount && came!=show.dance && show.playing) {
        if(hero && !hero->leaving) begin(came,player,false);
        else if(show.party && cfg.goesOn) {
            show.dance=came;
            beatClock.beat=0; beatClock.bpm=dances[came].bpm;
            syncDance=-1; leadBeats=0;
            for(auto& guest:list) if(guest.on() && !guest.hero && !guest.leaving) {
                guest.before=guest.dance; guest.dance=came; guest.switched=clockMs;
            }
        }
    }
    if(sound.titled) {
        if(cfg.showSong && show.playing) { char text[60]; std::snprintf(text,sizeof(text),"Song - %s",sound.title); notice(text); }
        sound.titled=false;
    }
    // He may still take the last step: the dance starts when he stands.
    static Vec stood{}; static Time standing=0;
    { const Vec m=here-stood; if(m.x*m.x+m.y*m.y>.0001f || std::fabs(m.z)>.05f) { stood=here; standing=clockMs; } }
    if(show.wanted>=0) {
        if(!may || clockMs-show.want>1600u) show.wanted=-1;
        else if(cfg.walk || clockMs-standing>=90u || (hero && !hero->leaving)) { begin(show.wanted,player); show.wanted=-1; }
    }
    if(!free) { if(hero) heroStops(player,.1f); endParty("mission or cutscene",player,.1f); }
    if(show.party) {
        int stars=0; if(const Word w=field<Word>(player,g.wanted); canRead(w+g.level,4)) stars=read<int>(w+g.level);
        const Vec d=here-show.anchor;
        if(stars>show.stars) endParty("the police are after him",player,.2f);
        else if(d.x*d.x+d.y*d.y>float((cfg.radius+30)*(cfg.radius+30))) endParty("he left",player);
        else if(!show.closing) invite(player);
    }
    keepDancing(player,dt);
    settleGuns(player);
    hero=heroDancer();
    const bool dancingNow=(hero && !hero->leaving) || (show.party && cfg.goesOn);
    if(show.playing) {
        double song=0,pre=0; float bpm=0; bool locked=false;
        const bool heard=cfg.music && sound.song(show.dance,song,bpm,locked,pre);
        if(heard || GetTickCount()-pendingAt>650) waitingForMusic=false;
        if(heard && locked) {
            syncDance=show.dance; leadBeats=pre;
            beatClock.beat=song; beatClock.bpm=bpm;
        } else if(!waitingForMusic) {
            if(heard) { syncDance=-1; leadBeats=0; }
            beatClock.step(dt,heard,song,bpm);
        }
        if(!dancingNow) { show.playing=false; sound.stop(); }
        else {
            const Vec d=here-show.anchor; const float far_=length(d);
            sound.level(float(cfg.volume)*.01f*std::clamp(1.f-(far_-6.f)/float(cfg.radius+18),0.f,1.f));
        }
    } else beatClock.step(dt,false,0,0);                    // the ones who fade out keep moving
    if(cfg.hint && !hinted && may) {
        if(!freeSince) freeSince=clockMs;
        if(clockMs-freeSince>9000u) {
            hinted=true;
            char key[8]="?"; if(cfg.wheelKey>='A' && cfg.wheelKey<='Z') { key[0]=char(cfg.wheelKey); key[1]=0; }
            char text[80]; std::snprintf(text,sizeof(text),"Hold %s to dance",key);
            if(key[0]!='?') notice(text);
        }
    } else if(!may) freeSince=0;
}
Update original{};
#ifdef EM_III
void __cdecl afterPopulation() { original(); gameTick(); }
#else
void __cdecl afterPopulation(bool generate) { original(generate); gameTick(); }
#endif
bool hook(Word where,const Byte* want,int n,void* mine,void** theirs) {
    void* fn=at<void*>(where);
    if(!canRead(where,Word(n)) || (std::memcmp(fn,want,std::size_t(n)) && read<Byte>(where)!=0xE9)) return false;
    return MH_CreateHook(fn,mine,theirs)==MH_OK && MH_EnableHook(fn)==MH_OK;
}
void install(HMODULE self) {
    configure(self);
    ownOnly();
    if(Word(GetModuleHandleW(nullptr))!=0x400000 || !canRead(g.signature,4) || read<unsigned>(g.signature)!=0x53E58955 || !canRead(g.pool,4) || !canRead(g.timer,4)) {
        record("Unsupported executable. Requires matching 1.0 English PC game."); return;
    }
    if(!cfg.enabled) { record("Switched off in the INI"); return; }
    HMODULE pin{};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(self),&pin) || MH_Initialize()!=MH_OK) { record("Hook initialization failed"); return; }
    void* code=at<void*>(g.population);
    if(MH_CreateHook(code,reinterpret_cast<void*>(&afterPopulation),reinterpret_cast<void**>(&original))!=MH_OK || MH_EnableHook(code)!=MH_OK) { record("Update hook unavailable"); return; }
#ifdef EM_III
    const Byte want[]={0x53,0x56,0x57,0x55,0x81,0xEC,0x78,0x04};
#else
    const Byte want[]={0x53,0x56,0x57,0x55,0x81,0xEC,0x10,0x05};
    hookBodies();
#endif
    const bool screen=hook(g.hud,want,int(sizeof(want)),reinterpret_cast<void*>(&drawHud),reinterpret_cast<void**>(&originalHud));
    char line[200];
    std::snprintf(line,sizeof(line),"%s v0.4.2 loaded. Wheel key=%d party key=%d cancel key=%d party=%d radius=%d most=%d music=%d volume=%d screen=%d",name,cfg.wheelKey,cfg.partyKey,cfg.cancelKey,int(cfg.party),cfg.radius,cfg.most,int(cfg.music),cfg.volume,int(screen));
    record(line);
}
} // namespace
// For War Zones: whoever dances puts his cup and his crate down meanwhile.
extern "C" __declspec(dllexport) int __cdecl IsDancing(void* clump) {
    if(clump) for(const auto& d:list) if(d.clump==clump && d.on() && d.weight>.05f) return 1;
    return 0;
}
// Everybody who has been asked, from the first moment on.
extern "C" __declspec(dllexport) int __cdecl IsGuest(void* ped) {
    if(ped) for(const auto& d:list) if(d.who.ptr==ped && !d.hero && !d.leaving) return 1;
    return 0;
}
extern "C" __declspec(dllexport) int __cdecl PartyOn() { return show.party; }
BOOL WINAPI DllMain(HMODULE self,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) { DisableThreadLibraryCalls(self); install(self); }
    return TRUE;
}
