#pragma once
#include "DoorHapticCues.h"

namespace basa {
// Read accepted simulation state after each 60 Hz street tick, once per player.
struct StreetHapticCues {
    void reset() { *this=StreetHapticCues{}; }

    DoorPulse step(const StreetTask& task, const Grip& physical, const Person& person) {
        if (task.action!=action) {
            const StreetAction previous=action;
            reset();
            action=task.action;
            if (action==StreetAction::None) {
                if (task.lastAction!=previous) return {};
                if (task.outcome==Outcome::Dropped) return {.66f,.18f,135};
                if (task.outcome==Outcome::Success) return completion(previous);
                return {};
            }
            pressure={task.inPressureZone(physical)};
            aim={task.alignedWithTarget(physical)};
            lastMark=travelMark(task);
            lastGrindPulse=task.grindPulse;
            // Returning from the tactical map seeds state without replaying contact.
            return task.ticks<=1 ? contact(action) : DoorPulse{};
        }
        if (action==StreetAction::None) return {};
        if (action==StreetAction::Floor) {
            const float force=std::abs(task.deckForce(person,std::max(0,task.ticks-1)));
            if (force<.16f) onCrest=false;
            if (!onCrest && force>.34f) {
                onCrest=true;
                return {.20f+.42f*force,.03f,75};
            }
            return {};
        }

        if (action==StreetAction::Grinder) {
            if (lastGrindPulse==task.grindPulse) return {};
            lastGrindPulse=task.grindPulse;
            if (task.grindKind==GrindKind::Jammed) return {.79f,.54f,110};
            if (task.grindKind!=GrindKind::Cutting) return {};
            // Tooth pattern changes the mix between bass and treble motors.
            constexpr float grain[]={.20f,.70f,.40f,1.f,.32f};
            const float texture=grain[lastGrindPulse%5], speed=task.grindSpeed;
            return {.08f+.16f*texture+.09f*speed, .15f+.25f*(1.f-texture)+.13f*speed,
                    22+int(16*texture)};
        }

        const int pressureEdge=pressure.update(task.inPressureZone(physical));
        const int aimEdge=aim.update(task.alignedWithTarget(physical));
        const int mark=travelMark(task);
        const bool moved=mark>lastMark;
        lastMark=std::max(lastMark,mark);
        if (pressureEdge<0 || aimEdge<0) return {.43f,.14f,95};
        if (aimEdge>0) return {.20f,.61f,48};
        if (pressureEdge>0) return {.09f,.47f,30};
        if (moved && pressure.inside && aim.inside) return contact(action);
        return {};
    }
private:
    StreetAction action=StreetAction::None;
    HapticZone pressure,aim;
    int lastMark=0;
    unsigned lastGrindPulse=0;
    bool onCrest=false;

    static int travelMark(const StreetTask& t) {
        switch(t.action) {
          case StreetAction::Drawer: return t.progress>=.65f ? 1 : 0;
          case StreetAction::SmokeBreak: return int(t.progress*8);
          // The brush changes direction at each extremum of its angular sweep.
          case StreetAction::Screen: return int((t.progress*9.f+1.5707963f)/3.1415927f);
          default: return 0;
        }
    }
    static DoorPulse contact(StreetAction a) {
        switch(a) {
          case StreetAction::Floor: return {.17f,.04f,48};
          case StreetAction::Drawer: return {.25f,.31f,47};
          case StreetAction::Grinder: return {.08f,.13f,54};
          case StreetAction::SmokeBreak: return {.14f,.38f,25};
          case StreetAction::Screen: return {.05f,.28f,34};
          default: return {};
        }
    }
    static DoorPulse completion(StreetAction a) {
        switch(a) {
          case StreetAction::Floor: return {.33f,.49f,70};
          case StreetAction::Drawer: return {.39f,.48f,78};
          case StreetAction::Grinder: return {.10f,.20f,65};
          case StreetAction::SmokeBreak: return {.24f,.37f,55};
          case StreetAction::Screen: return {.11f,.40f,48};
          default: return {};
        }
    }
};
}
