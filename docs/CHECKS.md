# Перевірки BASA

## Що перевірено

| Перевірка | Результат | Межі |
|---|---|---|
| [Логіка раунду](../Tests/round.cpp) | Пройдено перевірки схованок, диму, оглушення, збору, часу, екранних напрямків руху й гравітації | C++ без рендерингу |
| [Маршрути](../Tests/routes.cpp) | Пройдено всі чотири комбінації локації й режиму | Спільний план перешкод, програмні команди руху |
| [Контролери](../Tests/pads.cjs) | Два незалежні контролери, одночасне укриття, пауза, перепідключення, клавіатура й повернення в меню | Chromium, програмне малювання, віртуальні геймпади |
| [План](../Design/layout.cpp) | Експорт координат із C++ відповідає [JSON](../Design/layout.json). В окремій копії перевірено збереження штриха, перезавантаження, скасування й повтор | У браузері. Окремо перевірити F3 у UE |
| [Моделі](../Art/verify.py) | У Blender 4.3.2 повторно імпортовано 6 FBX, звірено розміри, кольори вершин і трикутники. У .blend є три текстури 512×512 | Імпорт у UE 5.8.0 і збереження матеріалів перевірено окремим командлетом |
| [Музика](../tools/check_audio.py) | 9 треків, контрольні суми, теги, формат, тривалість і часові шкали узгоджені | Автономний аудіокаталог |
| [Звуки двору](../tools/check_sfx.py) | 73 WAV з 10 джерел, канали, частота, петлі й контрольні суми | Перевірка файлів і налаштувань мікшера |
| [Інсталятор](../Tests/install.py) | Перевірено два варіанти структури ZIP, некоректні шляхи та захист наявної теки | Використано тестові файли. Встановлення Epic не виконувалося |

## Як повторити

З кореня чистої копії проєкту на Linux із Python 3, GCC, unzip, FFprobe та Blender 4.3 виконайте команди нижче. Для Chromium і Playwright дивіться [перевірки браузерної версії](PROTOTYPE.md#відтворення).

```bash
mkdir -p work
g++ -std=c++17 -O3 -Wall -Wextra Tests/round.cpp -o work/round && work/round
g++ -std=c++17 -O3 -Wall -Wextra Tests/routes.cpp -o work/routes && work/routes
g++ -std=c++17 Design/layout.cpp -o work/layout && work/layout | cmp - Design/layout.json
python3 Tests/install.py
python3 tools/check_audio.py
python3 tools/check_sfx.py
blender -b --factory-startup --python-exit-code 1 -P Art/verify.py
```

Для перевірки майстерні запустіть `python3 Design/serve.py`, відкрийте <http://127.0.0.1:3210/>, створіть мітку на станції й дочекайтеся напису «Збережено». Після перезавантаження перевірте підпис і перемкніться на двір. Мітка має лишитися тільки на станції. Поверніться на станцію, скасуйте дію й повторіть її. Збережені дані локальні.

## Local two-player playtest · 2026-12-14

| Check | Observed result | Coverage |
|---|---|---|
| Linux editor and game | UE 5.8.0 built both Development targets. The Python import commandlet saved six meshes, three textures and nine materials. BuildCookRun cooked, staged and archived the Linux game. | Ubuntu x86-64, Vulkan, RTX 5060 Ti. See [launch instructions](UNREAL.md). |
| Native play | Enter started co-op in the yard. Simultaneous W and Right moved players 1 and 2 independently in the same frame. | Packaged game and Editor game window, keyboard input. SDL recognized one physical DualSense. Its motion sensor is an interface of the same controller. |
| Game rules | Both co-op routes ended with both players at the exit in 1981 ticks. Both duels ended with the winning player at the exit in 1004 ticks. | [C++ route fixture](../Tests/routes.cpp). Also replayed through the browser Gamepad API on each map. |
| Native tactical map | Opened from the lobby, co-op and pause. Both heroes stayed put during opposite inputs and the clock remained at 2:58 over 2.2 seconds. Closing from pause restored the pause screen. Switched to the station and opened the map in a duel. | [1280×720 packaged Vulkan capture](tactical-map.png). |
| Web input | Each virtual controller joined its own slot. Both could hide, deploy smoke, pause, reconnect and restart. Keyboard movement on the same machine also passed. | Chrome 158, virtual controllers on two nonconsecutive indices. [Controller checks](../Tests/pads.cjs) |
| Framing | Both yard and station fit at 1280×720, 540×800 and 1720×720. The checks inspect the actual WebGL viewport, scissor and projection and the players’ screen positions. Opening the map via Tab, View or its UI button preserved selections, player positions and time on return. | [View checks](../Tests/draws.cjs). Native framing and native input are checked separately. |

An early Unreal run fell back to the default material on instanced scenery. The importer now persists the instancing flag and recompiles the affected kit materials before cooking. The Linux installer uses fixture archives. Physical two-pad play, F3 against a real local designer sketch, and a sustained native frame-time profile remain open. The next visual acceptance step is a main-game frame matched to the owner's reference. Interactive lamps are a later milestone.

## Склад публічної копії

У Git зберігаються скрипти, вихідний код, браузерний файл, оригінальний комплект Blender, аудіокаталог та журнал. Three.js r180 включено в Basa.html з текстом MIT. Музичні матеріали описані в [каталозі](../audio/README.md). Пакети сторонніх моделей з [аудиту](AUDIT.md) не імпортовані. Дистрибутиви UE, сторонні ліцензійні файли, кеші, особисті позначки, резервні копії Blender й тимчасові збірки залишаються поза Git.

## Recording studio and street mission · 2026-12-14

- Unreal 5.8 imported seven original meshes covering Migill, Sproot, the sound booth, a record-store façade and three adult pedestrian designs. A comparison in the packaged Vulkan game drove the final starting orientation, copper hair colour and closer shared camera. Open the in-game camera and tactical view separately.
- A keyboard-driven Linux package run completed the boardwalk crossing and drawer interaction. The fixed-step fixture also checked a miss, contention and the four hand tools. Its peak bass response was 0.929. Existing co-op and duel route tests passed on both maps.
- The USB DualSense advertises both thumb clicks and analog axes spanning 0–255. Physical stick/trigger feel and two real pads together have not been playtested in this change.
- The score played from the staged PCM through the SDL mixer. Opening the tactical map silenced the mixed output and closing it resumed at a later sample. This capture used an isolated output backend. It does not measure speaker latency.
- The character test passed a translation and 35-degree turn with attached cable roots, tip lag and settling. The simulated collision envelope covers the helmet. See [physics checks](../Source/Basa/SprootSecondaryMotion.md).
- Blender authoring is independent of the UE viewport. The Blender preview uses procedural materials; the live game uses the documented real-time finish presets. NPC silhouettes and patrol paths are available for this playtest. Motion-captured walk or dance cycles remain future work.

[Controls and mission](STREET.md) · [Studio art pipeline](STUDIO-PIPELINE.md)

[Packaged game camera at the start](street-cast.webp) · [Playable recording booth](rap-booth.webp)

## Courtyard door · 2026-12-14

The UE 5.8 Linux Development archive completed successfully. A 1280 × 720 private-display keyboard run reached the door directly from spawn, inspected and panned the live keyhole, switched to the tactical map and pause, completed all three lock stages, opened the shutter, entered, exited and closed it again. The packaged transition log and captures are local under `work/door-test`. An earlier run caught a side-wall collision along the spawn lane. A 10 cm setback and a direct-approach regression test fixed it. An intermediate archive stalled while reconnecting to the local Zen store; the final archive succeeded with a live store.

The door, street, round and route fixtures passed. Courtyard co-op and duel routes also passed with native door collision enabled. The occupancy check prevents closing on a second player. Physical trigger feel remains a hands-on check.

[Packaged keyhole view](door-keyhole.webp) · [Playtest controls](DOOR.md)

## Door haptics · 2026-12-14

Five portable tests passed (door cues, door, street, round and routes). The new Linux Development archive passed a private-display keyboard run across all three lock stages, opening and reclosing. A separate probe using the engine's bundled SDL3 matched player slot 0 to the USB DualSense and obtained successful returns for neutral adaptive-trigger and rumble commands. The launched desktop package loaded Entry, registered the DualSense and held its HID endpoint open. These checks cover gameplay and hardware routing. The strength and distinguishability of the three sensations await player feedback.

**Physical DualSense playtest, 14 December 2026.** On the packaged Linux build from `8bf970d`, the courtyard lock's adaptive-trigger command was accepted. The live game log recorded the first lock position at tick 512, the second at 958, the third at 1136, an unlocked door at 1413 and an open door at 1581. Santos reported that the interaction felt smooth so far, with no unexpected behavior during this run. Individual cue strength and two-controller behavior were not rated separately.

## World and object feedback · 2026-12-14

All seven C++17 fixtures passed with warnings treated as errors: round, routes, door, street, door haptics, street haptics and world haptics. Cases include noisy grip boundaries, distinct tool travel, stationary holds, local deck exposure, simultaneous grabs and confirmed outcomes. An isolated 1280 × 720 Linux Development playtest completed the floor catch and drawer with keyboard input. The browser build passed two-slot virtual pad checks and its six viewport checks. The earlier physical DualSense run covered the door. The new tool textures and world impacts still need hands-on comparison.

## Pipe bench · 2026-12-14

Santos felt the drawer and grinder cues on the previous physical build and assigned the rotating gesture to the pipe. Eight C++17 fixtures passed after the change. The new pipe fixture covers shared residue, private inventories, successful and cancelled transactions, both player slots, exact 30/15-second phase boundaries, the slower partner signal and recovery. Door tests check that only the player with a headache loses 25% of positive alignment progress. Street haptics tests distinguish seven intermediate pipe detents from one grinder press. A first UE build exposed a checked-format error in the HUD; the corrected Linux Development package built successfully.

In the packaged keyboard run the shared counter went from 0 to 2 to 4, then back to 0 after direct use. The HUD showed the high first, followed by headache and recovery. During headache a half-second call showed partial progress; a full hold delivered the partner's message. The portable tests verified ingredient accounting for crafted hash separately from that run.

## Social courtyard and grinder · 2026-12-14

All ten C++17 fixtures in Tests passed with warnings treated as errors. They exercise opposite and matching stick rotations, contact cadence, one-handed or discontinuous samples, limited stock, consent, witnesses, nonviolent reactions, game-clock craving and recovery. Both Linux SDL vertical stick axes use the same sign in UE 5.8. The platform translates each before the simulation samples the two sticks.

The Linux Development package was played on a private 1280 × 720 display with keyboard controls. Searching the first spot awarded one raw bud. At the grinder, D+W jammed with 0% progress. D+S advanced the grinder to 36%, and continued opposite rotations completed it. Inventory finished at zero raw and two ground portions. The test did not measure vibration at a physical controller.

An isolated SDL disk recording of the packaged mix measured digital silence during idle menu and settled pause. Menu navigation peaked at −19.4 dBFS and returned to silence. Three courtyard windows measured −35.7 to −36.8 dBFS RMS. Headphone balance and physical DualSense feel remain hands-on checks.

## Розширений звуковий пак двору

Результати попередньої Linux-збірки вище стосуються попередньої версії звуку. Для плейлиста з дев’яти треків і трьох зон натовпу додано [тест симуляції](../Tests/yard_audio.cpp) та [перевірку файлів і покриття подій](../Tests/yard_audio.py). Обидві перевірки пройшли локально на Mac. Повну збірку UE 5.8 і [контрольний прохід двору](../Source/Basa/YardAudio.md) потрібно виконати на Ubuntu.
