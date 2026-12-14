#pragma once

#include <algorithm>
#include <cmath>
#include "Grinder.h"
#include "SocialYard.h"
#include "StreetEnvelope.h"

namespace basa {
enum class StreetAction { None, Floor, Drawer, SmokeBreak, Grinder, Screen };
enum class Outcome { None, Success, Dropped, Cancelled };
struct StreetSpot { StreetAction action; Point position; };
inline constexpr StreetSpot StreetSpots[] = {
    {StreetAction::Floor,{-1.25f,16}}, {StreetAction::Drawer,{-5,12}},
    {StreetAction::SmokeBreak,{5,12}}, {StreetAction::Grinder,{-5,7.3f}},
    {StreetAction::Screen,{5,7.3f}}
};
struct Grip {
    float orientationX=0, orientationY=0, leftPressure=0, rightPressure=0;
    bool engage=false; // fresh press of both sticks together
    bool pipeNext=false, signal=false; // mode selection edge, partner signal level
    bool yardSearch=false, yardOffer=false;
    float leftStickX=0, leftStickY=0;
};
struct StreetTask : GrinderMotion {
    StreetAction action=StreetAction::None, lastAction=StreetAction::None;
    Outcome outcome=Outcome::None;
    float messageTime=0, targetAngle=0, targetPressure=0, requestedAngle=0, pressure=0;
    float progress=0, tilt=0, bass=0, slide=0, velocity=0, warning=0;
    int ticks=0;
    void finish(Outcome result) {
        lastAction=action;action=StreetAction::None;outcome=result;messageTime=2;
    }
    void start(StreetAction selected) {
        *this=StreetTask{};action=selected;
    }
    static float cue(float t) {
        constexpr int count=sizeof(StreetBass)/sizeof(StreetBass[0]);
        float pos=clamp(t*20.f,0.f,float(count-1));
        int a=int(pos), b=a+1<count?a+1:a;
        return (StreetBass[a]+(StreetBass[b]-float(StreetBass[a]))*(pos-a))/255.f;
    }
    static constexpr float PressureTolerance=.13f, CatchPressure=.45f;
    bool alignedWithTarget(const Grip& grip) const {
        const float angle=std::atan2(grip.orientationY,grip.orientationX);
        return std::hypot(grip.orientationX,grip.orientationY)>.3f &&
               std::abs(std::remainder(angle-targetAngle,6.2831853f))<.40f;
    }
    bool inPressureZone(const Grip& grip) const {
        const float mean=(grip.leftPressure+grip.rightPressure)*.5f;
        return std::abs(mean-targetPressure)<PressureTolerance &&
               grip.leftPressure>.06f && grip.rightPressure>.06f;
    }
    bool canCatch(const Person& p) const {
        return ticks*Dt>=3.25f && slide>.018f && p.z<=11.35f && std::abs(p.x+1.25f)<1.1f;
    }
    static float deckExposure(const Person& p) {
        return clamp((17.f-p.z)/1.4f,0,1)*clamp((2.f-std::abs(p.x+1.25f))/.7f,0,1);
    }
    float deckForce(const Person& p, int tick) const {
        return bass>.72f ? bass*std::sin(tick*Dt*5.4f)*deckExposure(p) : 0.f;
    }
    void updateFloor(Person& p,const Pad& pad,const Grip& grip) {
        const float time=ticks*Dt;
        const float spatial=deckExposure(p);
        // Reset the response at track boundaries. The sub's output and the table use the cue clock.
        if (ticks==3*Rate || ticks==11*Rate) bass=0;
        const float power=cue(time);
        bass+=(power-bass)*Dt/(power>bass?.04f:.18f);
        const float phase=time*5.4f;
        warning=cue(time+.2f)*std::sin(phase+1.08f)*spatial;
        const float shove=deckForce(p,ticks);
        tilt=clamp(tilt+(shove*3.f+pad.x*1.7f-tilt*.75f)*Dt,-1,1);
        if (std::abs(tilt)>.84f) {
            p.z=std::min(16.2f,p.z+.38f);tilt*=.46f;
        }
        // Only a sliding object resting on the deck table receives the bass excitation.
        const float drive=std::max(0.f,bass-.42f)*.265f;
        velocity=std::max(0.f,velocity+(drive-.012f-velocity*.48f)*Dt);
        slide+=velocity*Dt;
        if (canCatch(p) && grip.leftPressure>CatchPressure && grip.rightPressure>CatchPressure) finish(Outcome::Success);
        else if(slide>=1 || time>=17.f) finish(Outcome::Dropped);
    }
    void updateTool(const Grip& grip, float workRate=1.f) {
        // Distinct virtual object motions: align, steady, turn and sweep.
        switch(action) {
          case StreetAction::Drawer: targetAngle=.65f;targetPressure=.43f;break;
          case StreetAction::SmokeBreak: targetAngle=-1.38f+progress*5.1f;targetPressure=.62f;break;
          case StreetAction::Grinder:
              progress=clamp(progress+turn(grip.leftStickX,grip.leftStickY,
                                          grip.orientationX,grip.orientationY)*workRate,0,1);
              if(progress>=1) finish(Outcome::Success);
              return;
          case StreetAction::Screen: targetAngle=.95f*std::sin(progress*9.f);targetPressure=.32f;break;
          default:return;
        }
        pressure=(grip.leftPressure+grip.rightPressure)*.5f;
        requestedAngle=std::atan2(grip.orientationY,grip.orientationX);
        const bool onTarget=alignedWithTarget(grip) && inPressureZone(grip);
        progress=clamp(progress+Dt*(onTarget?.54f*workRate:-.07f),0,1);
        if (progress>=1) finish(Outcome::Success);
    }
};
struct StreetPlay {
    StreetTask tasks[Players]{};
    PipeState pipe;
    SocialYard social;
    unsigned finished[Players]{};
    StreetAction nearby(const Person& p) const {
        if(p.done || p.locker>=0 || p.stunned>0 || p.y>.35f) return StreetAction::None;
        for(const auto& spot:StreetSpots) {
            // Once on the boards lateral input controls balance. Enter with both feet on the deck.
            if(spot.action==StreetAction::Floor && std::abs(p.x-spot.position.x)>.75f) continue;
            if(dist(p.x,p.z,spot.position.x,spot.position.z)<sq(1.45f)) return spot.action;
        }
        return StreetAction::None;
    }
    void step(Round& world, Pad (&pads)[Players], const Grip (&grips)[Players]) {
        if(world.station || world.result)return;
        if(world.socialYard)social.advance(world,pipe);
        for(int i=0;i<Players;i++) {
            auto& t=tasks[i];auto& p=world.p[i];const auto& g=grips[i];
            pipe.step(i,g.signal && world.available(i));
            t.messageTime=std::max(0.f,t.messageTime-Dt);
            if(t.action==StreetAction::None) {
                const auto next=nearby(p);
                if(world.socialYard && world.available(i) && p.y<.35f) {
                    if(g.yardSearch)social.search(world,pipe,i);
                    if(g.yardOffer)social.offer(world,i);
                    if(next==StreetAction::Grinder && pipe.players[i].buds==0) {
                        if(g.engage)social.players[i].say(YardEvent::NoStock);
                        continue;
                    }
                }
                if(next==StreetAction::SmokeBreak) {
                    auto& mode=pipe.players[i].mode;
                    if(g.pipeNext) mode=PipeState::next(mode);
                    if(world.socialYard && mode!=PipeMode::Craft && !social.canSmoke(world,i)) {
                        if(g.engage)social.players[i].say(YardEvent::Refused);
                        continue;
                    }
                    if(!pipe.canUse(i)) continue;
                }
                if(!g.engage || next==StreetAction::None || tasks[1-i].action==next) continue;
                t.start(next);
            } else if(g.engage || !world.available(i)) { t.finish(Outcome::Cancelled);continue; }
            const auto doing=t.action;
            if(doing==StreetAction::Floor) {
                pads[i].keys=0;
                // The horizontal stick counters roll; forward travel remains under player control.
                t.updateFloor(p,pads[i],g);
                pads[i].x=0;
                if((p.z>=16.2f && pads[i].z>0) || (p.z<=10.75f && pads[i].z<0)) pads[i].z=0;
            } else {
                pads[i]={};t.updateTool(g,pipe.toolRate(i));
            }
            if(t.action==StreetAction::None && t.outcome==Outcome::Success) {
                if(doing==StreetAction::SmokeBreak && !pipe.complete(i)) {
                    t.outcome=Outcome::Cancelled;
                } else {
                    if(doing==StreetAction::Grinder) {
                        if(world.socialYard)--pipe.players[i].buds;
                        ++pipe.players[i].herb;
                    }
                    if(world.socialYard && doing==StreetAction::SmokeBreak && pipe.players[i].mode!=PipeMode::Craft)
                        social.smoked(world,i);
                    finished[i]|=1u<<static_cast<unsigned>(doing);
                }
            }
            ++t.ticks;
        }
    }
};
}
