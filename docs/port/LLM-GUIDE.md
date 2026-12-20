# Guide for LLM agents and new contributors / Руководство для LLM-агентов и новых участников

[English](#english) · [Русский](#русский)

## English

This guide tells an agent how to work on the Linux port without breaking the Windows build or the repository rules.

### Read first

1. `AGENTS.md` (repository rules), `code/AGENTS.md` (source rules), `CONTRIBUTING.md`, `docs/BUILDING.md`, `docs/STYLE.md`.
2. `docs/port/README.md` for status and layout. Its status table is the single record of what works.
3. `docs/port/PORTMASTER.md` for the package, the launcher and the files it writes.

### Hard rules (from `AGENTS.md`)

- Do not write issues, pull requests, review comments or other messages addressed to upstream maintainers. Prepare code, tests, documentation and local commits only.
- Do not add `Co-authored-by` or AI-attribution lines to commits.
- Commit subjects are imperative and at most 72 characters; omit the body by default.
- Never commit game files, original binaries, build output, credentials or IDE state. Game files are the user's own copy and are never uploaded.
- A build result is not runtime evidence. State what you ran and where.
- Keep mechanical changes in separate commits from behaviour changes.

### Layout of the port

| Path | What it holds |
| --- | --- |
| `CMakeLists.txt`, `code/CMakeLists.txt`, `code/vqalib/CMakeLists.txt`, `thirdparty/CMakeLists.txt` | `OPENTS_EXPERIMENTAL_LINUX` and `OPENTS_LINUX_GLES` branches. |
| `code/platform/linux/` | Win32 header stand-ins. `ms_compat.h` is force-included into every Linux translation unit. |
| `code/win32_compat.cpp` | POSIX implementations of Win32 calls, including `Host_Path`, `Host_Fopen` and the directory listing cache; compiled only when `OPENTS_LINUX` is defined. |
| `code/sdl/sdlwindow.cpp` | The Linux window, its OpenGL ES context, and the cursor and button queries. |
| `code/utf8.cpp` | The text code page used for INI text and bitmap fonts. |
| `thirdparty/patches/` | Patches to bgfx and bx, applied by `thirdparty/apply-patches.cmake`. |
| `tools/port/` | `long_to_int.py`, `gen_language_table.py`. |
| `port/launcher/` | `OpenTSLauncher`, an SDL3 program that writes `launcher.cfg`, `opents.gptk` and `launcher.env`. |
| `port/portmaster/` | `OpenTS.sh`, `port.json`, the default `opents.gptk`. |
| `.github/workflows/linux.yml` | CI for aarch64 (builds the package) and x86_64. |

Linux-only code sits behind `#ifdef OPENTS_LINUX` or in `code/platform/linux/`. Do not change what Windows builds compile.

### Rules for code you write

- **Never use `long` or `unsigned long`.** Linux gives them 64 bits; saves, network packets and file structures need 32. Use `int`, `unsigned int` or the `<cstdint>` types. After merging upstream, run `python3 tools/port/long_to_int.py code` again and review the diff. Keep `long` only where a third-party interface demands it (for example RmlUi's `Seek(FileHandle, long, int)` in `code/ui/rml/rmlfile.*`).
- Do not use `%ld`, `%lu` or `%lx` for 32-bit values.
- `char` is signed on Windows and unsigned on ARM Linux by default. The Linux build passes `-fsigned-char`; do not remove it.
- Prefer adding a missing Win32 name to `code/platform/linux/windows.h` and `code/win32_compat.cpp` over editing many call sites. Edit a call site when the Windows feature has no meaning on Linux (window subclassing, single-instance mutex) and wrap it in `#ifdef OPENTS_LINUX`.
- Game data uses Windows paths and ignores case. Open files through the engine's file classes or `Host_Fopen`; a plain `fopen` with a Windows path fails on Linux.
- `__declspec(property(...))`, `__cdecl` and the other MSVC extensions compile because the Linux build uses clang with `-fms-extensions`. GCC cannot build this code.
- Settings that must reach the game from the launcher travel as environment variables (`OPENTS_TEXT_CODEPAGE`, `OPENTS_SCREEN_SIZE`, `OPENTS_STRETCH_MOVIES`) and are read under `#ifdef OPENTS_LINUX`. Do not rewrite the user's `SUN.INI`.

### Build and test

```bash
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Release -DOPENTS_EXPERIMENTAL_LINUX=ON -DOPENTS_LINUX_GLES=ON
cmake --build build --target OpenTS OpenTSLauncher -- -k 0   # -k 0 reports every error, not only the first
```

You can run the game on a machine without a GPU or a display by using a virtual X server and Mesa software rendering:

```bash
Xvfb :99 -screen 0 1024x768x24 &
DISPLAY=:99 LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy \
  build/bin/Game -DATADIR=/path/to/game-files
```

Take screenshots with `import -window root shot.png`, and send mouse input with `xdotool` (move the pointer in small steps before a click). The engine log is `~/.local/state/OpenTS/DEBUG_*.LOG`.

The demo version of the game has no `TSDEMO.MAP`, so a mission cannot be started from it; only start-up and the menus can be tested without the full game.

`OpenTSLauncher --print-gptk` prints the layout for the saved settings, and `--write-only` writes the three output files without opening a window. Use both in checks that have no gamepad.

### Reading the log

| Log line | Meaning |
| --- | --- |
| `SDL: window ... video driver ...` | The window size and the SDL video driver chosen. |
| `Video: renderer is OpenGL ES 3.1`, `Video: frame WxH in WxH at X,Y size WxH` | The renderer and where the frame sits in the window. |
| `Audio: ...` | The sound device. If it is missing, the engine found no output. |
| `Text code page is N` | The code page for INI text and bitmap fonts. |
| `Bootstrap..... ` followed by mix names | Archives found at start-up. An archive that fails here is skipped. |
| `Input: mouse button N down/up at x,y` | The first 12 clicks that reached the game. No lines after a click means the click never arrived. |
| `Tile file ... could not be read completely` | A game file is cut short; check the copy of the game folder. |
| `Allocation request of N bytes` with a backtrace | A request above 256 MB; the backtrace names the caller. A crash also prints a backtrace. |

### Problems the port has already met

| Symptom | Cause and fix |
| --- | --- |
| Encrypted `.mix` headers decode to garbage (negative sizes) | glibc defines `BIG_ENDIAN` on every system, so the Base64 decoder took the big-endian branch. It now tests the byte order itself. |
| Black screen at start | The engine waited for window focus that KMSDRM never sends. The Linux window now starts focused. |
| Mouse buttons and keys do nothing, the pointer moves | The message loop returned at once because the main window handle was null. The Linux window now returns a non-null handle. |
| Map scrolls to the top-left corner by itself | On Wayland `SDL_GetGlobalMouseState` returns (0,0) while the window has no pointer focus. The engine now reads `SDL_GetMouseState`. |
| Picture stays small in a corner | The window was created at the frame size. It is now created at the display size and the frame is scaled inside it. |
| Load of a mission takes tens of seconds | Every file open rescanned each directory of its path. Lookups now go through a cached listing that is cleared when the game creates, deletes, copies or moves a file. |
| Cyrillic shows as `?` or garbage | INI text and bitmap fonts were read as Windows-1252, and the `WideCharToMultiByte` stand-in ignored code pages. A text code page now applies to both. |
| Start or Enter does nothing | gptokeyb has no key named `return`; the names are `enter`, `esc`, `leftctrl`, `leftshift`. |
| `mouse_scale` has no effect | With `deadzone_mode` set, gptokeyb uses `deadzone_scale` instead. |
| Crash in `Build_Preview_Tiles` | A tile file read returned fewer bytes than expected and left no image data. The loader now checks the read and the preview code checks for no data. |

### Keeping up with upstream

```bash
git remote add upstream https://github.com/OpenTS-Developers/OpenTS
git fetch upstream && git rebase upstream/main
python3 tools/port/long_to_int.py code
```

### Backlog an agent can pick up

1. Replace the GDI text stubs (`WS_Get_Font`, `OD_Draw_Text`, the pause label in `tactical.cpp`) with text drawn by the engine's own fonts.
2. Find the cause of the crash seen after raising the in-game game speed. Ask for the log; it now holds a backtrace.
3. Draw the menus at 4:3 scale when the game size is larger than 640x480 (see `ROADMAP.md` for why this was left out).
4. Test save and load, and multiplayer between ARM and Windows.
5. Measure frame times on RK3326 and reduce the cost per frame.
6. Write the PortMaster submission files once a second device confirms the package.

## Русский

Руководство объясняет агенту, как работать над Linux-портом, не ломая сборку под Windows и правила репозитория.

### Прочитать сначала

1. `AGENTS.md` (правила репозитория), `code/AGENTS.md` (правила для исходников), `CONTRIBUTING.md`, `docs/BUILDING.md`, `docs/STYLE.md`.
2. `docs/port/README.ru.md`: состояние и устройство порта. Таблица состояния — единственное место, где написано, что работает.
3. `docs/port/PORTMASTER.md`: пакет, лаунчер и файлы, которые он пишет.

### Жёсткие правила (из `AGENTS.md`)

- Не пишите issue, pull request, комментарии к ревью и другие сообщения, адресованные мейнтейнерам основного проекта. Готовьте только код, тесты, документацию и локальные коммиты.
- Не добавляйте в коммиты строки `Co-authored-by` и отметки об участии ИИ.
- Тема коммита в повелительном наклонении, не длиннее 72 символов; тело по умолчанию не нужно.
- Никогда не коммитьте файлы игры, оригинальные бинарники, результаты сборки, учётные данные и состояние IDE. Файлы игры — собственная копия пользователя, их никуда не выкладывают.
- Успешная сборка не доказывает работу. Пишите, что именно запускали и где.
- Механические правки держите в отдельных коммитах от изменений поведения.

### Устройство порта

| Путь | Что там |
| --- | --- |
| `CMakeLists.txt`, `code/CMakeLists.txt`, `code/vqalib/CMakeLists.txt`, `thirdparty/CMakeLists.txt` | Ветки `OPENTS_EXPERIMENTAL_LINUX` и `OPENTS_LINUX_GLES`. |
| `code/platform/linux/` | Заменители заголовков Win32. `ms_compat.h` подключается принудительно во все единицы трансляции Linux. |
| `code/win32_compat.cpp` | Реализации вызовов Win32 на POSIX, включая `Host_Path`, `Host_Fopen` и кэш списков каталогов; компилируется только при `OPENTS_LINUX`. |
| `code/sdl/sdlwindow.cpp` | Окно Linux, его контекст OpenGL ES и запросы положения курсора и кнопок. |
| `code/utf8.cpp` | Кодовая страница текста INI и растровых шрифтов. |
| `thirdparty/patches/` | Патчи для bgfx и bx; применяются из `thirdparty/apply-patches.cmake`. |
| `tools/port/` | `long_to_int.py`, `gen_language_table.py`. |
| `port/launcher/` | `OpenTSLauncher`, программа на SDL3, которая пишет `launcher.cfg`, `opents.gptk` и `launcher.env`. |
| `port/portmaster/` | `OpenTS.sh`, `port.json`, `opents.gptk` по умолчанию. |
| `.github/workflows/linux.yml` | CI для aarch64 (собирает пакет) и x86_64. |

Код только для Linux лежит за `#ifdef OPENTS_LINUX` или в `code/platform/linux/`. Не меняйте то, что компилируют сборки Windows.

### Правила для вашего кода

- **Не используйте `long` и `unsigned long`.** В Linux у них 64 бита, а сохранениям, сетевым пакетам и структурам файлов нужны 32. Берите `int`, `unsigned int` или типы из `<cstdint>`. После слияния с основным проектом снова запустите `python3 tools/port/long_to_int.py code` и просмотрите diff. Оставляйте `long` только там, где его требует сторонний интерфейс (например, `Seek(FileHandle, long, int)` из RmlUi в `code/ui/rml/rmlfile.*`).
- Не используйте `%ld`, `%lu` и `%lx` для 32-битных значений.
- `char` в Windows знаковый, а в Linux на ARM по умолчанию беззнаковый. Сборка под Linux передаёт `-fsigned-char`; не убирайте его.
- Недостающее имя Win32 лучше добавить в `code/platform/linux/windows.h` и `code/win32_compat.cpp`, чем править много мест вызова. Место вызова правьте, когда возможность Windows на Linux не имеет смысла (подкласс окна, мьютекс единственного экземпляра), и оборачивайте в `#ifdef OPENTS_LINUX`.
- Данные игры используют пути Windows и не различают регистр. Открывайте файлы через файловые классы движка или `Host_Fopen`; обычный `fopen` с путём Windows на Linux не сработает.
- `__declspec(property(...))`, `__cdecl` и другие расширения MSVC компилируются, потому что Linux-сборка использует clang с `-fms-extensions`. GCC этот код собрать не может.
- Настройки, которые лаунчер передаёт игре, идут переменными окружения (`OPENTS_TEXT_CODEPAGE`, `OPENTS_SCREEN_SIZE`, `OPENTS_STRETCH_MOVIES`) и читаются под `#ifdef OPENTS_LINUX`. Не переписывайте `SUN.INI` пользователя.

### Сборка и проверка

Команды сборки те же, что в английском разделе. Ключ `-k 0` показывает все ошибки, а не только первую.

Игру можно запустить на машине без GPU и экрана: виртуальный X-сервер плюс программный рендер Mesa.

```bash
Xvfb :99 -screen 0 1024x768x24 &
DISPLAY=:99 LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy \
  build/bin/Game -DATADIR=/путь/к/файлам/игры
```

Снимки экрана делайте командой `import -window root shot.png`, мышью управляйте через `xdotool` (перед щелчком двигайте указатель мелкими шагами). Журнал движка лежит в `~/.local/state/OpenTS/DEBUG_*.LOG`.

В демо-версии игры нет `TSDEMO.MAP`, поэтому миссию из неё не запустить; без полной игры проверяются только старт и меню.

`OpenTSLauncher --print-gptk` выводит раскладку для сохранённых настроек, а `--write-only` записывает три выходных файла без окна. Используйте их там, где нет геймпада.

### Как читать журнал

| Строка журнала | Значение |
| --- | --- |
| `SDL: window ... video driver ...` | Размер окна и выбранный видеодрайвер SDL. |
| `Video: renderer is OpenGL ES 3.1`, `Video: frame WxH in WxH at X,Y size WxH` | Рендерер и положение кадра в окне. |
| `Audio: ...` | Звуковое устройство. Если строки нет, движок не нашёл выход звука. |
| `Text code page is N` | Кодовая страница текста INI и растровых шрифтов. |
| `Bootstrap..... ` и имена архивов | Архивы, найденные при старте. Архив, который здесь не открылся, пропускается. |
| `Input: mouse button N down/up at x,y` | Первые 12 щелчков, дошедших до игры. Нет строк после щелчка — щелчок не дошёл. |
| `Tile file ... could not be read completely` | Файл игры обрезан; проверьте копию папки игры. |
| `Allocation request of N bytes` и трассировка | Запрос больше 256 МБ; трассировка называет вызывающего. При падении трассировка тоже печатается. |

### С чем порт уже сталкивался

| Признак | Причина и исправление |
| --- | --- |
| Заголовки зашифрованных `.mix` расшифровываются в мусор (отрицательные размеры) | glibc определяет `BIG_ENDIAN` в любой системе, и декодер Base64 шёл по ветке для big-endian. Теперь он сам проверяет порядок байт. |
| Чёрный экран при старте | Движок ждал фокуса окна, а KMSDRM его не присылает. Окно Linux теперь стартует в фокусе. |
| Кнопки мыши и клавиши не работают, указатель двигается | Цикл сообщений сразу выходил, потому что дескриптор главного окна был пустым. Окно Linux теперь отдаёт непустой дескриптор. |
| Карта сама уезжает в левый верхний угол | На Wayland `SDL_GetGlobalMouseState` возвращает (0,0), пока у окна нет фокуса указателя. Движок теперь читает `SDL_GetMouseState`. |
| Картинка маленькая в углу | Окно создавалось размером кадра. Теперь оно создаётся размером экрана, а кадр масштабируется внутри. |
| Загрузка миссии занимает десятки секунд | Каждое открытие файла заново сканировало все каталоги пути. Теперь поиск идёт по кэшу списка файлов, который сбрасывается, когда игра создаёт, удаляет, копирует или переносит файл. |
| Кириллица в виде `?` или мусора | Текст INI и растровые шрифты читались как Windows-1252, а замена `WideCharToMultiByte` игнорировала кодовые страницы. Теперь кодовая страница текста действует в обоих местах. |
| Start или Enter не срабатывают | В gptokeyb нет клавиши `return`; названия `enter`, `esc`, `leftctrl`, `leftshift`. |
| `mouse_scale` ни на что не влияет | Если задан `deadzone_mode`, gptokeyb берёт `deadzone_scale`. |
| Падение в `Build_Preview_Tiles` | Чтение файла тайлов вернуло меньше байт, чем нужно, и данных изображения не осталось. Загрузчик теперь проверяет чтение, а код предпросмотра проверяет отсутствие данных. |

### Синхронизация с основным проектом

Добавьте удалённый репозиторий `upstream`, выполните `git fetch upstream && git rebase upstream/main` и снова запустите `tools/port/long_to_int.py`.

### Задачи, которые может взять агент

1. Заменить заглушки текста GDI (`WS_Get_Font`, `OD_Draw_Text`, надпись паузы в `tactical.cpp`) текстом, который рисуют шрифты самого движка.
2. Найти причину вылета после повышения скорости игры в её настройках. Попросите журнал: в нём теперь есть трассировка.
3. Растягивать меню до 4:3 при размере игры больше 640x480 (почему задачу отложили, см. `ROADMAP.md`).
4. Проверить сохранение и загрузку и сетевую игру между ARM и Windows.
5. Измерить время кадра на RK3326 и снизить стоимость кадра.
6. Подготовить файлы для отправки в PortMaster, когда второе устройство подтвердит пакет.
