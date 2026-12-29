#pragma once
// Plays one looping piece of music through Windows itself, next to the game's
// own sound. Everything slow happens on a thread of its own.
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
#include "Beats.h"
#include "Sync.h"
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_SIMD
#define MINIMP3_ONLY_MP3
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#include "vendor/minimp3/minimp3.h"
#pragma GCC diagnostic pop

namespace em {
// A sound file in memory, handed out a piece at a time as 16 bit.
struct Recording {
    std::vector<std::uint8_t> file;
    int hz=0,channels=0;
    bool mp3=false;
    std::size_t at=0,begin=0,end=0;
    int bits=16,format=1;
    mp3dec_t dec{};
    std::vector<std::int16_t> rest; std::size_t used=0;
    static unsigned u32(const std::uint8_t* p) { return unsigned(p[0])|unsigned(p[1])<<8|unsigned(p[2])<<16|unsigned(p[3])<<24; }
    static unsigned u16(const std::uint8_t* p) { return unsigned(p[0])|unsigned(p[1])<<8; }
    int frames() const { return !hz || mp3 || !channels || !bits?0:int((end-begin)/std::size_t(channels*bits/8)); }
    bool open() {
        const std::size_t n=file.size();
        if(n<64) return false;
        if(!std::memcmp(file.data(),"RIFF",4) && !std::memcmp(file.data()+8,"WAVE",4)) {
            for(std::size_t p=12;p+8<=n;) {
                const std::size_t size=u32(&file[p+4]),body=p+8;
                if(!std::memcmp(&file[p],"fmt ",4) && size>=16 && body+16<=n) {
                    format=int(u16(&file[body])); channels=int(u16(&file[body+2])); hz=int(u32(&file[body+4])); bits=int(u16(&file[body+14]));
                    if(format==0xFFFE && size>=26 && body+26<=n) format=int(u16(&file[body+24]));
                } else if(!std::memcmp(&file[p],"data",4)) { begin=body; end=std::min(n,body+std::min(size,n-body)); break; }
                if(size>n-body) break;
                p=body+size+(size&1);
            }
            if(!begin || channels<1 || channels>2 || hz<8000 || hz>96000 || !((format==1 && (bits==8 || bits==16 || bits==24 || bits==32)) || (format==3 && bits==32))) return false;
            end=begin+(end-begin)/std::size_t(channels*bits/8)*std::size_t(channels*bits/8);
            at=begin;
            return end>begin;
        }
        mp3=true; end=n;
        // A tag in front of the music, with the cover in it most of the time.
        if(!std::memcmp(file.data(),"ID3",3)) begin=10u+((file[6]&127u)<<21|(file[7]&127u)<<14|(file[8]&127u)<<7|(file[9]&127u));
        if(begin>=n) begin=0;
        rewind();
        if(!frame()) return false;
        rewind();
        return true;
    }
    void rewind() { at=begin; rest.clear(); used=0; if(mp3) mp3dec_init(&dec); }
    bool frame() {
        mp3d_sample_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
        while(at<end) {
            mp3dec_frame_info_t info{};
            const int n=mp3dec_decode_frame(&dec,&file[at],int(std::min<std::size_t>(end-at,1u<<20)),pcm,&info);
            if(info.frame_bytes<=0) return false;
            at+=std::size_t(info.frame_bytes);
            if(n<=0) continue;
            if(!hz) { hz=info.hz; channels=info.channels; }
            if(info.hz!=hz) continue;
            rest.clear(); used=0;
            for(int i=0;i<n;++i) for(int c=0;c<channels;++c) rest.push_back(pcm[i*info.channels+std::min(c,info.channels-1)]);
            return true;
        }
        return false;
    }
    // Returns how many samples per channel came out, less than asked at the end.
    int take(std::int16_t* out,int want) {
        int got=0;
        if(!mp3) {
            const int step=bits/8;
            for(;got<want && at<end;++got) for(int c=0;c<channels;++c,at+=std::size_t(step)) {
                const std::uint8_t* p=&file[at]; float f=0; int v=0;
                switch(bits) {
                    case 8: v=(int(p[0])-128)<<8; break;
                    case 16: v=std::int16_t(u16(p)); break;
                    case 24: v=std::int16_t(u16(p+1)); break;
                    default: if(format==3) { std::memcpy(&f,p,4); v=std::isfinite(f)?int(std::clamp(f,-1.f,1.f)*32767.f):0; } else v=std::int16_t(u16(p+2));
                }
                out[got*channels+c]=std::int16_t(v);
            }
            return got;
        }
        while(got<want) {
            if(used>=rest.size() && !frame()) break;
            for(;got<want && used<rest.size();++got) for(int c=0;c<channels;++c) out[got*channels+c]=rest[used++];
        }
        return got;
    }
};
class Sound {
    using Open=MMRESULT(WINAPI*)(LPHWAVEOUT,UINT,LPCWAVEFORMATEX,DWORD_PTR,DWORD_PTR,DWORD);
    using Head=MMRESULT(WINAPI*)(HWAVEOUT,LPWAVEHDR,UINT);
    using Plain=MMRESULT(WINAPI*)(HWAVEOUT);
    using Where=MMRESULT(WINAPI*)(HWAVEOUT,LPMMTIME,UINT);
    Open open_{}; Head prepare_{},unprepare_{},write_{}; Plain reset_{},close_{},pause_{},resume_{}; Where where_{};
    static constexpr int buffers=4;
    CRITICAL_SECTION lock{};
    HANDLE thread=nullptr,wake=nullptr;
    std::atomic<int> want{-1};
    std::atomic<unsigned> order{0};
    std::atomic<int> volume{0};                             // of 1000
    std::atomic<DWORD> alive{0};
    struct { bool on=false; double beat=0; float bpm=120; DWORD at=0; unsigned generation=0;
             int dance=-1; MotionSync sync; double samples=0; } now;
    Tune tunes[tuneCount];
    struct Song { std::wstring file,intro; char title[40]{}; bool once=false,direct=false,grouped=false; int dance=-1; };
    std::vector<Song> songs; std::vector<int> bag; int current=-1; unsigned seed=1;     // the thread's own
public:
    wchar_t folder[MAX_PATH]{},extra[MAX_PATH]{};           // EmoteMusic, and one more from the INI
    bool external=true,shuffle=true,paired=true;            // paired: skip unrelated songs
    std::atomic<int> moved{-1};                             // the dance that came with the next song
    std::atomic<int> found{0};
    char title[40]{}; std::atomic<bool> titled{false};      // what has just started, for the screen
    void (*tell)(const char*)=nullptr;
    char news[200]{}; std::atomic<bool> fresh{false};       // written by the thread, read by the game
    bool start() {
        if(thread) return true;
        wchar_t path[MAX_PATH+16]{};
        const UINT n=GetSystemDirectoryW(path,MAX_PATH);
        if(!n || n>MAX_PATH-12) return false;
        std::wcscat(path,L"\\winmm.dll");                   // not one that lies next to the game
        HMODULE m=LoadLibraryW(path);
        if(!m) return false;
        const auto get=[&](auto& f,const char* name) { const FARPROC p=GetProcAddress(m,name); std::memcpy(&f,&p,sizeof(p)); return p!=nullptr; };
        if(!get(open_,"waveOutOpen") || !get(prepare_,"waveOutPrepareHeader") || !get(unprepare_,"waveOutUnprepareHeader") || !get(write_,"waveOutWrite") ||
           !get(reset_,"waveOutReset") || !get(close_,"waveOutClose") || !get(pause_,"waveOutPause") || !get(resume_,"waveOutRestart") || !get(where_,"waveOutGetPosition")) return false;
        InitializeCriticalSection(&lock);
        wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!wake) return false;
        alive=GetTickCount();
        thread=CreateThread(nullptr,1u<<20,&Sound::enter,this,0,nullptr);
        if(thread) SetThreadPriority(thread,THREAD_PRIORITY_ABOVE_NORMAL);
        return thread!=nullptr;
    }
    // `other`: not the song that belongs to the dance but the next of all the others.
    void play(int dance,bool other=false) {
        if(!thread) return;
        EnterCriticalSection(&lock);
        moved=-1; titled=false;
        want=dance<0?-1:dance|(other?65536:0); ++order;
        LeaveCriticalSection(&lock);
        SetEvent(wake);
    }
    void stop() { play(-1); }
    void level(float v) { volume=int(std::clamp(v,0.f,1.f)*1000.f); }
    void beat() { alive=GetTickCount(); }                   // the game is running, not paused
    bool song(int dance,double& beat_,float& bpm,bool& locked,double& leadBeats) {
        if(!thread) return false;
        EnterCriticalSection(&lock);
        const auto n=now;
        LeaveCriticalSection(&lock);
        const DWORD age=GetTickCount()-n.at;
        if(!n.on || n.generation!=order || n.dance!=dance || age>400) return false;
        bpm=n.bpm; locked=n.sync.frames>0;
        if(locked) {
            // Don't advance more than one audio buffer on an old device reading.
            const double elapsed=double(std::min<DWORD>(age,45))*n.sync.hz*.001;
            beat_=n.sync.position(n.samples+elapsed);
            leadBeats=n.sync.leadBeats();
        } else beat_=n.beat+double(age)*n.bpm/60000.0;
        return true;
    }
private:
    static DWORD WINAPI enter(LPVOID p) { static_cast<Sound*>(p)->run(); return 0; }
    void say(const char* s) { if(!fresh) { std::snprintf(news,sizeof(news),"%s",s); fresh=true; } }
    static bool read(const std::wstring& path,Recording& r) {
        HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(f==INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER size{};
        bool ok=GetFileSizeEx(f,&size) && size.QuadPart>64 && size.QuadPart<60*1024*1024;
        if(ok) {
            r=Recording{};
            // The game has little memory to spare. No room, no song.
            void* room=std::malloc(std::size_t(size.QuadPart)+4u*1024*1024);
            if(room) { std::free(room); r.file.resize(std::size_t(size.QuadPart)); }
            DWORD got=0;
            ok=room && ReadFile(f,r.file.data(),DWORD(size.QuadPart),&got,nullptr) && got==DWORD(size.QuadPart) && r.open();
        }
        CloseHandle(f);
        if(!ok) r=Recording{};
        return ok;
    }
    static bool same(const std::wstring& a,const wchar_t* b) { return !_wcsicmp(a.c_str(),b); }
    // A name that the game's own font can write.
    static void label(const std::wstring& from,char* to,std::size_t size) {
        std::size_t n=0;
        for(wchar_t c:from) {
            const bool letter=(c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') || c=='-' || c=='\'';
            if(letter) { if(n+1<size) { to[n]=char(!n && c>='a' && c<='z'?c-32:c); ++n; } }
            else if(n && to[n-1]!=' ' && n+1<size) to[n++]=' ';
        }
        while(n && to[n-1]==' ') --n;
        to[n]=0;
        if(!n) std::snprintf(to,size,"Your song");
    }
    // Every WAV and MP3 in a folder and the folders in it. A folder with a
    // loop.wav, and maybe an intro.wav to go before it, is one song.
    void search(const std::wstring& where,const std::wstring& title,bool top,int depth) {
        Song pair{}; std::vector<std::wstring> inside;
        WIN32_FIND_DATAW d{};
        HANDLE f=FindFirstFileW((where+L"\\*").c_str(),&d);
        if(f==INVALID_HANDLE_VALUE) return;
        do {
            const std::wstring n=d.cFileName;
            if(n.empty() || n[0]==L'.') continue;
            if(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) { if(depth<6 && !(d.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) inside.push_back(n); continue; }
            if(n.size()<5 || (!same(n.substr(n.size()-4),L".wav") && !same(n.substr(n.size()-4),L".mp3"))) continue;
            const std::wstring bare=n.substr(0,n.size()-4),path=where+L"\\"+n;
            if(!title.empty() && same(bare,L"loop")) { pair.file=path; continue; }
            if(!title.empty() && same(bare,L"intro")) { pair.intro=path; continue; }
            bool direct=false;
            if(top) for(int j=0;j<danceCount && !direct;++j) {
                wchar_t own[40]{}; _snwprintf(own,39,L"%hs",dances[j].name);
                direct=same(bare,own);
            }
            if((!paired && !direct && !d.nFileSizeHigh && d.nFileSizeLow<100000u) || songs.size()>=2000) continue;
            Song s{}; s.file=path; s.direct=direct; label(bare,s.title,sizeof(s.title)); songs.push_back(s);
        } while(FindNextFileW(f,&d));
        FindClose(f);
        if(pair.file.empty() && !pair.intro.empty()) { pair.file.swap(pair.intro); pair.once=true; }
        if(!pair.file.empty() && songs.size()<2000) { pair.grouped=true; label(title,pair.title,sizeof(pair.title)); songs.push_back(pair); }
        for(const auto& n:inside) search(where+L"\\"+n,n,false,depth+1);
    }
    void collect() {
        if(!external) { say("Music - only the mod's own tunes, as set in the INI"); return; }
        search(folder,L"",true,0);
        if(*extra) search(extra,L"",false,0);
        std::sort(songs.begin(),songs.end(),[](const Song& a,const Song& b) {
            const int cmp=_stricmp(a.title,b.title);
            return cmp?cmp<0:a.file<b.file;
        });
        const int total=int(songs.size());
        if(paired) {
            SongIndex index;
            for(int d=0;d<danceCount;++d) index.add(dances[d].name);
            index.keepPairs(songs);
        }
        found=int(songs.size());
        char line[160];
        std::snprintf(line,sizeof(line),"Music - %d tracks, %d available, pairing=%d",total,int(songs.size()),int(paired));
        say(line);
    }
    // Everyone gets a turn before any comes back.
    const Song& next() {
        if(bag.empty()) {
            for(int i=int(songs.size())-1;i>=0;--i) bag.push_back(i);
            if(shuffle) {
                for(std::size_t i=bag.size()-1;i>0;--i) std::swap(bag[i],bag[roll()%unsigned(i+1)]);
                if(bag.size()>1 && bag.back()==current) std::swap(bag.front(),bag.back());
            }
        }
        current=bag.back(); bag.pop_back();
        return songs[std::size_t(current)];
    }
    unsigned roll() { seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return seed; }
    // A manual selection in paired mode must never consume the shuffle bag.
    bool choose(int& dance,bool other,Recording& r,Recording& lead,char* what,std::size_t size,bool& once,bool& grouped) {
        if(!external || songs.empty()) return false;
        const bool fixed=paired && !other;
        for(int tries=0;tries<(fixed?1:std::min(5,int(songs.size())));++tries) {
            const Song* choice=nullptr;
            if(fixed) {
                for(std::size_t i=0;i<songs.size();++i) if(songs[i].dance==dance) {
                    current=int(i); choice=&songs[i]; break;
                }
                if(!choice) return false;
            } else {
                choice=&next();
                if(paired && songs.size()>1 && choice->dance==dance) choice=&next();
            }
            const Song& s=*choice;
            if(!read(s.file,r)) {
                char line[160]; std::snprintf(line,sizeof(line),"Music - %s cannot be played (WAV or MP3, up to 60 MB)",s.title); say(line);
                continue;
            }
            if(!s.intro.empty() && (!read(s.intro,lead) || lead.mp3 || r.mp3 || lead.hz!=r.hz || lead.channels!=r.channels)) lead=Recording{};
            std::snprintf(what,size,"%s",s.title); once=s.once; grouped=s.grouped;
            if(paired && other) dance=s.dance;
            return true;
        }
        return false;
    }
    void run() {
        seed=GetTickCount()|1u;
        collect();
        unsigned done=0;
        while(true) {
            WaitForSingleObject(wake,INFINITE);
            while(done!=order) {
                EnterCriticalSection(&lock);
                done=order;
                const int w=want;
                LeaveCriticalSection(&lock);
                int d=w&65535; bool other=(w&65536)!=0;
                if(w>=0 && d<danceCount) while(perform(d,other,done) && done==order) other=true;
            }
        }
    }
    // True when the song was one that plays once and has come to its end.
    bool perform(int& dance,bool other,unsigned mine) {
        Recording song_,lead; char what[48]{}; bool once=false,grouped=false;
        const bool own=choose(dance,other,song_,lead,what,sizeof(what),once,grouped);
        if(mine!=order) return false;
        float bpm=dances[dance].bpm,first=0;
        MotionSync sync;
        const bool locked=own && paired && grouped && sync.bind(dances[dance],song_.hz,song_.frames(),lead.frames(),once);
        const std::int16_t* loop=nullptr; std::size_t length=0;
        int hz=rate,channels=1;
        if(own) {
            hz=song_.hz; channels=song_.channels;
            if(locked) {
                bpm=float(sync.rateBpm());
                char line[190]; std::snprintf(line,sizeof(line),
                    "Music - %s for %s, sample sync, %.4g cycles in %.4f s, intro %.3f s",
                    what,dances[dance].name,sync.cycles,double(sync.frames)/hz,double(sync.lead)/hz);
                say(line);
            } else {
                Listener ear; ear.begin(hz);
                std::vector<std::int16_t> some(std::size_t(4096*channels));
                for(long long heard=0;heard<75ll*hz && mine==order;) {
                    const int n=song_.take(some.data(),4096); if(!n) break;
                    for(int i=0;i<n;++i) ear.hear(float(some[std::size_t(i*channels)]+(channels>1?some[std::size_t(i*channels+1)]:some[std::size_t(i*channels)]))/65536.f);
                    heard+=n;
                }
                song_.rewind();
                if(mine!=order) return false;
                const Pulse p=ear.find(dances[dance].bpm);
                if(p.bpm>0) { bpm=danceable(p.bpm,dances[dance].bpm); first=p.first; }
                char line[190]; std::snprintf(line,sizeof(line),"Music - %s for %s, %.1f beats a minute, danced at %.1f",what,dances[dance].name,double(p.bpm),double(bpm));
                say(line);
            }
        } else {
            if(external && paired) {
                char line[135]; std::snprintf(line,sizeof(line),"Music - built-in tune for %s (no playable match)",dances[dance].name); say(line);
            }
            Tune& t=tunes[dances[dance].tune];
            if(t.pcm.empty()) t=compose(dances[dance].tune,tuneBpm(dances[dance].tune));
            loop=t.pcm.data(); length=t.pcm.size(); bpm=t.bpm;
        }
        WAVEFORMATEX f{};
        f.wFormatTag=WAVE_FORMAT_PCM; f.nChannels=WORD(channels); f.nSamplesPerSec=DWORD(hz); f.wBitsPerSample=16; f.nBlockAlign=WORD(channels*2); f.nAvgBytesPerSec=f.nSamplesPerSec*f.nBlockAlign;
        HWAVEOUT out=nullptr;
        if(open_(&out,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) { say("Music - no sound device free, dancing without"); return false; }
        EnterCriticalSection(&lock);
        if(mine!=order) { LeaveCriticalSection(&lock); close_(out); return false; }
        now.on=false;
        if(own) {
            if(paired && other) moved=dance;
            if(!titled) { std::snprintf(title,sizeof(title),"%s",what); titled=true; }
        }
        LeaveCriticalSection(&lock);
        const int piece=hz/22;                              // about 45 ms
        std::vector<std::int16_t> data(std::size_t(piece*channels*buffers));
        WAVEHDR head[buffers]{};
        for(int i=0;i<buffers;++i) {
            head[i].lpData=reinterpret_cast<LPSTR>(&data[std::size_t(i*piece*channels)]); head[i].dwBufferLength=DWORD(piece*channels*2);
            prepare_(out,&head[i],sizeof(WAVEHDR)); head[i].dwFlags|=WHDR_DONE;
        }
        std::size_t at=0; float gain=0; bool paused=false; int next=0;
        long long sent=0,restart=0;
        double origin=lead.hz?double((lead.end-lead.begin)/std::size_t(channels*lead.bits/8)):0.0;     // where the part begins that the beat was found in
        bool over=false,ended=false;
        while(true) {
            const bool leaving=mine!=order;
            if(leaving && gain<=.004f) break;
            const bool still=GetTickCount()-alive>220u;     // paused, loading or in a menu
            if(still!=paused) { paused=still; (paused?pause_:resume_)(out); }
            if(paused) { if(leaving) break; Sleep(15); continue; }
            if(over) {
                if(leaving) break;
                bool silent=true; for(const auto& b:head) silent&=(b.dwFlags&WHDR_DONE)!=0;
                if(silent) { ended=true; break; }
            }
            WAVEHDR& h=head[next];
            if(!over && (h.dwFlags&WHDR_DONE)) {
                auto* s=reinterpret_cast<std::int16_t*>(h.lpData);
                if(own) {
                    int n=lead.hz?lead.take(s,piece):0,tries=0;
                    if(n<piece) n+=song_.take(s+n*channels,piece-n);
                    if(n<piece && once) over=true;
                    else while(n<piece && tries++<3) { song_.rewind(); if(!locked) { restart=sent+n; origin=double(restart); } n+=song_.take(s+n*channels,piece-n); }
                    for(int i=n*channels;i<piece*channels;++i) s[i]=0;
                } else for(int i=0;i<piece;++i) { s[i]=loop[at]; if(++at>=length) at=0; }
                const float goal=leaving?0.f:float(volume.load())*.001f,step=(goal>gain?1.f:-1.f)/(float(hz)*(leaving?.18f:.10f));
                for(int i=0;i<piece;++i) {
                    if(std::fabs(goal-gain)<=std::fabs(step)) gain=goal; else gain+=step;
                    for(int c=0;c<channels;++c) s[i*channels+c]=std::int16_t(float(s[i*channels+c])*gain);
                }
                h.dwFlags&=~DWORD(WHDR_DONE);
                if(write_(out,&h,sizeof(WAVEHDR))!=MMSYSERR_NOERROR) break;     // headphones pulled out
                sent+=piece; next=(next+1)%buffers;
                continue;
            }
            MMTIME t{}; t.wType=TIME_SAMPLES;
            if(where_(out,&t,sizeof(t))==MMSYSERR_NOERROR) {
                double played=t.wType==TIME_SAMPLES?double(t.u.sample):t.wType==TIME_BYTES?double(t.u.cb)/f.nBlockAlign:t.wType==TIME_MS?double(t.u.ms)*hz*.001:-1.0;
                if(played>=0 && played>=double(restart)) {
                    EnterCriticalSection(&lock);
                    now.generation=mine; now.dance=dance; now.sync=sync; now.samples=played;
                    now.on=!leaving; now.bpm=bpm; now.at=GetTickCount(); now.beat=((played-origin)/hz-first)*bpm/60.0;
                    LeaveCriticalSection(&lock);
                }
            }
            Sleep(6);
        }
        EnterCriticalSection(&lock); now.on=false; LeaveCriticalSection(&lock);
        reset_(out);
        for(auto& h:head) unprepare_(out,&h,sizeof(WAVEHDR));
        close_(out);
        return ended;
    }
};
} // namespace em
