#include "../Source/Basa/WorldHapticCues.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace basa;
    Round game;
    Pad pads[Players]{};
    auto step=[&](int first=0,int second=0){
        pads[0].keys=first;pads[1].keys=second;game.step(pads);
    };
    auto expect=[&](int slot,WorldContact expected){assert(game.contacts[slot]==expected);};
    for(auto& p:game.p){p.x=Loot[0].x;p.z=Loot[0].z;}
    step(Use,Use); // First tie is resolved in player two's favour.
    expect(1,WorldContact::ModuleTaken);expect(0,WorldContact::Blocked);
    step(Use,Use);expect(0,WorldContact::None);expect(1,WorldContact::None);

    game=Round{};for(auto& p:game.p){p.x=-3.4f;p.z=15.4f;}
    step(0,Use);expect(1,WorldContact::Hidden);
    step(Use);expect(0,WorldContact::Blocked);
    step(0,Use);expect(1,WorldContact::LeftLocker);
    step(Smoke);expect(0,WorldContact::SmokeReleased);
    step();step(Smoke);expect(0,WorldContact::None); // Cooldown

    game=Round{};game.coop=false;game.p[0].x=0;game.p[1].x=1;
    step(Stun);expect(0,WorldContact::StunDealt);expect(1,WorldContact::StunReceived);
    game=Round{};game.p[0].x=1;game.p[0].z=2;game.p[0].alert=.999f;
    step();expect(0,WorldContact::Caught);
    game=Round{};game.p[0].score=Caches;game.p[0].x=Exit.x;game.p[0].z=Exit.z;
    step(Use);expect(0,WorldContact::ExitReached);
    step(Use);expect(0,WorldContact::None);

    game=Round{};game.p[0].x=15.66f;pads[0].x=1;
    step();expect(0,WorldContact::Bump);
    step();expect(0,WorldContact::None);
    pads[0].x=-1;step();pads[0].x=1;step();step();expect(0,WorldContact::Bump);
    pads[0].x=0;game.p[0].y=.01f;game.p[0].vy=-3;step();expect(0,WorldContact::Land);
    step();expect(0,WorldContact::None);

    DoorInteraction door;
    StreetPlay street;
    Grip grips[Players]{};
    game=Round{};
    for(auto& p:game.p){p.x=DoorGeometry::CenterX;p.z=16.5f;}
    auto operate=[&](int first=0,int second=0){
        pads[0].keys=first;pads[1].keys=second;
        door.step(game,pads,grips,street);
    };
    grips[1].leftPressure=.6f;operate();
    assert(door.contacts[1]==WorldContact::PeekStart);
    operate(Use);assert(door.contacts[0]==WorldContact::Blocked);
    grips[1]={};operate();assert(door.contacts[1]==WorldContact::PeekEnd);
    operate(Use);assert(door.contacts[0]==WorldContact::Blocked);
    operate(Use);assert(door.contacts[0]==WorldContact::None);
    door.owner=1;door.stage=2;door.selectTarget();door.progress=.999f;
    grips[1].leftPressure=grips[1].rightPressure=door.targetPressure;
    grips[1].orientationX=std::cos(door.targetAngle);grips[1].orientationY=std::sin(door.targetAngle);
    operate();assert(door.contacts[1]==WorldContact::Unlocked);
    operate(Use);assert(door.contacts[0]==WorldContact::DoorOpened);
    game.p[1].z=14;
    operate();operate(Use);assert(door.contacts[0]==WorldContact::Blocked);
    game.p[1].z=16.5f;operate();operate(Use);assert(door.contacts[0]==WorldContact::DoorClosed);
    assert(worldHapticPulse(game,door,0).milliseconds>0);
    assert(worldHapticPulse(game,door,1).milliseconds==0);
    game.station=true;assert(worldHapticPulse(game,door,0).milliseconds==0);
    std::puts("world contacts: pick-up contention, lockers, smoke, reciprocal stun, capture, exit, landing, solid and shutter edges passed");
}
