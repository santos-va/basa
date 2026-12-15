#pragma once
#include "DoorInteraction.h"
#include "YardPlaylist.h"

namespace basa {
// Match the fixed-step simulation. Neither opening the map nor pausing advances this clock.
struct YardRadio {
    int index=0, elapsed=0;
    bool muted=false;
    const YardTrack& current() const { return YardTracks[index]; }
    void next() { index=(index+1)%YardTrackCount;elapsed=0; }
    void step() { if(++elapsed>=current().ticks) next(); }
};

struct YardAcoustics {
    float gain, cutoff;
};
inline YardAcoustics yardPath(const Round& game,Point listener,Point source) {
    // Listen through the doorway inside the room, even when the direct path hits its side wall.
    const bool indoors=listener.x>DoorGeometry::LeftX && listener.x<DoorGeometry::RightX &&
                        listener.z>DoorGeometry::BackZ && listener.z<DoorGeometry::FrontZ;
    if(indoors) return game.streetDoorOpen ? YardAcoustics{.75f,4400.f} : YardAcoustics{.40f,720.f};
    if(game.roomBetween(listener.x,listener.z,source.x,source.z)) return {.53f,1600.f};
    if(wallBetween(listener.x,listener.z,source.x,source.z,1.3f)) return {.68f,3200.f};
    return {1.f,16500.f};
}

struct YardHit {
    const char* group;
    int first, count;
    Point at;
    float height, gain;
};
struct YardSound {
    float distance[Players]{};
    int creakAfter[Players]{}, bumpAfter[Players]{}, shardsAt=-1;
    int doorAfter=0;
    static constexpr Point table={-1.25f,10.05f};
    static constexpr Point door={DoorGeometry::CenterX,DoorGeometry::FrontZ};
    static constexpr Point speaker={.30f,10.30f};

    template<class Emit>
    void step(const Round& game,const DoorInteraction& entry,const StreetPlay& street,
              const Person (&before)[Players], const StreetAction (&actions)[Players], Emit emit) {
        if(game.station || game.result) return;
        const int tick=game.tick;
        if(tick==shardsAt) {
            emit(YardHit{"glass_fall",1,4,table,.05f,.44f});
            shardsAt=-1;
        }
        for(int i=0;i<Players;++i) {
            const auto& p=game.p[i];
            const Point here={p.x,p.z};
            const bool boards=std::abs(p.x+1.25f)<1.07f && p.z>10.42f && p.z<16.58f;
            const auto& task=street.tasks[i];
            switch(entry.contacts[i]) {
                case WorldContact::DoorOpened: emit(YardHit{"door_open",1,11,door,1.f,.91f}); break;
                case WorldContact::DoorClosed: emit(YardHit{"door_close",1,12,door,1.f,.88f}); break;
                case WorldContact::Unlocked: emit(YardHit{"latch",2,1,door,1.f,.96f}); break;
                case WorldContact::PeekStart: emit(YardHit{"latch",1,1,door,1.f,.32f}); break;
                case WorldContact::Blocked:
                    if(tick>=doorAfter) {
                        emit(YardHit{"latch",3,1,door,1.f,.86f});
                        doorAfter=tick+Rate/3;
                    }
                    break;
                default:break;
            }
            if(actions[i]!=task.action) {
                if(actions[i]==StreetAction::Floor) {
                    if(task.outcome==Outcome::Dropped) {
                        emit(YardHit{"glass_break",1,7,table,.12f,1.f});
                        shardsAt=tick+9;
                    } else if(task.outcome==Outcome::Success)
                        emit(YardHit{"glass_hit",1,3,table,.97f,.7f});
                }
                if(task.action==StreetAction::Drawer)
                    emit(YardHit{"wood_creak",1,3,StreetSpots[1].position,1.f,.6f});
                if(actions[i]==StreetAction::Drawer)
                    emit(YardHit{"wood_knock",1,4,StreetSpots[1].position,.85f,.7f});
            }
            switch(game.contacts[i]) {
                case WorldContact::Hidden:emit(YardHit{"door_close",1,5,here,.9f,.62f});break;
                case WorldContact::LeftLocker:emit(YardHit{"latch",4,1,here,.9f,.72f});break;
                case WorldContact::ModuleTaken:emit(YardHit{"glass_hit",1,3,here,1.f,.57f});break;
                case WorldContact::Land:
                    if(boards)emit(YardHit{"wood_crack",1,4,here,.05f,.76f});
                    else if(before[i].vy < -7.f) emit(YardHit{"stone_break",1,3,here,p.y+.05f,.65f});
                    else emit(YardHit{"stone_fall",1,3,here,p.y+.05f,.62f});
                    break;
                case WorldContact::Bump:
                    if(tick>=bumpAfter[i]) {
                        emit(YardHit{"stone_hit",1,1,here,.45f,.48f});
                        bumpAfter[i]=tick+Rate/4;
                    }
                    break;
                default:break;
            }
            // Distance actually covered, not held keys. Reject teleports and airborne motion.
            const float stride=std::hypot(p.x-before[i].x,p.z-before[i].z);
            if(p.done || p.locker>=0 || p.vy!=0 || before[i].vy!=0 || stride>.15f || stride<.001f) {
                distance[i]=0;continue;
            }
            distance[i]+=stride;
            const float spacing=clamp(.65f+stride*6.f,.65f,1.1f);
            if(distance[i]<spacing)continue;
            distance[i]-=spacing;
            const float weight=clamp(stride*12.f,.22f,1.f);
            if(boards) {
                if(tick>=creakAfter[i]) {
                    emit(YardHit{"wood_creak",4,2,here,.05f,.35f*weight});
                    creakAfter[i]=tick+25;
                } else emit(YardHit{"wood_knock",1,4,here,.05f,.23f*weight});
            } else emit(YardHit{"stone_fall",4,6,here,p.y+.05f,.23f*weight});
        }
    }
};
}
