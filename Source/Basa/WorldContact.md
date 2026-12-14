# World contact feedback

`WorldContact.h` defines the vocabulary of confirmed contacts and their low-frequency amplitude, high-frequency amplitude and duration in milliseconds. It has no engine or standard library dependencies and is shared by the native and WebAssembly simulations.

`Round::step` emits one contact per player in `Round::contacts`. Modules, hiding, leaving a locker, smoke, the gate, hitting and receiving a stun, capture and blocked object use follow the actual state changes or denied commands. Simultaneous grabs respect the round's usual tie resolution. A player pressing into a solid receives a short bump on first contact. Holding that direction stays quiet until they release or move free. Landings follow a downward velocity of more than 1.8 m/s arrested by the floor. Grounded walking is quiet. These observations leave scoring, collision and action rules intact.

`DoorInteraction::step` records shutter contacts in its own two slots. These cover beginning and ending a peek, releasing the latch, opening, closing and a blocked attempt. The lock's continuous angle and pressure signals come from its separate cue detector.

`worldHapticPulse(round, door, slot)` in `WorldHapticCues.h` combines the two confirmed contacts of the just-completed tick for a valid local slot (0 or 1). The event listed later in the enum takes priority if several occur together, so a pickup overrides a bump and a capture overrides a pickup. The function returns zero duration for an idle player and never writes to the controller. The host routes the result to the owning local input device. Sample once per advanced simulation tick; displaying the same frame again must leave the motors alone.

From the project root, run `c++ -std=c++17 Tests/world_haptics.cpp -o /tmp/basa-world-haptics && /tmp/basa-world-haptics`. It covers simultaneous grabs, the locker, cooldowns, duel stun, capture, gate, hard landing, sustained contact and occupied shutters. See the [project wiki](../../wiki/README.md) and [door controls](../../docs/DOOR.md).
