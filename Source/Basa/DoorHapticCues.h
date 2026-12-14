#pragma once
#include "DoorInteraction.h"

namespace basa {
struct DoorPulse {
    float low=0, high=0;
    int milliseconds=0;
};

// One state per physical lock owner. Sample at the 60 Hz simulation rate.
struct DoorHapticCues {
    void reset() { *this=DoorHapticCues{}; }

    DoorPulse step(const DoorInteraction& door, const Grip& grip) {
        if(door.owner<0 || !door.locked || door.open) {
            reset();
            return {};
        }
        const bool left=door.inPressureZone(grip.leftPressure);
        const bool right=door.inPressureZone(grip.rightPressure);
        const bool aimed=door.alignedWithTarget(grip);
        if(owner!=door.owner || stage!=door.stage) {
            owner=door.owner;
            stage=door.stage;
            // A new target can move away from a held finger. This is not a slip.
            leftZone={left};
            rightZone={right};
            aimZone={aimed};
            return {};
        }

        const int leftEdge=leftZone.update(left);
        const int rightEdge=rightZone.update(right);
        const int aimEdge=aimZone.update(aimed);
        if(leftEdge<0 || rightEdge<0 || aimEdge<0) return {.46f,.16f,105};
        if(aimEdge>0) return {.26f,.70f,52};
        if(leftEdge>0 || rightEdge>0) return {.10f,.52f,30};
        return {};
    }
private:
    struct Zone {
        bool inside=false;
        int opposingSamples=0;
        int update(bool sample) {
            if(sample==inside) {
                opposingSamples=0;
                return 0;
            }
            // Ignore momentary sensor jitter on a green-band boundary.
            if(++opposingSamples<3) return 0;
            opposingSamples=0;
            inside=sample;
            return inside ? 1 : -1;
        }
    };
    Zone leftZone, rightZone, aimZone;
    int owner=-1, stage=-1;
};
}
