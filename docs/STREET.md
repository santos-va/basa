# Night courtyard playtest

Start the Unreal build, select the courtyard and press the bottom face button or Enter. Migill starts at the entrance to the wooden deck. The tactical map (View or Tab) labels the deck and the four hand-action stations. A nearby label appears above the player's status bar. Each controller operates its own character.

## The shifting floor

Press both stick buttons together (L3 + R3) and release them to take part. Move forward along the deck with the left stick. Push it sideways to oppose the indicated roll. The arrow predicts the next shove and the bar shows the current balance. At the table, squeeze both triggers after the sub kicks in to catch the sliding item. A missed catch drops it. Return to the entrance and press the chord to retry. Repeat the chord during an activity to withdraw. The shared table supports one participant at a time.

The first three seconds use +381 for the introduction, followed by eight seconds of +383 from 26.65 s and six seconds of +369 beginning at 0.85 s, where a quiet interval gives way to strong bass. The virtual sub adds 6 dB for the +383 segment. Baked 50 ms envelope blocks use the source track's gain and interpolate at 60 Hz. The response uses 40 ms attack and 180 ms release. Table movement starts above 0.42. Shoves begin above 0.72, scaled by position on the deck. Overbalancing forces a short recovery step. Camera shake is disabled.

## Hands-on interactions

At a station, click both sticks to engage. Aim the right stick along the mint indicator and squeeze L2 and R2 to keep the white pressure marker inside the green band. The drawer uses a steady diagonal grip; the pipe follows a rotating dial. The cleaning brush follows a sweeping angle. The grinder reads the circular travel of both sticks: turn them in opposite directions to cut, or in the same direction to jam it. Either hand can lead clockwise. The object responds to progress. A completed station shows a replay mark on return. The round's module scores keep their original meaning.

Keyboard equivalent: E (Migill) or U (Sproot) engages or cancels. On the deck, use ordinary movement and hold Q or O respectively to grab. At a station, A/D or Left/Right turn the indicator. Q or O builds pressure while held and releases it gradually. No engine geometry or controller-specific system settings are required to test the logic.

## Module contracts

- Source/Basa/StreetInteraction.h owns the two tasks and per-player completion bits. StreetPlay::step takes the fixed-step round, mutable movement pads and two grip samples. It consumes incompatible inputs during a task, updates slide, balance and progress, and can move a stumbling player back on the deck. Sessions restart cleanly with the round. Station contention, interruption and timeout have explicit outcomes.
- Source/Basa/StreetHUD.cpp draws context hints, angle and pressure feedback, map labels and results. UpdateStreetProp places the animated pickup and four moving station pieces through the room's existing actor ownership. The courtyard is their only location.
- tools/build_street_cue.py reads audio/catalog.json, the three relevant analysis JSON files and source tracks. ffmpeg outputs mono PCM (24 kHz, signed 16-bit little endian) in Content/StreetCue. It also regenerates StreetEnvelope.h. A missing recording or mismatched sample count prevents a successful build. Source audio permissions are documented in audio/README.md.
- Tests/street.cpp exercises unavailable stations, exclusivity, failure, a successful floor crossing, the measured bass threshold and all four tool gestures. Compile it as standalone C++17 and run it alongside Tests/round.cpp and Tests/routes.cpp. Playing through on a physical pad remains a separate hardware check.

The pressure and angle targets, 17-second arrangement and station locations are initial tuning choices. The reference mission is described in [the sound design](SOUND.md).

## Score and props

FloorAudio.cpp reads the packaged mono PCM cue once and queues samples from the active player's fixed-step mission tick. The sound source is at the outdoor table. Leaving the activity, viewing the tactical map, pausing or ending play stops the component. Resumption starts at the current simulation sample, and a timing discontinuity greater than 120 ms resynchronizes playback. A missing or malformed clip logs a warning while the deterministic balance simulation continues. The cue is staged through DefaultGame.ini. Device volume is independent of the envelope. Playback timing at the audio device includes its output latency.

StreetToolParts.cpp adds editable-in-code local details to each moving activity prop when it is created. The tray carries its front and pull, the grinder carries a ridged lid with an index mark, the brush carries a ferrule and bristles, and the pipe has a bowl and stem. These components inherit their parent's world motion and lifetime. They require the standard UE cube, cylinder and sphere assets.

## Verification

A Linux Development package was exercised on an isolated X display at 1280 × 720. A keyboard session entered the courtyard, started the floor mission, walked to the table and caught the item, then moved to the drawer and completed the angle/pressure sequence. Both actions displayed “Виконано”. Captures are under work/street-test. The tactile orientation and pressure feel on a physical controller require playtesting. The standalone C++ test completes equivalent floor runs at 30, 60 and 120 host frames per second. It does not benchmark GPU rendering.

The wooden practice deck uses batched planks and fasteners. The table top, sliding item and subwoofer are visible next to it. The table follows the same thresholded bass pulse as the item. On this workstation the Linux evdev device advertised both thumb clicks and analog axes spanning 0–255. The local packaged audio test used SDL's disk backend at 48 kHz, captured nonzero mixed samples, silence on the tactical map and resumption at a later cue sample. This verifies the mixer output independently of listening volume.

The shutter and its two-player lock and keyhole controls are described in [Courtyard equipment room](DOOR.md).

## Street door simulation

[DoorGeometry.h](../Source/Basa/DoorGeometry.h) defines the booth footprint, entrance width and wall thickness in simulation metres. Its `hits` visitor supplies the solid strips for a closed or open door. [Round.h](../Source/Basa/Round.h) applies the same footprint to both players' axis-separated movement, patrol visibility and duel targeting. The Unreal courtyard opts in during its first simulation tick. The orbit map and the browser prototype retain their own geometry.

[DoorInteraction.h](../Source/Basa/DoorInteraction.h) owns one shared latch, one lock participant and one keyhole viewer. `step` consumes two players' sampled pads and grips plus existing street activities. It suppresses competing inputs, sets the door collision state on the round, and exposes the viewer, stick direction, stage, alignment, pressure and progress to the scene and HUD. The fixed-step simulation advances a stage only while both individual trigger pressures and right-stick aim are within tolerance. Errors reduce that stage's progress. The third stage releases the latch. A fresh action press toggles the door, subject to occupancy. A person inside or across the threshold prevents closing. Leaving the interaction zone, becoming unavailable or clicking the chord again cancels lock work. Pause and map transitions clear the viewer, preserve lock progress and require release before another held peek.

[Tests/door.cpp](../Tests/door.cpp) checks both participants, input contention, pause suppression, cancellation, individual trigger pressure, all three stages, the open passage, blocked edges, sight queries and close protection. Run it from the project root using `c++ -std=c++17 Tests/door.cpp -o /tmp/basa-door && /tmp/basa-door`.

## Feeling the courtyard

The [game design rule](START.md#правило-basa--присутність-через-дотик) applies to every interactive object. The drawer catches once partway through its travel. The pipe ticks at eighths of circular travel. The grinder sends short pulses on each simulated tooth contact; the motor mix and cadence change with tooth position and speed. Turning both sticks the same way stalls progress and produces a heavy kick. The screen brush marks changes in sweep direction. Entry into the correct grip or angle gives a click. Losing it gives a longer pulse. Steady hands can feel progress without a continuous motor buzz.

The floor transmits the local shove of a bass crest. Position on the deck matters. The catch acquires resistance when the item comes within reach, with different pulses for catching and dropping it. Both local slots can feel different objects simultaneously.

- `StreetHapticCues::step` reads one player's simulated task, physical grip and position after each fixed step. It tracks grip edges and forward travel milestones, produces bounded pulses and clears its state on interruption. It shares the simulation's grip, aim and deck predicates. A missing actuator leaves gameplay and the HUD intact.
- `Round::contacts` and `DoorInteraction::contacts` record accepted interactions for the current tick. Touches include striking a solid surface, landing, taking a module, entering or leaving a locker, discharging smoke, stun, capture and the exit. A blocked locker or shutter has its own response. The keyhole and shutter indicate contact, release, unlocking and movement. Held inputs do not repeat a settled contact.
- `WorldContact.h` maps each contact to two motor intensities and a duration. `worldHapticPulse` selects the player's native round or door event. The browser bridge exposes the round's accepted contacts for the prototype's supported gamepads.
- Each Unreal player has an independent set of cue trackers and a controller output. Gameplay input selects the active device for that slot. `UpdateTouchFeedback` applies resistance for precision tasks and releases it on ordinary touches. `StopTouchFeedback` clears both slots on interruptions or shutdown. See [the hardware adapter](DOOR.md#runtime-contract-and-checks).


## Pipe bench and aftereffect

From spawn the pipe sits at the first table on the right. The grinder sits behind the drawer in the left row. At the pipe, press D-pad right to cycle the selected action, then click L3 and R3 together. Follow the rotating guide with the right stick and use the triggers for pressure. On keyboard the mode keys are T for Migill and I for Sproot; E and U start the gesture.

One bench pipe holds the shared oil counter for the round. Both players can read the amount in fictional inventory milligrams. Each character has separate herb and crafted hash. Completing regular pipe use leaves residue; completing the two-stick milling action processes the selected material. Crafting and using the accumulated residue directly are separate, selectable actions. Cancelling leaves the ingredients in place. Starting a new round resets the inventory.

The first balance pass uses **30 seconds of active game time** for the high. Direct use of raw residue schedules a **15-second headache** when that timer expires. The player can still move and control the character during either phase. The headache slows positive tool and lock progress by 25%. A partner signal takes 1 second to send during headache, compared with 0.4 seconds ordinarily. Hold D-pad up (V / N on keyboard) to signal. The tactical map and pause freeze the timers. These durations leave time within the three-minute round to observe both the penalty and recovery.

`PipeState.h` owns bench residue, player inventories, use modes, phase clocks and signal state. `StreetPlay::step` advances the clocks, handles station contention and commits a transaction on successful completion. The native HUD presents the selected action and resulting state. The portable pipe fixture covers the round lifecycle and resource accounting.

[Inventory transactions, signal thresholds and reproducible checks](../Source/Basa/PipeState.md)

The [grinder simulation](../Source/Basa/Grinder.md) specifies stick input, angular travel, jam feedback and portable tests.

The [social courtyard module](../Source/Basa/SocialYard.md) documents the hider, finite stash inventory, guests, witness reactions, and temporary craving and tolerance effects.

### Native courtyard integration

BasaScene.cpp builds deterministic grass tufts, a gravel footpath and cross paths with instanced meshes. The amber satchel moves with the guest who deposits scarce supplies. The two-player camera shakes during a grinder jam. BasaGameMode.cpp samples both analog sticks and queues social button edges until a simulation tick consumes them. Migill can search with B and offer with C, Sproot with H and Y. D-pad down searches and D-pad left offers for either controller. A new search or social response produces a short tactile cue on the controlling pad. StreetHUD.cpp shows local searches, invitations, refusals, inventory and craving independently for each slot. See [SocialYard](../Source/Basa/SocialYard.md) for range, timing, witnesses and inventory ownership.
