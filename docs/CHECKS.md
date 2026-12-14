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
