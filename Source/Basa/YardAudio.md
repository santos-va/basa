# Courtyard and menu audio

The Linux game renders three independent world sounds. The large cabinet next to the deck plays a 31.15-second cycle of excerpts from +381 and +395. Starting the floor mission gives that same cabinet its 17-second mission score. The crowd loops beside the gathering at the entrance. Both sources attenuate from their world positions. The two local players share a listener at their midpoint, facing along the shared camera's yaw. Grinder impacts originate at the tool. Menu navigation and confirmation play short, non-spatial clicks.

## Entry points and state

- `ABasaGameMode::PlayMenuClick(bConfirm)` plays one menu voice. False selects navigation and true selects confirmation. Repeated input replaces the previous click.
- `SyncFloorAudio()` consumes the round and street state each frame. It detects floor ownership, round-clock discontinuities and each player's grinder contact serial. Cutting alternates two gravel transients with gain proportional to shaft speed. A jam plays a louder creak on its contact. Modal screens, station rounds and ended rounds stop world audio. Leaving a menu starts the speaker at the current simulation offset.
- `YardClip(Name)` lazily loads a little-endian 24 kHz mono signed-16 PCM file from staged `Content/StreetCue`. A missing, empty or misaligned file logs a warning once and silences that voice. The mission score also requires its exact 17-second duration.
- `StartYardClip` queues the selected sample range in an Unreal procedural wave and applies attenuation, gain and terminal timing. Loop refill happens on the game thread. `StopFloorAudio()` destroys the game mode's four component handles and restores the camera listener at teardown.

## Source and build

| Cue | Repository recording |
| --- | --- |
| Cabinet | +381, +395 from the [beat catalog](../../audio/catalog.json) |
| Crowd | crowd_01 |
| Menu movement and confirmation | latch_01, wood_knock_03 |
| Cutting | stone_fall_03, stone_fall_09 |
| Jam | wood_creak_05 |

The [SFX manifest](../../audio/sfx/manifest.json) maps those samples to authors and [CC0 source receipts](../../audio/sfx/sources.json). The [music catalog notes](../../audio/README.md) record the owner's permission for this repository. Regenerate the seven cues with `python3 tools/build_yard_audio.py` from the checkout using ffmpeg. It trims, resamples, normalizes and fades each clip. The existing floor score has its own authoring path. The current directory staging rule in `Config/DefaultGame.ini` includes the PCM files in the release.

## Acceptance checks

Run `python3 tools/check_sfx.py` to validate all source recordings. Regenerate the cues twice and compare SHA-256 values. Check that each clip contains nonzero signed samples and has headroom, then package the game. At the lobby, switch modes and confirm. In play, walk toward and away from the cabinet, start the floor mission, and pause. Compare opposite-stick grinder turns with same-direction jams and listen for the corresponding contacts. Headphone balance and speaker playback are listening checks.

See the [sound design brief](../../docs/SOUND.md) and [project wiki](../../wiki/README.md).
