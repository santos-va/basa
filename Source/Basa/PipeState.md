# Courtyard pipe rules

The bench at (5, 12) has one pipe for the current round. Both local players use its residue counter. Each player owns their herb tokens, crafted hash tokens, selected mode and effect timers. The displayed milligrams and all timings are fictional game balance. A new `StreetPlay` starts with an empty pipe and three herb tokens per player.

| Successful action | Change to the round inventory | Effect on the player |
|---|---|---|
| Use herb | Spend one herb; add two game mg to the shared pipe | Start or refresh a 30-second high |
| Use raw residue | Spend four game mg | 30-second high, then 15-second headache |
| Craft | Spend four game mg and one herb; add one hash token | Existing timer keeps ticking |
| Use crafted hash | Spend one hash token; add two game mg | Start or refresh a 30-second high |
| Work the grinder | Convert one found bud into one herb token in the native yard | Existing timer keeps ticking |

`StreetPlay::step` handles a fresh `Grip.pipeNext` at the pipe while the player is idle. Both players can select a mode, but only one can operate the shared pipe at once. The existing hand-action input starts or cancels the gesture. An unavailable recipe cannot start. `PipeState::canUse(slot)` checks the inventory and active phase. `complete(slot)` checks again and applies one transaction on successful completion. A cancelled or interrupted gesture costs nothing.

Every active courtyard simulation tick calls `PipeState::step(slot, signalHeld)`. At 60 Hz the raw high lasts 1,800 ticks and the headache lasts another 900. Smoking becomes available again after both phases. Crafting and replenishment remain available. While the headache is active, `toolRate(slot)` returns 0.75. The ordinary street tools and door lock consume that work rate. The signal to the other player needs a one-second hold during a headache, compared with 0.4 seconds ordinarily. Holding sends once until released. The partner sees the signal for three seconds.

`Tests/pipe.cpp` exercises both slots, shared residue, cancellation, crafting, unavailable recipes, grinder yield, raw-phase boundaries, slowed work and signals. From the project root run `c++ -std=c++17 Tests/pipe.cpp -o /tmp/basa-pipe && /tmp/basa-pipe`. The round coordinator freezes these clocks when the game is paused or the tactical map is open. The pipe state does not perform device I/O or persist to disk.

[Project wiki](../../wiki/README.md) · [Street controls](../../docs/STREET.md)
