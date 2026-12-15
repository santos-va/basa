#include "../Source/Basa/YardSound.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>

using namespace basa;

int main() {
    YardRadio radio;
    assert(radio.current().id==381 && YardTrackCount==9);
    for(const auto& track:YardTracks) {
        assert(radio.current().id==track.id && radio.elapsed==0);
        for(int i=1;i<track.ticks;++i)radio.step();
        assert(radio.current().id==track.id && radio.elapsed==track.ticks-1);
        radio.step();
    }
    assert(radio.current().id==381 && radio.elapsed==0);
    radio.muted=true;
    radio.next();
    assert(radio.current().id==383 && radio.muted);
    Round game;
    game.hasStreetDoor=true;
    const auto direct=yardPath(game,{0,16},YardSound::speaker);
    const auto outside=yardPath(game,{-7,2},YardSound::speaker);
    const auto closed=yardPath(game,{8,13},YardSound::speaker);
    game.streetDoorOpen=true;
    const auto open=yardPath(game,{8,13},YardSound::speaker);
    assert(direct.gain>outside.gain && open.gain>closed.gain);
    assert(open.cutoff>closed.cutoff && closed.cutoff==720.f);

    YardSound foley;
    DoorInteraction door;
    StreetPlay street;
    Pad pads[Players]{};
    Grip grips[Players]{};
    std::vector<YardHit> hits;
    auto emit=[&](YardHit hit){hits.push_back(hit);};
    auto step=[&]{
        const Person before[]={game.p[0],game.p[1]};
        const StreetAction actions[]={street.tasks[0].action,street.tasks[1].action};
        Pad input[]={pads[0],pads[1]};
        door.step(game,input,grips,street);
        street.step(game,input,grips);
        game.step(input);
        foley.step(game,door,street,before,actions,emit);
    };
    auto count=[&](const char* group){
        int n=0;
        for(auto hit:hits)if(!std::strcmp(hit.group,group))++n;
        return n;
    };
    for(int i=0;i<60;++i)step();
    assert(hits.empty());
    pads[0].z=-1; pads[1].z=-1;
    for(int i=0;i<60;++i)step();
    assert(count("wood_creak")==2 && count("wood_knock")==2 && count("stone_fall")==4);
    pads[0]={};pads[1]={};
    hits.clear();
    pads[0].keys=Jump;
    for(int i=0;i<60;++i)step();
    assert(count("wood_crack")==1);
    game.p[0].x=8;game.p[0].z=16.5f;
    pads[0].keys=Use;
    for(int i=0;i<30;++i)step();
    assert(count("latch")==1 && hits.back().first==3);
    pads[0].keys=0;step();
    door.locked=false;pads[0].keys=Use;step();
    assert(count("door_open")==1 && door.open);
    pads[0].keys=0;step();pads[0].keys=Use;step();
    assert(count("door_close")==1 && !door.open);
    hits.clear();
    game.p[0].x=-1.25f;game.p[0].z=16;
    pads[0]={};grips[0].engage=true;step();grips[0]={};
    assert(street.tasks[0].action==StreetAction::Floor);
    for(int i=0;i<18*Rate;++i)step();
    assert(count("glass_break")==1 && count("glass_fall")==1);
    hits.clear();
    game.station=true;
    for(int i=0;i<Rate;++i){pads[0].z=-1;step();}
    assert(hits.empty());
    std::puts("Yard audio: playlist, occlusion, two walkers, landing, lock, open/close, glass and station OK");
}
