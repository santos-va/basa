# BASA для двох

Відкрийте **Basa.html** у настільному браузері з WebGL 2, WebAssembly та Gamepad API. Усі ресурси містяться у файлі. Якщо браузер обмежує локальні HTML або не бачить геймпадів, у корені проєкту запустіть `python3 -m http.server 3000 --bind 127.0.0.1` та відкрийте <http://localhost:3000/Basa.html> на тому самому ПК. Віддайте фокус вкладці.

## Перший раунд

1. Натисніть по кнопці спершу на геймпаді Migill, потім Sproot. Це призначить гравцям позначки 1 і 2. Перевірте підписи внизу меню. Потрібне стандартне розташування кнопок Gamepad API.
2. Хрестовиною ліворуч або праворуч змініть режим, вгору або вниз — локацію. X відкриває підказки. A починає раунд. Для двох на клавіатурі доступні стрілки в меню, H і Enter.
3. Шукайте жовто-зелені ромби. У кооперації зберіть п’ять модулів на двох, тоді кожен окремо підтверджує вихід біля зелених воріт. У дуелі достатньо трьох своїх модулів і першого виходу. За три хвилини в дуелі перемагає вищий рахунок, за рівності буде нічия. У кооперації час обмежує обох.
4. Червоні кільця показують зони патрулів. Контейнери закривають огляд. Сховайтеся у блакитній шафі, вийдіть тим самим натисканням X. Коли увага сягне максимуму, герой повертається на старт, зберігаючи модулі. Дим діє 4 с, повторне використання доступне через 12 с від активації.
5. Підказка оглушення з’являється біля цілі, якщо нема інших активних свідків у полі зору поруч із нею. Патруль зупиняється на 5 с. У дуелі суперник завмирає на 2 с, далі має 4 с захисту. Своєму партнерові в кооперації зашкодити неможливо.
6. На станції чергуються 8 с звичайної та 6 с слабкої гравітації. За слабкої гравітації можна застрибнути на вантаж і скоротити шлях. У дворі гравітація стала.

| Дія | Геймпад | Migill | Sproot |
|---|---|---|---|
| Рух | Лівий стік | WASD | Стрілки |
| Схованка, модуль, вихід | X / □ | F | J |
| Дим | B / ○ | G | K |
| Оглушення | Y / △ | R | L |
| Стрибок | A / × | Пробіл | M |
| Мапа | View / Select | Tab | Tab |
| Пауза | Start | Esc | Esc |

Тактична мапа відкривається з лобі, гри й паузи кнопкою «Мапа», клавішею Tab або кнопкою View. Вона показує номери обох героїв, невзяті модулі та вихід. На час перегляду раунд стоїть. Повторне натискання повертає до попереднього екрана.

При від’єднанні гра зупиняється. Натисніть кнопку на контролері, щоб зайняти вільне місце, потім A для продовження. З паузи Y повертає до меню й скидає раунд.

## Обсяг перевірки

Це браузерний прототип механік для двох з одним планом перешкод у двох декораціях. Базові геометричні моделі, хмара диму й патрулі тимчасові. Другий гравець керує другим героєм, одиночного режиму немає. Дорослі гості, їхні записи руху, повноцінний дощ, відбиття та музика залишаються у плані. Тестові правила раунду й частоту зміни гравітації можна змінювати.

[Ядро C++17](../Source/Basa/Round.h) працює з двома структурами Pad на кожному кроці 1/60 с. Для вебу [адаптер](../Prototype/bridge.cpp) передає знімок стану в [інтерфейс](../Prototype/game.js) і [3D-сцену](../Prototype/scene.js). Цю саму симуляцію використовує [версія Unreal](UNREAL.md).

## Browser runtime contract

`Round::step` advances the two players by 1/60 s per call. Each input carries a screen-relative X/Z vector and a bitmask for use, smoke, stun and jump. Positive X moves right, negative Z moves up. The last nonzero vector sets the facing of each body. Mode, location, scores, patrols, lockers, exits and timers belong to the round. The shared camera and the map are presentation state.

`bridge.cpp` exports `reset(coop, station)`, `advance(x0, z0, keys0, x1, z1, keys1)`, `layout()`, `countBoxes()`, `readWorld()` and `contactPulse(id)`. Each fixed step returns the players' confirmed contact IDs packed into the low two bytes (slot 0 first). `contactPulse(id)` exposes three floats in Wasm memory: strong magnitude, weak magnitude and duration in milliseconds. The browser sends the highest-priority contact per rendered frame to the acting slot's dual-rumble actuator. Keyboard input suppresses that slot's output. Unsupported hardware and rejected playback leave the simulation running; focus loss, pause and map transitions cancel outstanding effects. The snapshot has 68 floats in Wasm memory. Read the current frame before advancing again. The two 15-float player records include facing, stealth state, score, action and target. [Bridge and snapshot producer](../Prototype/bridge.cpp) · [Snapshot consumer, input and HUD](../Prototype/game.js)

`create(station, boxes)` builds one Three.js scene per location. The renderer projects the full arena into a single canvas. The camera fits the map bounds on resize. The HUD identifies each player by number as well as color, including a player in a locker. The standalone HTML embeds the JavaScript, the Wasm module and the Three.js license. Rebuild it after changing either half of the bridge. [Scene](../Prototype/scene.js) · [Page and controls](../Prototype/index.html) · [Build script](../Prototype/build.sh) · [Checks](CHECKS.md)

## Відтворення

Готовий файл працює без інструментів збірки. Для зміни коду потрібні Zig 0.14.1 у PATH, Node.js, npm і Python 3. Команди з кореня репозиторію для Linux наведено нижче.

```sh
npm install --prefix Prototype --no-save --ignore-scripts three@0.180.0 esbuild@0.25.12
sh Prototype/build.sh
mkdir -p work
g++ -std=c++17 -O3 -Wall -Wextra Tests/round.cpp -o work/round
./work/round
g++ -std=c++17 -O3 -Wall -Wextra Tests/routes.cpp -o work/routes
./work/routes
```

Браузерні перевірки потребують Playwright і Chromium. Використано Playwright 1.62.1, Chromium 156 та програмний рендеринг SwiftShader. Для іншого шляху до браузера задайте CHROMIUM.

```sh
npm install --prefix work --no-save playwright@1.62.1
NODE_PATH="$PWD/work/node_modules" node Tests/pads.cjs
NODE_PATH="$PWD/work/node_modules" node Tests/draws.cjs --check-view Basa.html
```

Three.js r180 розповсюджується за MIT. Текст ліцензії додано в HTML. Геометрію, шейдери та звукові сигнали створено для цього прототипу. Сторонніх моделей чи анімацій у збірці немає. Результати та межі вимірювань наведено у [звіті](PERFORMANCE.md#браузерний-прототип).
