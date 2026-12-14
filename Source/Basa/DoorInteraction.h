#pragma once
#include "StreetInteraction.h"

namespace basa {
struct DoorInteraction : DoorGeometry {
    static constexpr float PressureTolerance=.13f, AngleTolerance=.32f;
    bool locked=true, open=false;
    int owner=-1, peeker=-1, stage=0;
    float lookX=0, lookY=0, progress=0, targetAngle=0, targetPressure=0, angle=0, pressure=0;
    float pressureLeft=0, pressureRight=0;
    bool releasePeek[Players]{};
    bool useHeld[Players]{};
    WorldContact contacts[Players]{};

    static bool inside(const Person& p) {
        return p.x>LeftX && p.x<RightX && p.z>BackZ && p.z<FrontZ;
    }
    static bool canReach(const Person& p) {
        return !p.done && p.locker<0 && p.stunned<=0 && p.y<.35f &&
               std::abs(p.x-CenterX)<1.1f && p.z>=FrontZ && p.z<=FrontZ+1.55f;
    }
    static bool blocksClosing(const Person& p) {
        return inside(p) || (std::abs(p.x-CenterX)<HalfOpening+.32f &&
                              std::abs(p.z-FrontZ)<HalfWall+.32f+.08f);
    }
    void endPeek() { peeker=-1;lookX=lookY=0; }
    void suspendInput() {
        endPeek();
        for(int i=0;i<Players;++i) { releasePeek[i]=true;useHeld[i]=true; }
    }
    void cancelLock() { owner=-1;stage=0;progress=0; }
    void selectTarget() {
        constexpr float angles[]={.65f,-1.15f,2.1f}, pressures[]={.35f,.68f,.47f};
        targetAngle=angles[stage];targetPressure=pressures[stage];
    }
    bool inPressureZone(float value) const {
        return std::abs(value-targetPressure)<PressureTolerance;
    }
    bool alignedWithTarget(const Grip& g) const {
        const float inputAngle=std::atan2(g.orientationY,g.orientationX);
        return std::hypot(g.orientationX,g.orientationY)>.3f &&
               std::abs(std::remainder(inputAngle-targetAngle,6.2831853f))<AngleTolerance;
    }
    void tune(const Grip& g, float toolRate) {
        angle=std::atan2(g.orientationY,g.orientationX);
        pressureLeft=g.leftPressure;pressureRight=g.rightPressure;
        pressure=(pressureLeft+pressureRight)*.5f;
        const bool aligned=alignedWithTarget(g);
        const bool steady=inPressureZone(g.leftPressure) && inPressureZone(g.rightPressure);
        progress=clamp(progress+Dt*(aligned && steady?1.45f*toolRate:-.50f),0,1);
        if(progress<1) return;
        progress=0;
        if(stage==2) { locked=false;owner=-1; }
        else { ++stage;selectTarget(); }
    }
    void step(Round& world, Pad (&pads)[Players], Grip (&grips)[Players], const StreetPlay& street) {
        for(auto& contact:contacts) contact=WorldContact::None;
        world.hasStreetDoor=!world.station;
        if(world.station || world.result) { endPeek();return; }
        auto eligible=[&](int i){return canReach(world.p[i]) && street.tasks[i].action==StreetAction::None;};
        if(owner>=0 && !eligible(owner)) cancelLock();
        const int lastPeeker=peeker;
        const bool stillPeeking=lastPeeker>=0 && eligible(lastPeeker) && grips[lastPeeker].leftPressure>.18f;
        endPeek();
        bool toggled=false;
        for(int i=0;i<Players;++i) {
            const bool use=(pads[i].keys&Use)!=0, fresh=use && !useHeld[i];
            useHeld[i]=use;
            if(grips[i].leftPressure<=.18f) releasePeek[i]=false;
            if(!eligible(i)) continue;
            pads[i].keys &= ~Use;
            if(stillPeeking && lastPeeker!=i) {
                if(fresh || grips[i].engage) recordContact(contacts[i],WorldContact::Blocked);
                continue;
            }
            if(grips[i].engage && locked && (owner==i || owner<0)) {
                if(owner==i) cancelLock();
                else { owner=i;stage=0;progress=0;selectTarget(); }
                releasePeek[i]=true;
                grips[i].engage=false;
                pads[i]={};
                continue;
            }
            if(owner==i) {
                pads[i]={};tune(grips[i],street.pipe.toolRate(i));releasePeek[i]=true;
                if(!locked) recordContact(contacts[i],WorldContact::Unlocked);
                continue;
            }
            if(grips[i].engage && owner>=0) recordContact(contacts[i],WorldContact::Blocked);
            if(fresh && !toggled) {
                if(locked || (open && (blocksClosing(world.p[0]) || blocksClosing(world.p[1]))))
                    recordContact(contacts[i],WorldContact::Blocked);
                else {
                    open=!open;toggled=true;
                    recordContact(contacts[i],open?WorldContact::DoorOpened:WorldContact::DoorClosed);
                }
            }
        }
        world.streetDoorOpen=open;
        if(!open && owner<0) {
            for(int j=0;j<Players;++j) {
                const int i=((lastPeeker>=0?lastPeeker:0)+j)%Players;
                if(eligible(i) && !releasePeek[i] && grips[i].leftPressure>.18f) {
                    peeker=i;lookX=clamp(grips[i].orientationX,-1,1);
                    lookY=clamp(grips[i].orientationY,-1,1);pads[i]={};break;
                }
            }
        }
        if(lastPeeker!=peeker) {
            if(lastPeeker>=0) recordContact(contacts[lastPeeker],WorldContact::PeekEnd);
            if(peeker>=0) recordContact(contacts[peeker],WorldContact::PeekStart);
        }
    }
};
}
