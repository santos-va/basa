#pragma once

namespace basa {
// Increasing precedence for contacts on the same player's simulation tick.
enum class WorldContact {
    None, Bump, Land, PeekEnd, PeekStart, Hidden, LeftLocker, SmokeReleased, Blocked,
    ModuleTaken, DoorOpened, DoorClosed, Unlocked, StunDealt, StunReceived, Caught, ExitReached
};

struct ContactPulse { float low, high; int milliseconds; };

constexpr ContactPulse worldContactPulse(WorldContact contact) {
    switch(contact) {
        case WorldContact::Bump:          return {.20f,.06f,38};
        case WorldContact::Land:          return {.43f,.12f,78};
        case WorldContact::PeekEnd:       return {.06f,.15f,25};
        case WorldContact::PeekStart:     return {.08f,.28f,34};
        case WorldContact::Hidden:        return {.32f,.11f,62};
        case WorldContact::LeftLocker:    return {.14f,.26f,42};
        case WorldContact::SmokeReleased: return {.19f,.40f,96};
        case WorldContact::Blocked:       return {.42f,.10f,82};
        case WorldContact::ModuleTaken:   return {.12f,.58f,54};
        case WorldContact::DoorOpened:    return {.23f,.31f,64};
        case WorldContact::DoorClosed:    return {.46f,.15f,85};
        case WorldContact::Unlocked:      return {.22f,.62f,72};
        case WorldContact::StunDealt:     return {.32f,.61f,66};
        case WorldContact::StunReceived:  return {.49f,.31f,117};
        case WorldContact::Caught:        return {.55f,.17f,145};
        case WorldContact::ExitReached:   return {.32f,.52f,115};
        case WorldContact::None:          return {};
    }
    return {};
}

inline void recordContact(WorldContact& current, WorldContact event) {
    if(current<event) current=event;
}
}
