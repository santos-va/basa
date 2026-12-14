#pragma once

#include <algorithm>
#include <cmath>

namespace basa {
enum class GrindKind { Idle, Cutting, Jammed };

// Both shafts must travel. Signed arcs are measured around the stick centre,
// independent of the direction the stick happened to point when picked up.
struct GrinderMotion {
    static constexpr float Turn = 6.283185307f, RequiredTravel = 1.5f*Turn;
    GrindKind grindKind=GrindKind::Idle;
    float grindSpeed=0, leftAngle=0, rightAngle=0;
    unsigned grindPulse=0;

    float turn(float lx,float ly,float rx,float ry) {
        if (std::hypot(lx,ly)<.42f || std::hypot(rx,ry)<.42f) {
            tracking=false;
            rest();
            return 0;
        }
        const float left=std::atan2(ly,lx), right=std::atan2(ry,rx);
        if (!tracking) {
            tracking=true;
            leftAngle=left; rightAngle=right;
            return 0;
        }
        const float dl=std::remainder(left-leftAngle,Turn), dr=std::remainder(right-rightAngle,Turn);
        leftAngle=left; rightAngle=right;
        ++sampleTicks;
        if (cooldown>0) --cooldown;
        if (std::abs(dl)>.95f || std::abs(dr)>.95f) {
            rest(); // Re-anchor a discontinuous sample without crediting its jump.
            return 0;
        }
        leftTravel+=dl; rightTravel+=dr;
        const float travel=std::min(std::abs(leftTravel),std::abs(rightTravel));
        if (travel<.035f) {
            if (sampleTicks>=6) rest();
            return 0;
        }
        const auto next=leftTravel*rightTravel<0 ? GrindKind::Cutting : GrindKind::Jammed;
        grindSpeed=std::min(1.f,travel*60.f/(sampleTicks*8.f));
        toothTravel+=travel;
        const float spacing=next==GrindKind::Jammed ? .80f : .32f;
        if ((next!=grindKind || toothTravel>=spacing) && cooldown==0) {
            ++grindPulse;
            toothTravel=0;
            cooldown=next==GrindKind::Jammed ? 9 : 3;
        }
        grindKind=next;
        leftTravel=rightTravel=0;
        sampleTicks=0;
        return next==GrindKind::Cutting ? travel/RequiredTravel : 0;
    }
private:
    bool tracking=false;
    int sampleTicks=0,cooldown=0;
    float leftTravel=0,rightTravel=0,toothTravel=0;
    void rest() {
        grindKind=GrindKind::Idle;
        grindSpeed=leftTravel=rightTravel=toothTravel=0;
        sampleTicks=0;
    }
};
}
