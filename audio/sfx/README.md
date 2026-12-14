# Звуки двору

73 звуки з 10 джерел. [Каталог WAV](manifest.json) містить назву кожного звуку, його групу, ім’я оригіналу, кількість каналів, тривалість, точку вибірки для фону та SHA-256. Ключ source веде до [реєстру джерел](sources.json) з автором, сторінкою, посиланням на завантаження й хешем завантаженого файлу чи архіву.

| Група | Кількість | Використання |
|---|---:|---|
| door_open / door_close / latch | 11 / 12 / 4 | Двері, петлі, ручки, зачинений замок |
| crowd | 6 | Дві групи гостей, два записи біля столиків, посуд і розмови, далекий прохід |
| glass_break / glass_fall / glass_hit | 7 / 4 / 3 | Розбивання, падіння уламків і дзвін |
| stone_hit / stone_fall / stone_break | 1 / 9 / 3 | Окремий удар, стук і відскоки каміння, розкол |
| wood_creak / wood_crack / wood_knock | 5 / 4 / 4 | Скрип підлоги й дерева, тріск, стук |

## Записи й умови

- qubodup — [Door Open Door Close Set](https://opengameart.org/content/door-open-door-close-set), Cough-E — [Door Lock Sounds](https://opengameart.org/content/door-lock-sounds), laleksic — [Various Sound Effects](https://opengameart.org/content/various-sound-effects). CC0.
- rubberduck — [100 CC0 Metal and Wood SFX](https://opengameart.org/content/100-cc0-metal-and-wood-sfx) та [75 CC0 Breaking, Falling, Hit SFX](https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx), Till Behrend — [Glass Break](https://opengameart.org/content/glass-break). CC0.
- unfa — [Another Crowd](https://commons.wikimedia.org/wiki/File:211146_unfa_another-crowd.flac) і Marble Toast — [Cafe ambiance](https://commons.wikimedia.org/wiki/File:Cafe_ambiance.ogg). CC0.
- stephan — [Restaurant ambience](https://commons.wikimedia.org/wiki/File:Restaurant_ambience.ogg) і thore — [1 minute at the Alexa mall in Berlin](https://commons.wikimedia.org/wiki/File:1_minute_at_the_alexa_mall_in_berlin.ogg). На сторінках записів автори вказали Public domain.

[CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) та наведені позначення стосуються відповідних записів середовища. На біти в сусідній теці поширюються окремі умови.

## Обробка

WAV PCM 16 біт, 48 кГц. Для 67 позиційних ефектів використано моно, відсікання низу на 35 Гц, обрізання тиші, короткі згасання країв та нормування піків. Для 6 стереофонів взято різні відрізки приблизно по 20 с. Використано фільтр на 75 Гц, перехресне згасання рівної потужності протягом 2 с на стику та узгодження рівня. Кожна петля триває близько 18 с. Джерела зі стисненням зберігають обмеження оригінальної якості.

Для контролю цілісності з кореня виконай `python3 tools/check_sfx.py`. Перевірка охоплює хеші, формат, ненульовий сигнал, відповідність каталогу, групи мікшера та перепад на стиках. У плеєрі фон доступний окремо від біта, під час перемикання дві петлі змішуються за 350 мс. «Зупинити все» зупиняє музику й ефекти та плавно прибирає натовп. Кнопка паузи стосується тільки біта.
