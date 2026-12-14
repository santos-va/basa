#include "../Source/Basa/StreetInteraction.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace basa;
    Round game;
    StreetPlay street;
    auto edge=game.p[0]; edge.x+=1.3f;
    assert(street.nearby(edge)==StreetAction::None);
    edge.x-=.62f; assert(street.nearby(edge)==StreetAction::Floor);
    Pad pads[2]{};
    Grip grips[2]{};
    grips[0].engage=true;
    street.step(game,pads,grips);
    assert(street.tasks[0].action==StreetAction::Floor);
    game.p[1]=game.p[0];
    grips[0].engage=false;
    grips[1].engage=true;
    street.step(game,pads,grips);
    assert(street.tasks[1].action==StreetAction::None);
    grips[1].engage=false;
    for(int i=0;i<17*Rate+3;++i) street.step(game,pads,grips);
    assert(street.tasks[0].outcome==Outcome::Dropped);
    assert(!street.finished[0]);
    grips[0].engage=true;
    street.step(game,pads,grips); grips[0].engage=false;
    float peak=0; bool crossed=false;
    for(int i=0;i<17*Rate && street.tasks[0].action!=StreetAction::None;++i) {
        auto& t=street.tasks[0];
        pads[0].z=-.24f; pads[0].x=-t.tilt;
        grips[0].leftPressure=grips[0].rightPressure=(i>5*Rate)?1.f:0.f;
        street.step(game,pads,grips); game.step(pads);
        peak=std::max(peak,t.bass);crossed|=game.p[0].z<11.36f;
    }
    assert(crossed && peak>.72f && street.tasks[0].outcome==Outcome::Success);
    assert(street.finished[0]&(1u<<static_cast<unsigned>(StreetAction::Floor)));
    for(auto spot:StreetSpots) {
        if(spot.action==StreetAction::Floor)continue;
        game.p[0].x=spot.position.x;game.p[0].z=spot.position.z;
        grips[0]={};grips[0].engage=true; street.step(game,pads,grips);grips[0].engage=false;
        auto& t=street.tasks[0];
        for(int i=0;i<30;++i)street.step(game,pads,grips);
        assert(t.progress==0 && t.action==spot.action);
        for(int i=0;i<180 && t.action!=StreetAction::None;i++){
            grips[0].orientationX=std::cos(t.targetAngle);grips[0].orientationY=std::sin(t.targetAngle);
            grips[0].leftPressure=grips[0].rightPressure=t.targetPressure;
            if(spot.action==StreetAction::Grinder) {
                const float arc=i*.12f;
                grips[0].leftStickX=grips[0].orientationX=std::cos(arc);
                grips[0].leftStickY=std::sin(arc);
                grips[0].orientationY=-grips[0].leftStickY;
            }
            street.step(game,pads,grips);
        }
        assert(t.outcome==Outcome::Success && (street.finished[0]&(1u<<static_cast<unsigned>(spot.action))));
    }
    game.station=true; grips[0].engage=true;street.step(game,pads,grips);
    assert(street.tasks[0].action==StreetAction::None);
    // Resampling the same held controls at 30, 60 and 120 fps must preserve the outcome.
    for (int fps:{30,60,120}) {
        Round w; StreetPlay session; int steps=0; double accumulator=0.;
        for(int frame=0;frame<fps*8;++frame) {
            accumulator+=1./fps;
            while(accumulator+1.e-10>=1./Rate) {
                Grip g[2]{};Pad input[2]{};
                g[0].engage=steps==0;
                input[0].z=-.24f;
                g[0].leftPressure=g[0].rightPressure=steps>Rate*5?1.f:0.f;
                session.step(w,input,g);w.step(input);++steps;
                accumulator-=1./Rate;
            }
        }
        assert(steps==Rate*8 && session.tasks[0].outcome==Outcome::Success);
    }
    game.station=false;
    game.p[0].x=-5;game.p[0].z=12;
    grips[0]={};grips[0].engage=true;
    street.step(game,pads,grips);assert(street.tasks[0].action==StreetAction::Drawer);
    street.step(game,pads,grips);assert(street.tasks[0].outcome==Outcome::Cancelled);
    std::printf("Street interactions passed, strongest measured deck response %.3f\n",peak);
}
