#include "../Source/Basa/DoorInteraction.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace basa;
    Round world;
    DoorInteraction door;
    StreetPlay street;
    Pad pads[2]{};
    Grip grips[2]{};
    auto go=[&](){door.step(world,pads,grips,street);};
    // The spawn lane passes across the front of the room without catching the side wall.
    go();
    for(int t=0;t<115;++t) world.move(world.p[0],.08f,0);
    assert(DoorInteraction::canReach(world.p[0]));
    for(auto& p:world.p) {p.x=8;p.z=16.4f;}
    go();
    auto& p=world.p[0];
    for(int t=0;t<60;++t)world.move(p,0,-.08f);
    assert(p.z>=DoorGeometry::FrontZ+DoorGeometry::HalfWall+.32f && !world.clear(8,16.3f,8,14));
    grips[1].leftPressure=.6f;grips[1].orientationX=.7f;go();
    assert(door.peeker==1 && door.lookX==.7f && door.locked);
    grips[0].leftPressure=.5f;grips[0].engage=true;go();assert(door.peeker==1 && door.owner<0);
    grips[0].engage=false;
    grips[1]={};go();assert(door.peeker==0);
    door.suspendInput();go();assert(door.peeker==-1);
    grips[0]={};go();assert(door.peeker==-1);
    grips[0].leftPressure=.6f;go();assert(door.peeker==0);
    grips[0]={};go();
    grips[1].engage=true;go();assert(door.owner==1);
    grips[1].engage=true;go();assert(door.owner==-1);
    grips[0].engage=true;go();assert(door.owner==0);
    grips[1].engage=true;go();assert(door.owner==0);
    grips[1]={};
    for(int j=0;j<3;++j) {
        auto& g=grips[0];
        g.orientationX=std::cos(door.targetAngle);g.orientationY=std::sin(door.targetAngle);
        g.leftPressure=door.targetPressure;g.rightPressure=0;
        for(int t=0;t<50;++t)go();
        assert(door.progress==0 && door.stage==j);
        g.rightPressure=door.targetPressure;
        for(int t=0;t<48 && door.owner>=0 && door.stage==j;++t)go();
    }
    assert(!door.locked && !door.open && door.owner==-1);
    grips[0]={};
    pads[1].keys=Use;go();
    assert(door.open && world.streetDoorOpen && world.clear(8,16.3f,8,14));
    pads[1].keys=Use;go();assert(door.open);
    for(int t=0;t<32;++t)world.move(p,0,-.08f);
    assert(DoorInteraction::inside(p));
    go();pads[1].keys=Use;go();assert(door.open);
    for(int t=0;t<80;++t)world.move(p,.08f,-.08f);
    assert(p.x<9.65f && p.z>11.95f);
    p.x=8;p.z=15.8f;go();pads[1].keys=Use;go();assert(door.open);
    p.z=17;go();pads[1].keys=Use;go();assert(!door.open);
    world.station=true;assert(world.clear(8,16.3f,8,14));
    for(int t=0;t<40;++t)world.move(p,0,-.08f);
    assert(DoorInteraction::inside(p));
    // A headache slows only the affected player's positive lock progress.
    world=Round{};door=DoorInteraction{};street=StreetPlay{};
    world.p[0].x=8;world.p[0].z=16.5f;
    door.owner=0;door.selectTarget();
    pads[0]=pads[1]={};grips[0]=grips[1]={};
    grips[0].orientationX=std::cos(door.targetAngle);
    grips[0].orientationY=std::sin(door.targetAngle);
    grips[0].leftPressure=grips[0].rightPressure=door.targetPressure;
    street.pipe.players[1].headacheTicks=120;
    go();const float usual=door.progress;
    door.progress=0;street.pipe.players[0].headacheTicks=120;
    go();assert(usual>0 && std::abs(door.progress-.75f*usual)<.00001f);
    std::puts("door: two players, peek/release, lock, triggers, passage, walls, occupancy, station passed");
}
