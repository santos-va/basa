#include "../Source/Basa/StreetHapticCues.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace basa;
    Round game;
    const auto person=game.p[0];
    int lastContact=0;
    for (auto action : {StreetAction::Drawer,StreetAction::SmokeBreak,
                        StreetAction::Grinder,StreetAction::Screen}) {
        StreetHapticCues cues;
        StreetTask task;
        Grip physical;
        task.start(action);
        task.updateTool(physical);
        auto sample=[&](){return cues.step(task,physical,person);};
        auto quiet=[&](int n){for(int i=0;i<n;++i)assert(!sample().milliseconds);};
        const auto first=sample();
        assert(first.milliseconds>0 && first.milliseconds!=lastContact);
        lastContact=first.milliseconds;
        quiet(10);
        physical.leftPressure=2*task.targetPressure;
        quiet(5); // Matching the average with one unpressed trigger never scores.
        physical.leftPressure=physical.rightPressure=task.targetPressure;
        quiet(2);assert(sample().milliseconds==30);quiet(10);
        physical.orientationX=std::cos(task.targetAngle);
        physical.orientationY=std::sin(task.targetAngle);
        quiet(2);assert(sample().milliseconds==48);quiet(10);
        physical.rightPressure=0;quiet(2);
        physical.rightPressure=task.targetPressure;quiet(3);
        physical.rightPressure=0;quiet(2);assert(sample().milliseconds==95);
        physical.rightPressure=task.targetPressure;quiet(2);assert(sample().milliseconds==30);
        task.progress=.72f;assert(sample().milliseconds==first.milliseconds);
        task.progress=.04f;quiet(4);task.progress=.72f;quiet(12);
        task.finish(Outcome::Success);assert(sample().milliseconds>0);quiet(10);
        task.start(action);task.ticks=120;quiet(1); // Resume mid-action.
        task.finish(Outcome::Cancelled);quiet(10);
    }

    // Stable contact isolates travel cues from the independent angle/pressure clicks.
    for (auto action : {StreetAction::SmokeBreak,StreetAction::Grinder}) {
        StreetHapticCues hand;
        StreetTask task;
        Grip physical;
        task.start(action);
        task.targetPressure=.5f;
        physical.leftPressure=physical.rightPressure=.5f;
        physical.orientationX=1.f;
        hand.step(task,physical,person);
        int clicks=0;
        for(int mark=1;mark<=7;++mark) {
            task.progress=mark*.125f;
            if(hand.step(task,physical,person).milliseconds) ++clicks;
            assert(!hand.step(task,physical,person).milliseconds);
        }
        assert(clicks==(action==StreetAction::SmokeBreak?7:1));
    }

    StreetHapticCues cues;
    StreetTask floor;
    floor.start(StreetAction::Floor);
    Person onDeck=person;
    onDeck.x=-1.25f;onDeck.z=13;
    Grip grip;
    assert(cues.step(floor,grip,onDeck).milliseconds>0);
    floor.bass=1;
    floor.ticks=18;
    auto edge=onDeck;edge.x+=2.5f;
    assert(!cues.step(floor,grip,edge).milliseconds);
    assert(cues.step(floor,grip,onDeck).milliseconds==75);
    assert(!cues.step(floor,grip,onDeck).milliseconds);
    floor.bass=.60f;
    assert(!cues.step(floor,grip,onDeck).milliseconds);
    floor.bass=.90f;
    assert(cues.step(floor,grip,onDeck).milliseconds==75);
    floor.finish(Outcome::Dropped);
    assert(cues.step(floor,grip,onDeck).milliseconds==135);
    assert(!cues.step(floor,grip,onDeck).milliseconds);
    floor.start(StreetAction::Floor);
    cues.step(floor,grip,onDeck);
    floor.finish(Outcome::Success);assert(cues.step(floor,grip,onDeck).milliseconds==70);
    std::puts("street haptics: all object contacts, tool gestures, travel, results and deck force passed");
}
