#include "../Source/Basa/DoorHapticCues.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace basa;
    DoorInteraction door;
    door.owner=0;
    door.selectTarget();
    Grip grip;
    DoorHapticCues cues;
    auto sample=[&](){return cues.step(door,grip);};
    auto quiet=[&](int count){
        for(int i=0;i<count;++i) assert(sample().milliseconds==0);
    };
    auto transition=[&](){
        quiet(2);
        return sample();
    };

    quiet(1);
    grip.leftPressure=door.targetPressure;
    const auto leftClick=transition();
    assert(leftClick.milliseconds>0 && leftClick.high>leftClick.low);
    quiet(60);
    grip.rightPressure=door.targetPressure;
    assert(transition().milliseconds==leftClick.milliseconds);

    // Noise from a resting finger at the upper boundary must not chatter.
    for(int i=0;i<20;++i) {
        grip.leftPressure=door.targetPressure+DoorInteraction::PressureTolerance+.001f;
        quiet(2);
        grip.leftPressure=door.targetPressure+DoorInteraction::PressureTolerance-.001f;
        quiet(2);
    }
    grip.leftPressure=1;
    const auto exitBuzz=transition();
    assert(exitBuzz.low>exitBuzz.high && exitBuzz.milliseconds>leftClick.milliseconds);
    quiet(60);

    grip.orientationX=.2f*std::cos(door.targetAngle);
    grip.orientationY=.2f*std::sin(door.targetAngle);
    quiet(4);
    grip.orientationX=std::cos(door.targetAngle);
    grip.orientationY=std::sin(door.targetAngle);
    const auto aimClick=transition();
    assert(aimClick.high>leftClick.high && aimClick.milliseconds<exitBuzz.milliseconds);
    grip.orientationX=0;grip.orientationY=0;
    assert(transition().milliseconds==exitBuzz.milliseconds);

    // Re-targeting an already-held input is silent, including across angle wrap.
    ++door.stage;door.selectTarget();door.targetAngle=3.12f;
    grip.orientationX=std::cos(-3.12f);
    grip.orientationY=std::sin(-3.12f);
    assert(door.alignedWithTarget(grip));
    quiet(4);
    door.owner=1;quiet(4);
    door.locked=false;quiet(4);
    door.locked=true;grip.rightPressure=0;quiet(4);
    cues.reset();quiet(4);
    std::puts("door haptics: independent entry, aim, slip, jitter, held input and owner/stage reset passed");
}
