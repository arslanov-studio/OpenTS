# PortMaster package / Пакет PortMaster

**English** · [Русский](#русский)

## English

The package is `OpenTS.sh` plus the `opents` folder. CI stages it in the `OpenTS-aarch64-portmaster` artifact.

### Install

1. Copy `OpenTS.sh` into the ports folder of the handheld (for example `/roms/ports/`).
2. Copy the `opents` folder beside it. It must contain `Game`, `OpenTSLauncher`, `ui/`, `port.json` and `opents.gptk`.
3. Create `opents/gamedata/` and copy the Tiberian Sun files into it: the `.mix` archives, `.ini` files and the rest of the game folder. Keep at least one archive directly in `gamedata` with a `.mix` or `.MIX` extension so the launch script can find it.
4. Restart the front end and start **OpenTS** from the Ports list.

The script stops with a message in `log.txt` when `gamedata` holds no `.mix` file. If the game stops at start-up after you copied the files again, check the copy first: a file that was cut short makes the log say `could not be read completely`.

### Launcher

The launcher opens before the game. It shows `Press any button for settings` and starts the game after the start delay (2 seconds by default). Any button opens the settings. Move with the D-pad, change a value with left and right, confirm with `A`, go back with `B`. `Start` starts the game at once.

| Row | Effect |
| --- | --- |
| Pointer | Which input moves the pointer: left stick, right stick or D-pad. Choose the D-pad on a handheld without sticks. |
| Map scroll | Which inputs scroll the map: right stick, left stick, D-pad, combinations, or none. An input that moves the pointer cannot also scroll. |
| Pointer speed | Speed of the stick pointer or the D-pad pointer, whichever is selected. |
| Stick dead zone | Distance a stick must move before it counts. Raise it if the map scrolls by itself. |
| Buttons | Action for each of `A`, `B`, `X`, `Y`, `L1`, `R1`, `L2`, `R2`, `L3`, `R3`, `Start` and `Select`: a mouse click, `Enter`, `Esc`, `Space`, `Tab`, `Backspace`, `Ctrl`, `Shift`, `Alt`, `F1` to `F12`, digits, letters, or nothing. |
| Game text | Code page of the text in the game's INI files and bitmap fonts. Choose Cyrillic (1251) for the Russian release. |
| Game size | Frame size the game draws: 640x480 (default), 800x600, 1024x768, 854x480, 960x540, 1280x720, 1366x768, 1920x1080, 720x720, or *from SUN.INI*. The frame keeps its shape on the display, with black bars where the shapes differ. Movies grow to fit the frame. A larger size costs speed. |
| Start delay | Seconds before the game starts without a button press. |
| Restore defaults | Resets every row. |
| Quit | Closes the port without starting the game. |

While a size is chosen, the launcher overrides the screen size in `SUN.INI` on every start, so a change of resolution in the game's own options does not last. Choose *from SUN.INI* to let the game decide.

### Files the launcher writes

| File | Content |
| --- | --- |
| `launcher.cfg` | The settings. Delete it to restore the defaults. |
| `opents.gptk` | The gptokeyb layout built from the settings. The launcher replaces it on every start. |
| `launcher.env` | Environment variables for the game: `OPENTS_TEXT_CODEPAGE`, and with a chosen size `OPENTS_SCREEN_SIZE` and `OPENTS_STRETCH_MOVIES`. |

`OpenTS.sh` runs the launcher, loads `launcher.env`, starts gptokeyb with `opents.gptk` and then starts `Game`. When `OpenTSLauncher` is missing, the script uses the `opents.gptk` that shipped in the package.

### Default layout

Left stick moves the pointer, right stick and D-pad scroll the map. `A` is the left mouse button, `B` the right one, `X` is `S`, `Y` is `G`, `L1` is `Ctrl`, `R1` is `Shift`, `L2` is `X`, `R2` is `Tab`, `Start` is `Enter` and `Select` is `Esc`.

gptokeyb ignores `mouse_scale` when `deadzone_mode` is set. The pointer speed then comes from `deadzone_scale`, where a larger value is faster. When the D-pad moves the pointer, gptokeyb stops using the D-pad for any other binding.

### Log

`opents/log.txt` is rewritten on every start and holds the script output, the launcher output and the engine log. Attach it to bug reports.

## Русский

Пакет состоит из `OpenTS.sh` и папки `opents`. CI собирает его в артефакт `OpenTS-aarch64-portmaster`.

### Установка

1. Скопируйте `OpenTS.sh` в папку ports на консоли (например, `/roms/ports/`).
2. Рядом скопируйте папку `opents`. В ней должны быть `Game`, `OpenTSLauncher`, `ui/`, `port.json` и `opents.gptk`.
3. Создайте `opents/gamedata/` и скопируйте в неё файлы Tiberian Sun: архивы `.mix`, файлы `.ini` и остальное из папки игры. Скрипт запуска ищет прямо в `gamedata` хотя бы один архив с расширением `.mix` или `.MIX`.
4. Перезапустите оболочку и запустите **OpenTS** из списка Ports.

Если в `gamedata` нет ни одного файла `.mix`, скрипт останавливается и пишет причину в `log.txt`. Если после повторного копирования игра останавливается при старте, сначала проверьте копирование: обрезанный файл попадает в лог как `could not be read completely`.

### Лаунчер

Лаунчер открывается перед игрой. Он показывает `Press any button for settings` и запускает игру после задержки (по умолчанию 2 секунды). Любая кнопка открывает настройки. Двигайтесь крестовиной, меняйте значение влево и вправо, подтверждайте кнопкой `A`, возвращайтесь кнопкой `B`. `Start` сразу запускает игру.

| Строка | Действие |
| --- | --- |
| Pointer | Чем двигать указатель: левым стиком, правым стиком или крестовиной. На консоли без стиков выберите крестовину. |
| Map scroll | Чем прокручивать карту: правым стиком, левым стиком, крестовиной, сочетанием или ничем. Вход, который двигает указатель, не может прокручивать карту. |
| Pointer speed | Скорость указателя на стике или на крестовине, смотря что выбрано. |
| Stick dead zone | Насколько нужно отклонить стик, чтобы он сработал. Увеличьте, если карта прокручивается сама. |
| Buttons | Действие для каждой из кнопок `A`, `B`, `X`, `Y`, `L1`, `R1`, `L2`, `R2`, `L3`, `R3`, `Start` и `Select`: щелчок мыши, `Enter`, `Esc`, `Space`, `Tab`, `Backspace`, `Ctrl`, `Shift`, `Alt`, `F1`–`F12`, цифра, буква или ничего. |
| Game text | Кодовая страница текста в INI-файлах игры и в растровых шрифтах. Для русской версии выберите Cyrillic (1251). |
| Game size | Размер кадра, который рисует игра: 640x480 (по умолчанию), 800x600, 1024x768, 854x480, 960x540, 1280x720, 1366x768, 1920x1080, 720x720 или *from SUN.INI*. Кадр сохраняет пропорции на экране, лишнее заполняют чёрные полосы. Ролики растягиваются под кадр. Больший размер снижает скорость. |
| Start delay | Сколько секунд ждать до запуска игры без нажатия кнопки. |
| Restore defaults | Сбрасывает все строки. |
| Quit | Закрывает порт без запуска игры. |

Пока выбран размер, лаунчер при каждом запуске заменяет размер экрана из `SUN.INI`, поэтому смена разрешения в настройках самой игры не сохраняется. Выберите *from SUN.INI*, чтобы решала игра.

### Файлы, которые пишет лаунчер

| Файл | Содержимое |
| --- | --- |
| `launcher.cfg` | Настройки. Удалите файл, чтобы вернуть значения по умолчанию. |
| `opents.gptk` | Раскладка gptokeyb, собранная из настроек. Лаунчер заменяет её при каждом запуске. |
| `launcher.env` | Переменные окружения для игры: `OPENTS_TEXT_CODEPAGE`, а при выбранном размере ещё `OPENTS_SCREEN_SIZE` и `OPENTS_STRETCH_MOVIES`. |

`OpenTS.sh` запускает лаунчер, подключает `launcher.env`, запускает gptokeyb с `opents.gptk`, затем запускает `Game`. Если `OpenTSLauncher` нет, скрипт использует `opents.gptk` из пакета.

### Раскладка по умолчанию

Левый стик двигает указатель, правый стик и крестовина прокручивают карту. `A` — левая кнопка мыши, `B` — правая, `X` — `S`, `Y` — `G`, `L1` — `Ctrl`, `R1` — `Shift`, `L2` — `X`, `R2` — `Tab`, `Start` — `Enter`, `Select` — `Esc`.

Если задан `deadzone_mode`, gptokeyb игнорирует `mouse_scale`, и скорость указателя берётся из `deadzone_scale`: чем больше значение, тем быстрее. Когда указатель двигает крестовина, gptokeyb перестаёт использовать крестовину для остальных назначений.

### Журнал

`opents/log.txt` переписывается при каждом запуске и содержит вывод скрипта, лаунчера и журнал движка. Прикладывайте его к сообщениям об ошибках.
