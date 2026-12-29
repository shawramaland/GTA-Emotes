#pragma once
#include "Dances.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace em {
inline std::string trackKey(const char* title, bool compact=true) {
    std::string key;
    for(;*title;++title) {
        char c=*title;
        if(c>='A' && c<='Z') c=char(c-'A'+'a');
        if(!compact || (c>='a' && c<='z') || (c>='0' && c<='9')) key+=c;
    }
    return key;
}
// Cache names once when scanning. A short name never owns a longer title.
// A collision after removing punctuation is ambiguous, so leave it unassigned.
struct SongIndex {
    struct Name { std::string literal,key; };
    std::vector<Name> names;
    void add(const char* label) { names.push_back({trackKey(label,false),trackKey(label)}); }
    int lookup(const char* title) const {
        const std::string literal=trackKey(title,false),key=trackKey(title);
        if(key.empty()) return -1;
        for(int pass=0;pass<2;++pass) {
            const auto& query=pass==0?literal:key;
            int hit=-1;
            for(std::size_t i=0;i<names.size();++i) {
                if(query!=(pass==0?names[i].literal:names[i].key)) continue;
                if(hit>=0) return -1;
                hit=int(i);
            }
            if(hit>=0) return hit;
        }
        return -1;
    }
    template<class Song> void keepPairs(std::vector<Song>& songs) const {
        const int total=int(songs.size());
        std::vector<int> choice(names.size(),-1);
        for(int i=0;i<total;++i) {
            Song& s=songs[std::size_t(i)];
            s.dance=lookup(s.title);
            if(s.dance<0) continue;
            int& best=choice[std::size_t(s.dance)];
            const auto priority=[&](const Song& entry) {
                return entry.direct?3:trackKey(entry.title,false)==names[std::size_t(s.dance)].literal?2:1;
            };
            if(best<0 || priority(s)>priority(songs[std::size_t(best)])) best=i;
        }
        std::vector<Song> matches;
        for(int i=0;i<total;++i) {
            Song& s=songs[std::size_t(i)];
            if(s.dance>=0 && choice[std::size_t(s.dance)]==i) matches.push_back(std::move(s));
        }
        songs.swap(matches);
    }
};
// For a matching WAV loop, keep the move on the output device's sample
// timeline, including after the loop repeats. Other songs use beat detection.
struct MotionSync {
    int hz=0,frames=0,lead=0,beats=0;
    bool once=false;
    double cycles=0;
    bool bind(const Dance& dance,int rate,int count,int intro,bool oneShot) {
        *this=MotionSync{};
        if(!dance.clip || rate<=0 || count<=0 || intro<0) return false;
        const double seconds=dance.clip->seconds;
        if(!(seconds>0) || !std::isfinite(seconds) || dance.beats<1) return false;
        const double ratio=double(count)/rate/seconds;
        const double repeats=oneShot?1.:std::round(ratio);
        // A folder named for a dance can hold any custom track. Avoid forcing
        // an unrelated length onto a clip, even when its title is an exact match.
        if(repeats<1 || repeats>32 || std::abs(repeats/ratio-1.)>.03) return false;
        hz=rate; frames=count; lead=intro; beats=dance.beats; once=oneShot;
        cycles=repeats;
        return true;
    }
    double rateBpm() const { return frames?60.*hz*cycles*beats/frames:0.; }
    double position(double played) const {
        const double value=(played-lead)*cycles*beats/frames;
        return once?std::min(value,beats-0.0001):value;
    }
    double leadBeats() const { return frames?double(lead)*cycles*beats/frames:0.; }
};

// Optional non-looping opening movements end exactly at the regular first pose.
struct Opening {
    Clip clip;
    bool read(const unsigned char* p,std::size_t bytes) {
        if(bytes<6 || std::memcmp(p,"EMI1",4)) return false;
        const int n=int(p[4])+256*int(p[5]);
        if(n<4 || n>4000 || bytes!=6+std::size_t(n)*Clip::numbers*2) return false;
        clip.keys=n; clip.beats=1; clip.data.resize(std::size_t(n)*Clip::numbers);
        for(std::size_t i=0;i<clip.data.size();++i)
            clip.data[i]=std::int16_t(unsigned(p[6+2*i]) | (unsigned(p[7+2*i])<<8));
        return true;
    }
    Pose at(double fraction) const {
        const float u=float(std::clamp(fraction,0.,1.));
        return clip.at(u*float(clip.keys-1)/float(clip.keys));
    }
};
} // namespace em
