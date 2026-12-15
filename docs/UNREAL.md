# BASA на Unreal Engine 5

BASA зібрано на Linux x86-64 з UE 5.8.0. На карті Entry ігровий режим при запуску створює двір або станцію. Раунд за замовчуванням — кооперація в нічному дворі. Поточний огляд зверху є прототипом тактичної мапи. Вигляд основної сцени власник визначає за окремим референсом. [Перевірки гри](CHECKS.md)

## Швидка перевірка звуку

`./tools/unreal/start.sh --yard` одразу відкриває нічний двір. Опція `--basic` пропускає імпорт моделей. Рух — WASD або стрілки, F6 — наступний біт, F7 — музика увімкнена або вимкнена. [Маршрут прослуховування й технічні деталі](../Source/Basa/YardAudio.md).

## Установлення та запуск

### Якщо редактор уже встановлено

З кореня репозиторію виконайте одну команду.

```bash
./tools/unreal/start.sh
```

Скрипт знаходить зареєстрований редактор потрібної версії через Linux-конфігурацію Epic. Для незареєстрованої збірки задайте `UE_ROOT` як каталог, що містить Engine. Для діагностики виконайте `python3 tools/preflight.py` з цією змінною. [Версія проєкту](../Basa.uproject)

### Якщо встановлення потрібне на іншому ПК

Використовуйте [офіційну Linux-збірку Epic](https://www.unrealengine.com/en-US/linux) з облікового запису власника ліцензії. Паролі та ключі не передавати в чат чи репозиторій. Скрипт розпаковує офіційний ZIP у новий каталог після перевірки версії й доступного місця. Потрібне додаткове місце під DDC, шейдери й тимчасові файли. Перевірка структури архіву не встановлює його автентичність.

```bash
export UE_ROOT="/path/to/new/UE_5.8"
python3 tools/unreal/install.py /path/to/Linux_Unreal_Engine_5.8.zip "$UE_ROOT"
python3 tools/preflight.py
bash tools/unreal/start.sh
```

### Що робить стартовий скрипт

Команди виконуються з кореня basa. Потрібні драйвер із Vulkan, бібліотеки UE для Linux, Python 3, unzip та Blender 4.3 для відновлення моделей з вихідного коду. Скрипт збирає BasaEditor, запускає Python у редакторі для імпорту й відкриває вікно гри. Журнал імпорту зберігається у Saved/Logs/BasaKit.log. Для перевірки лише компіляції передати `--build-only`. Для запуску зі стандартними примітивами без етапу імпорту використати `--basic` на чистому проєкті. Вже наявні ресурси мають пріоритет. Для редактора після збірки виконати `"$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PWD/Basa.uproject"`.

## Керування

На одному ПК два локальні гравці ділять один екран. У лобі ліворуч і праворуч перемикають кооперацію й дуель, вгору та вниз змінюють локацію. A (× на DualSense) або Enter починає раунд. Обидва ліві стіки рухають героїв у напрямку на екрані. На одній клавіатурі Migill використовує WASD, Sproot — стрілки.

| Дія | Геймпад | Migill | Sproot |
|---|---|---|---|
| Модуль, схованка, вихід | X / □ | F | J |
| Дим | B / ○ | G | K |
| Оглушення | Y / △ | R | L |
| Стрибок | A / × | Пробіл | M |
| Мапа | View / Select | Tab | Tab |
| Пауза | Start / Options | P | P |

З паузи Y або Home повертає до меню. У кооперації зберіть п’ять модулів на двох і підтвердіть вихід кожним героєм. У дуелі потрібні три особисті модулі й вихід. [Повні правила](PROTOTYPE.md#перший-раунд)

[Ігрове ядро](../Source/Basa/Round.h) обчислює стан кроками 1/60 с. Персонажі рухаються за спільними правилами обох прототипів. У UE для окремої проби Chaos чотири кульки біля краю мапи отримують симуляцію фізики. Слабка гравітація стосується стрибків героїв. Моделі героїв статичні до отримання готових записів руху. Локації поки мають спільний план. Оформлення, кольори та гравітація різняться.

## Майстерня мапи

Запустити `python3 Design/serve.py` і відкрити <http://127.0.0.1:3210/> на тому самому комп’ютері. На хмарному робочому столі використовувати відкриту вкладку BASA. Вибрати локацію, інструмент і колір. За бажанням ввести підпис перед малюванням. Після завершення штриха перевірити «Збережено». Стрілки, області, мітки й лінії потрапляють у Saved/Design/layout.json. Цей локальний файл поза Git. Для переносу ескізів на інший ПК треба скопіювати його окремо зі збереженням відносного шляху. Експорт PNG зберігає сам план із номерами, текст підписів міститься у JSON.

F3 у Development вмикає відображення локального ескізу через DrawDebug. Код перечитує файл через 0,55 с, до 3000 точок за раз. Це візуальні вказівки для зміни дизайну. Вони не змінюють колізії. Для перевірки відповідності плану після зміни Round.h виконати наступні команди.

```bash
mkdir -p work
g++ -std=c++17 Design/layout.cpp -o work/layout
work/layout > Design/layout.json
```

## Власний комплект Blender

![Пробні моделі BASA у Blender](../Art/BasaKit.png)

[Вихідна сцена](../Art/build.py) відтворює двох героїв, патруль, модуль, контейнер і схованку. Експорт у Art/Generated включає FBX, майстер-файл BasaKit.blend, розміри й кількість трикутників у manifest.json та три текстури 512×512 із каналами яскравості, шорсткості й металевості. [Скрипт імпорту](../tools/unreal/import_kit.py) призначений для створення дев’яти матеріалів Unreal, зокрема матеріалу з кольорами вершин. Повторний імпорт зберігає наявні моделі та графи матеріалів. Для матеріалів інстансів імпортер доповнює потрібний прапорець перед пакуванням. Процедурний комплект створено для BASA без купівлі сторонніх ресурсів. Для відтворення в чистій копії використати наступні команди.

```bash
blender -b --factory-startup --python-exit-code 1 -P Art/build.py
blender -b --factory-startup --python-exit-code 1 -P Art/verify.py -- --preview
```

Для наступного художнього проходу звірити з референсом силуети і масштаб героїв. Для гри з другом перевірити обидва фізичні геймпади у кооперації та дуелі. [План вимірювань](PERFORMANCE.md)

## Native runtime contract

The Linux Game and Editor targets use the UE 5.8 build rules. Entry starts `ABasaGameMode`. It owns the fixed-step round, the two local controllers, the shared camera, pending button edges and lobby/pause state. Each controller supplies its own gamepad input. Keyboard bindings for both slots are read from the primary controller. Only the primary HUD draws the clock, scores, contextual actions and player markers. Tab or View toggles a separate tactical camera from the lobby, a live round or pause. While open, simulation and Chaos stop. Closing the map restores the previous game state and requires a fresh press for actions held during the transition. [Game mode](../Source/Basa/BasaGameMode.cpp) · [Registration and viewport configuration](../Config/DefaultEngine.ini)

`FrameArena` fits an orthographic camera at 60° to the projected map bounds and reserves room for the HUD. `BuildRoom` translates the canonical metre layout to Unreal centimetres, creates the scene and disposes of the previous room on a location switch or restart. `SyncScene` updates meshes from the round every tick. Paths and patrol line-of-sight use the full simulation geometry, including along the visually lowered foreground wall. [Scene](../Source/Basa/BasaScene.cpp) · [Round](../Source/Basa/Round.h)

`start.sh` uses an explicit `UE_ROOT` first, then an installation registered with Epic for the series in `Basa.uproject`. It builds the Editor target, imports the original kit under `Content/Basa`, and starts a windowed game. A missing editor, different version, failed build or failed import stops launch with an error. Generated assets, logs and packaged binaries are local. `install.py` validates the same version before extracting a supplied Linux archive. [Launcher](../tools/unreal/start.sh) · [Importer](../tools/unreal/import_kit.py) · [Installer](../tools/unreal/install.py) · [Installer checks](../Tests/install.py)

### Автономна Linux-збірка

Після збірки модулів та імпорту комплекту можна зібрати гру для запуску без редактора. Задайте `UE_ROOT` і виконайте з кореня проєкту. Виконуваний файл і його ресурси мають залишатися в одній структурі тек. [BuildCookRun у документації Epic](https://dev.epicgames.com/documentation/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine)

```bash
"$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  -project="$PWD/Basa.uproject" -platform=Linux -clientconfig=Development \
  -build -cook -map=/Engine/Maps/Entry -stage -pak -archive \
  -archivedirectory="$PWD/work/playable" -nop4 -utf8output -unattended
./work/playable/Linux/Basa.sh -windowed -ResX=1600 -ResY=900
```

The Unreal courtyard now includes a bass-driven balance and catch mission plus four analog object interactions. [Street mission, gamepad and keyboard controls](STREET.md)

The Blender studio, characters, guest meshes and courtyard camera are documented in the [studio integration guide](STUDIO-PIPELINE.md).
