#pragma once
#include "DoorHapticCues.h"

namespace basa {
// Consume once per completed simulation tick after both the door and round advance.
inline DoorPulse worldHapticPulse(const Round& round,const DoorInteraction& door,int slot) {
    auto event=round.contacts[slot];
    if(!round.station) recordContact(event,door.contacts[slot]);
    const auto pulse=worldContactPulse(event);
    return {pulse.low,pulse.high,pulse.milliseconds};
}
}
