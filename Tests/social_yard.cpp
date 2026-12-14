#include "../Source/Basa/StreetInteraction.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace basa;
    YardPlayer replay;
    replay.say(YardEvent::Empty);
    replay.say(YardEvent::Empty);
    assert(replay.eventSerial==2 && replay.event==YardEvent::Empty);
    Round game;
    game.socialYard=true;
    game.patrol();
    StreetPlay street;
    Pad pads[Players]{};
    Grip grips[Players]{};
    auto step=[&](){street.step(game,pads,grips);game.step(pads);};
    auto& yard=street.social;
    auto& inv=street.pipe.players[0];
    auto place=[&](Point q){game.p[0].x=q.x;game.p[0].z=q.z;};
    place(SocialYard::Spots[0]);
    game.p[1]=game.p[0];
    grips[0].yardSearch=grips[1].yardSearch=true;
    step();
    assert(yard.stock[0]==0 && inv.buds==1 && inv.herb==1 && street.pipe.players[1].buds==0);
    assert(yard.players[0].event==YardEvent::Found && yard.players[1].event==YardEvent::Empty);
    grips[0]=grips[1]={};
    for(int t=0;t<72*Rate;++t) {
        // The entire route is walkable with the native wall footprint.
        game.hasStreetDoor=true;
        const auto h=game.bots[0];
        assert(!game.roomBlocks(h.x,h.z));
        for(auto& b:Map) assert(!inside(b,h.x,h.z,.2f));
        game.p[0].x=game.bots[1].x;game.p[0].z=game.bots[1].z;
        step();
        assert(game.p[0].alert==0 && game.p[0].shield==0 && game.target(0)==-1);
    }
    assert(yard.stock[0]==0 && yard.stock[1]==1 && yard.stock[2]==1);
    place(StreetSpots[3].position);
    grips[0].engage=true;step();grips[0].engage=false;
    assert(street.tasks[0].action==StreetAction::Grinder);
    // Verify atomic conversion independently of gesture sampling (covered in grinder.cpp).
    street.tasks[0].finish(Outcome::Cancelled);
    assert(inv.buds==1 && inv.herb==1);
    grips[0].engage=true;step();grips[0].engage=false;
    for(int t=0;t<400 && street.tasks[0].action==StreetAction::Grinder;++t) {
        const float angle=t*.12f;
        grips[0].leftStickX=std::cos(angle);grips[0].leftStickY=std::sin(angle);
        grips[0].orientationX=std::cos(-angle);grips[0].orientationY=std::sin(-angle);
        step();
    }
    assert(street.tasks[0].outcome==Outcome::Success && inv.buds==0 && inv.herb==2);
    grips[0].engage=true;step();grips[0].engage=false;
    assert(street.tasks[0].action==StreetAction::None && yard.players[0].event==YardEvent::NoStock);

    place(StreetSpots[2].position);
    assert(yard.nearbyGuest(game,0)==1 && yard.players[0].angryTicks==0);
    auto smoke=[&](){
        grips[0].engage=true;step();grips[0].engage=false;
        auto& task=street.tasks[0];
        assert(task.action==StreetAction::SmokeBreak);
        for(int i=0;i<300 && task.action!=StreetAction::None;++i) {
            grips[0].orientationX=std::cos(task.targetAngle);
            grips[0].orientationY=std::sin(task.targetAngle);
            grips[0].leftPressure=grips[0].rightPressure=task.targetPressure;
            step();
        }
        assert(task.action==StreetAction::None && task.outcome==Outcome::Success);
        grips[0]={};
    };
    grips[0].yardOffer=true;step();grips[0].yardOffer=false;
    assert(yard.players[0].event==YardEvent::Accepted && yard.players[0].inviteGuest==1);
    smoke();
    assert(yard.players[0].event==YardEvent::Shared && yard.players[0].inviteGuest==-1 && inv.herb==1);
    smoke();
    assert(yard.players[0].event==YardEvent::Offended && !yard.canSmoke(game,0) && yard.players[0].tolerance==2);
    grips[0].yardOffer=true;step();grips[0].yardOffer=false;
    assert(yard.players[0].event==YardEvent::Refused && yard.players[0].inviteGuest==-1);
    grips[0].engage=true;step();grips[0].engage=false;
    assert(street.tasks[0].action==StreetAction::None && inv.herb==0);
    for(int t=0;t<12*Rate;++t)step();
    assert(yard.canSmoke(game,0));
    // Walls or smoke between actor and guest prevent social observation.
    game.fog[0]={game.p[0].x,game.p[0].z,4};
    assert(yard.nearbyGuest(game,0)==-1);
    yard.smoked(game,0);
    assert(yard.players[0].angryTicks==0 && !yard.players[0].craving());
    for(int t=0;t<38*Rate;++t) step();
    assert(yard.players[0].craving() && inv.distracted && street.pipe.toolRate(0)<1.f);
    assert(!yard.players[1].craving() && !street.pipe.players[1].distracted);
    for(int t=0;t<150*Rate;++t) {
        // Fresh isolated time advances after normal round completion.
        yard.advance(game,street.pipe);
    }
    assert(yard.players[0].tolerance==0 && !yard.players[0].craving());
    std::puts("social yard: peaceful walk, deposits, finite stock, consent, witnesses, refusal, urge and recovery passed");
}
