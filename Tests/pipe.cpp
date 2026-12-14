#include "../Source/Basa/StreetInteraction.h"
#include <cassert>
#include <cstdio>

using namespace basa;

int main() {
    Round round;
    StreetPlay street;
    Pad pads[Players]{};
    Grip grips[Players]{};
    for (auto& player : round.p) { player.x = 5; player.z = 12; }
    auto tick = [&]() { street.step(round,pads,grips); };
    auto start = [&](int slot) {
        grips[slot].engage = true;
        tick();
        grips[slot].engage = false;
    };
    auto setMode = [&](int slot, PipeMode mode) {
        for (int i = 0; street.pipe.players[slot].mode != mode && i < 4; ++i) {
            grips[slot].pipeNext = true;
            tick();
            grips[slot].pipeNext = false;
        }
        assert(street.pipe.players[slot].mode == mode);
    };
    auto finish = [&](int slot, StreetAction expected) {
        auto& t = street.tasks[slot];
        assert(t.action == expected);
        for (int i = 0; t.action != StreetAction::None && i < 240; ++i) {
            grips[slot].leftPressure = grips[slot].rightPressure = t.targetPressure;
            grips[slot].orientationX = std::cos(t.targetAngle);
            grips[slot].orientationY = std::sin(t.targetAngle);
            if(expected==StreetAction::Grinder) {
                const float arc=.12f*i;
                grips[slot].leftStickX=grips[slot].orientationX=std::cos(arc);
                grips[slot].leftStickY=std::sin(arc);
                grips[slot].orientationY=-grips[slot].leftStickY;
            }
            tick();
        }
        assert(t.outcome == Outcome::Success && t.lastAction == expected);
        grips[slot] = {};
    };
    auto& pipe = street.pipe;
    auto& migill = pipe.players[0];
    auto& sproot = pipe.players[1];

    // Both players can approach the same pipe, but only one can spend resources at once.
    start(0);start(1);
    assert(street.tasks[1].action == StreetAction::None);
    grips[0].pipeNext = true;tick();grips[0].pipeNext = false;
    assert(migill.mode == PipeMode::Herb);
    start(0);
    assert(street.tasks[0].outcome == Outcome::Cancelled && migill.herb == 3 && pipe.oilMg == 0);
    start(0);finish(0,StreetAction::SmokeBreak);
    assert(migill.herb == 2 && pipe.oilMg == PipeState::OilPerUse && migill.highTicks == 30*Rate);
    assert(!migill.rawPending);
    start(1);finish(1,StreetAction::SmokeBreak);
    assert(sproot.herb == 2 && pipe.oilMg == PipeState::CostOilMg);

    setMode(1,PipeMode::Craft);
    const int oldHigh = sproot.highTicks;
    start(1);finish(1,StreetAction::SmokeBreak);
    assert(sproot.hash == 1 && sproot.herb == 1 && pipe.oilMg == 0 && sproot.highTicks < oldHigh);
    start(1);
    assert(street.tasks[1].action == StreetAction::None && sproot.hash == 1);
    setMode(0,PipeMode::Hash);start(0);
    assert(street.tasks[0].action == StreetAction::None);
    setMode(1,PipeMode::Hash);start(1);finish(1,StreetAction::SmokeBreak);
    assert(sproot.hash == 0 && pipe.oilMg == PipeState::OilPerUse && !sproot.rawPending);
    setMode(0,PipeMode::Herb);start(0);finish(0,StreetAction::SmokeBreak);
    assert(migill.herb == 1 && pipe.oilMg == PipeState::CostOilMg);
    setMode(0,PipeMode::Raw);start(0);finish(0,StreetAction::SmokeBreak);
    assert(pipe.oilMg == 0 && migill.rawPending && migill.highTicks == 30*Rate);

    setMode(0,PipeMode::Herb);start(0);
    assert(!pipe.canUse(0) && street.tasks[0].action == StreetAction::None && migill.herb == 1);
    for (int guard = 0; migill.highTicks > 1 && guard < 30*Rate; ++guard) tick();
    assert(migill.highTicks == 1 && migill.headacheTicks == 0 && pipe.toolRate(0) == 1.f);
    tick();
    assert(migill.highTicks == 0 && migill.headacheTicks == 15*Rate && !migill.rawPending);
    assert(pipe.toolRate(0) == .75f && pipe.toolRate(1) == 1.f && sproot.headacheTicks == 0);

    // Independent signals acknowledge one hold exactly once and use the headache time scale.
    for (auto& g : grips) g.signal = true;
    for (int i = 0; i < 23; ++i) tick();
    assert(sproot.signalTicks == 0 && migill.signalTicks == 0);
    tick();assert(sproot.signalTicks == 3*Rate && migill.signalTicks == 0);
    for (int i = 24; i < Rate; ++i) tick();
    assert(migill.signalTicks == 3*Rate);
    for (int i = 0; i <= 3*Rate; ++i) tick();
    assert(migill.signalTicks == 0 && sproot.signalTicks == 0);
    for (auto& g : grips) g.signal = false;
    tick();

    round.p[0].x = -5;round.p[0].z = 7.3f;
    start(0);
    auto& grinder = street.tasks[0];
    grips[0].leftStickX=grips[0].orientationX=1;
    tick();
    const float arc=.12f;
    grips[0].leftStickX=grips[0].orientationX=std::cos(arc);
    grips[0].leftStickY=std::sin(arc);grips[0].orientationY=-grips[0].leftStickY;
    tick();
    assert(std::abs(grinder.progress-.75f*arc/GrinderMotion::RequiredTravel)<.00001f);
    finish(0,StreetAction::Grinder);assert(migill.herb == 2);
    for (int guard = 0; migill.headacheTicks > 1 && guard < 15*Rate; ++guard) tick();
    assert(migill.headacheTicks == 1 && !pipe.canUse(0));tick();
    assert(migill.headacheTicks == 0 && pipe.canUse(0) && pipe.toolRate(0) == 1.f);

    // Menu/result simulations must not consume timer ticks or available resources.
    migill.highTicks = Rate;round.result = 3;tick();assert(migill.highTicks == Rate);
    round.result = 0;round.station = true;tick();assert(migill.highTicks == Rate);
    std::puts("pipe: shared residue, inventory, atomic crafting, two-player exclusion, phases, counter-rotation and signals passed");
}
