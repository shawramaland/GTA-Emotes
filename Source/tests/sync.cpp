// Exercises the same pair selection and sample clock used by both game builds.
#include "../Sync.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace em;
struct File { const char* title; bool direct; int dance=-1; };
int main(int argc,char** argv) {
    ownOnly();
    for(int i=1;i<argc;++i) {
        std::ifstream file(argv[i],std::ios::binary);
        const std::vector<unsigned char> bytes(std::istreambuf_iterator<char>(file),{});
        std::string name=argv[i]; name=name.substr(name.find_last_of("/\\")+1);
        name.resize(name.size()-6);
        assert(addDance(name.c_str(),bytes.data(),bytes.size()));
    }
    assert(danceCount==157);
    SongIndex list;
    std::vector<File> songs;
    for(int i=0;i<danceCount;++i) {
        list.add(dances[i].name);
        songs.push_back({dances[i].name,false});
    }
    songs.push_back({"A song with no dance",false});
    songs.push_back({"Shuffle",true});
    songs.push_back({"Shuffle Drop Extended",false});
    list.keepPairs(songs);
    assert(songs.size()==157);
    std::vector<int> counts(danceCount,0);
    for(auto& song:songs) {
        assert(song.dance>=0 && !counts[song.dance]++);
        assert(!std::strcmp(song.title,dances[song.dance].name));
        if(!std::strcmp(song.title,"Shuffle")) assert(song.direct);
    }
    assert(list.lookup("ShuffleDrop")>=ownDances);
    assert(list.lookup("salsa turns")!=list.lookup("Salsa"));
    assert(list.lookup("Jump-Twist")!=list.lookup("Jump"));
    assert(list.lookup("Twister")!=list.lookup("Twist"));
    assert(list.lookup("Robot Remix")==-1);
    SongIndex extra;
    extra.add("Dance 2"); extra.add("Dance 3"); extra.add("A B"); extra.add("A-B");
    assert(extra.lookup("dance2")==0 && extra.lookup("dance3")==1);
    assert(extra.lookup("AB")==-1 && extra.lookup("A B")==2);
    MotionSync sync;
    assert(!sync.bind(dances[0],44100,44100,0,false));
    for(int i=ownDances;i<danceCount;++i) {
        const Dance& d=dances[i];
        const int hz=44100, frames=int(std::round(d.clip->seconds*hz)),intro=hz/2;
        assert(sync.bind(d,hz,frames*2,intro,false));
        assert(sync.cycles==2 && sync.position(intro)==0);
        assert(std::abs(sync.position(0)+sync.leadBeats())<1.e-8);
        assert(std::abs(sync.position(intro+200.*frames)-200.*d.beats)<1.e-7);
        assert(!sync.bind(d,hz,frames+frames/4,0,false));
        assert(!sync.bind(d,hz,0,0,false));
        assert(sync.bind(d,hz,frames,0,true));
        assert(sync.position(2.*frames)<d.beats && sync.position(2.*frames)>d.beats-.001);
    }
    std::cout<<"PASS: 157 distinct names, direct file priority, 133 clip clocks, intros and repeats.\n";
}
