#include "../Source/Basa/StreetHapticCues.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace basa;
    StreetTask mill;
    StreetHapticCues cues;
    Grip grip;
    Person person{};
    mill.start(StreetAction::Grinder);
    auto sample=[&](float left,float right,float radius=1.f) {
        grip.leftStickX=radius*std::cos(left); grip.leftStickY=radius*std::sin(left);
        grip.orientationX=std::cos(right); grip.orientationY=std::sin(right);
        mill.updateTool(grip); ++mill.ticks;
        return cues.step(mill,grip,person);
    };
    float l=3.12f,r=-2.3f;
    sample(l,r);
    for(int i=0;i<60;++i) {
        l+=.11f; sample(l,r);
        assert(mill.progress==0 && mill.grindKind==GrindKind::Idle);
    }
    int jamPulses=0;
    for(int i=0;i<40;++i) {
        l+=.11f;r+=.09f;
        const auto pulse=sample(l,r);
        if(pulse.milliseconds) {
            assert(pulse.low>.7f && pulse.milliseconds>=100);
            ++jamPulses;
        }
        assert(mill.progress==0 && mill.grindKind==GrindKind::Jammed);
    }
    assert(jamPulses>=2 && jamPulses<=5);
    float minHigh=1,maxHigh=0;
    int cuttingPulses=0;
    for(int i=0;i<45;++i) {
        l-=.12f; r+=.09f;
        const auto pulse=sample(l,r);
        assert(mill.grindKind==GrindKind::Cutting);
        if(pulse.milliseconds) {
            assert(pulse.low<.4f && pulse.milliseconds<50);
            minHigh=std::min(minHigh,pulse.high);maxHigh=std::max(maxHigh,pulse.high);
            ++cuttingPulses;
        }
    }
    assert(cuttingPulses>=4 && maxHigh-minHigh>.1f);
    assert(std::abs(mill.progress-45*.09f/GrinderMotion::RequiredTravel)<.0001f);
    const float stored=mill.progress;
    // A re-centred thumb or instantaneous flip cannot advance the mechanism.
    sample(0,0,.2f);sample(1,-1);sample(3,-3);
    assert(mill.progress==stored);
    for(int i=0;i<90;++i) sample(1+(i%2)*.01f,-1-(i%2)*.01f);
    assert(mill.progress==stored);
    l=1;r=-1;
    for(int i=0;i<100 && mill.action!=StreetAction::None;++i) {
        l+=.12f;r-=.1f;
        sample(l,r);
    }
    assert(mill.outcome==Outcome::Success);

    // Low render rates can deliver duplicate samples to the fixed step.
    for(int stride:{1,2,4}) {
        GrinderMotion g;
        float actual=0;
        for(int tick=0;tick<=120;++tick) {
            const float arc=.06f*(tick-tick%stride);
            actual+=g.turn(std::cos(arc),std::sin(arc),std::cos(-arc),std::sin(-arc));
        }
        assert(std::abs(actual-7.2f/GrinderMotion::RequiredTravel)<.001f);
    }
    std::puts("grinder: both directions, jam lockout, grain pulses, dead zone, noisy holds, wrap and sample rates passed");
}
