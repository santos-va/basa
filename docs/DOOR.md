# Courtyard equipment room

On the courtyard tactical map, find **Двері** to the right of **Підлога пливе**. From the starting positions, walk right along the front of the deck to the amber strip on the street-facing side of the shutter. Either character can use the door.

| Action | Controller | Migill | Sproot |
|---|---|---|---|
| Look through the closed lock | Hold L2 | Hold Q | Hold O |
| Aim while looking | Right stick | WASD | Arrow keys |
| Start or cancel unlocking | Click L3 and R3 together | E | U |
| Match the white needle to the mint guide | Right stick | A/D to rotate | Left/right to rotate |
| Hold both pressure markers inside the mint zones | L2 and R2 independently | Hold/release Q | Hold/release O |
| Open or close after unlocking | Square / west face button | F | J |

Release the peek control to resume movement. Complete three consecutive lock positions. The percentage tracks the current position. Canceling resets the sequence. Unlocking leaves the shutter closed until someone operates it. Both players must clear the room and the threshold before it can close again.

## Native HUD contract

- `ABasaHUD::DrawDoorHUD` in `Source/Basa/DoorHUD.cpp` reads the current slot, camera render target and fixed-step door state from the game mode. It draws into the slot's own area above the regular footer. Returning true claims the space normally used for nearby street tasks. The function only writes canvas draws.
- The lens samples the center of the live 384 × 256 camera target through a circular mask. The opaque surround keeps the aperture visible. With no valid target the lens stays dark. The lock overlay shows the required and actual angle, left and right pressure, and per-stage progress.
- `ABasaHUD::DrawStreetHUD` in `Source/Basa/StreetHUD.cpp` labels the doorway on the map and dispatches each player panel in normal courtyard play. Lobby, pause and results use the existing modal screens. The tactical map displays the location label without the camera feed.
- `ABasaHUD::DrawHUD` in `Source/Basa/BasaGameMode.cpp` suppresses a covered interior's player marker. Opening the room restores the marker.

## Native scene contract

`BasaScene.cpp` calls `ABasaGameMode::BuildStreetDoor` on courtyard construction and `SyncStreetDoor` during scene synchronization. `DoorScene.cpp` reads the shared `DoorGeometry` dimensions, lock state, current peeker, aim and round tick. It builds the shutter, low wall outline, cover and interior rack. Opening removes the upper cover and displays the same moving equipment on the shared cameras. Character movement restrictions come from `Round`.

With the room closed, its interior primitives render exclusively in scene captures. A work light on a separate lighting channel illuminates the rack while leaving the street unaffected. Interior meshes cast no shadows and do not participate in ray tracing or distance-field lighting. A show-only camera sits just inside the lock. It renders the actual rack and slider to a lazy 384 × 256 target, with a 39-degree horizontal field of view, bounded aim, 5.1 m far limit and at most one capture per three 60 Hz simulation ticks per continuous peek. The off-screen camera does no automatic capturing. `GetDoorPeekTexture(Slot)` returns the target only for the active peeker during courtyard play. A missing target leaves the HUD lens dark. Starting a new room destroys the spawned actors and releases the previous target. The visual check is the two-camera playtest below. GPU frame cost and physical-controller feel require separate measurement.

## Playtest

1. Approach the shutter and hold the peek input. Check that the amber slider moves and changes screen position as the view pans. The second player can move while the first looks.
2. Open the map and pause. Check that the inset disappears. Release the input and return to normal play.
3. Start the lock and deliberately squeeze only one trigger. Its marker should move independently. Match both markers and the angle for all three positions. Step away, return and open the shutter.
4. Walk through the opening. Have the other player try closing with the room occupied, then empty the room and step back from the sill before trying again. Repeat using the other input slot.

[Street controls](STREET.md) · [Project wiki](../wiki/README.md)

## Feeling the lock on a DualSense

Start the lock with both stick clicks. Squeeze one trigger slowly while leaving the other at rest. Each trigger meets moderate resistance in the green band and stronger resistance beyond it. The physical detents use the controller's ten travel segments. The HUD, audio-free vibration cues and scoring all use the continuous input thresholds. On each new lock stage the detents move with the target.

| Gesture | Feedback |
|---|---|
| Either trigger enters its pressure band | Short, light click |
| Right stick enters the target angle with sufficient tilt | Stronger, sharper click |
| A trigger leaves its band or the stick loses alignment | Longer, lower buzz |
| Hold steady, or switch to the next target | No repeating pulse |

The controller running the lock owns the effects. Cancel, finish, pause, open the tactical map, switch focus or quit to release both triggers. Peek mode uses ordinary trigger travel. If the hardware adapter rejects resistance, the lock keeps its HUD and the player controller still receives the rumble cues.

### Runtime contract and checks

- `DoorInteraction.h` owns the angle and pressure predicates. `DoorHapticCues::step` takes door state and a real grip sample at 60 Hz. It stores three independent edge detectors. A change must survive three simulation ticks. Simultaneous events prioritize slip, then angle, then pressure. A new stage or owner silently seeds the detectors. It returns low/high amplitudes and a pulse duration; it does no I/O. Run `c++ -std=c++17 Tests/door_haptics.cpp -o /tmp/basa-haptics && /tmp/basa-haptics`.
- `ABasaGameMode::Tick` samples the pad before keyboard emulation, selects the local player operating the lock, dispatches pulses and clears effects on interruption. `EndPlay` also calls cleanup.
- `FDoorHapticOutput::Update` selects the local SDL3 gamepad, caches its device ID and current detents and sends the two-trigger profile only on a change. The Linux backend uses the PS5 effect payload via SDL. `Pulse` contributes the two motor levels through the owning Unreal player's dynamic force-feedback mixer. `Reset` releases the detents and stops both handles. Resistance requires a DualSense accessible through SDL HIDAPI. A USB reconnect on this workstation removes the temporary per-device access granted during this playtest. [SDL gamepad effect API](https://wiki.libsdl.org/SDL3/SDL_SendGamepadEffect)
