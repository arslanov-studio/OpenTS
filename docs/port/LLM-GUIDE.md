# Guide for LLM agents and new contributors / Руководство для LLM-агентов и новых участников

[English](#english) · [Русский](#русский)

## English

This guide tells an agent how to work on the Linux port without breaking the Windows build or the repository rules.

### Read first

1. `AGENTS.md` (repository rules), `code/AGENTS.md` (source rules), `CONTRIBUTING.md`, `docs/BUILDING.md`, `docs/STYLE.md`.
2. `docs/port/README.md` for status and layout. Its status table is the single record of what works.

### Hard rules (from `AGENTS.md`)

- Do not write issues, pull requests, review comments or other messages addressed to upstream maintainers. Prepare code, tests, documentation and local commits only.
- Do not add `Co-authored-by` or AI-attribution lines to commits.
- Commit subjects are imperative and at most 72 characters; omit the body by default.
- Never commit game files, original binaries, build output, credentials or IDE state.
- A build result is not runtime evidence. State what you ran and where.
- Keep mechanical changes in separate commits from behaviour changes.

### Layout of the port

| Path | What it holds |
| --- | --- |
| `CMakeLists.txt`, `code/CMakeLists.txt`, `code/vqalib/CMakeLists.txt`, `thirdparty/CMakeLists.txt` | `OPENTS_EXPERIMENTAL_LINUX` and `OPENTS_LINUX_GLES` branches. |
| `code/platform/linux/` | Win32 header stand-ins. `ms_compat.h` is force-included into every Linux translation unit. |
| `code/win32_compat.cpp` | POSIX implementations of Win32 calls; compiled only when `OPENTS_LINUX` is defined. |
| `tools/port/` | `long_to_int.py`, `gen_language_table.py`. |
| `port/portmaster/` | PortMaster launcher, `port.json`, gamepad layout. |
| `.github/workflows/linux.yml` | CI for aarch64 and x86_64. |

Linux-only code sits behind `#ifdef OPENTS_LINUX` or in `code/platform/linux/`. Do not change what Windows builds compile.

### Rules for code you write

- **Never use `long` or `unsigned long`.** Linux gives them 64 bits; saves, network packets and file structures need 32. Use `int`, `unsigned int` or the `<cstdint>` types. After merging upstream, run `python3 tools/port/long_to_int.py code` again and review the diff. Keep `long` only where a third-party interface demands it (for example RmlUi's `Seek(FileHandle, long, int)` in `code/ui/rml/rmlfile.*`).
- Do not use `%ld`, `%lu` or `%lx` for 32-bit values.
- Prefer adding a missing Win32 name to `code/platform/linux/windows.h` and `code/win32_compat.cpp` over editing many call sites. Edit a call site when the Windows feature has no meaning on Linux (window subclassing, single-instance mutex) and wrap it in `#ifdef OPENTS_LINUX`.
- `__declspec(property(...))`, `__cdecl` and the other MSVC extensions compile because the Linux build uses clang with `-fms-extensions`. GCC cannot build this code.

### Build and test

```bash
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Release -DOPENTS_EXPERIMENTAL_LINUX=ON
cmake --build build --target OpenTS -- -k 0      # -k 0 reports every error, not only the first
```

Without game files or a GPU you can still check start-up:

```bash
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/bin/Game
gdb -batch -ex 'catch syscall exit_group' -ex run -ex 'bt 8' --args build/bin/Game
```

The second command shows who ends the process. At the time of writing it ends in `WinMain` after `Video_Init` fails because there is no GPU.

### Keeping up with upstream

```bash
git remote add upstream https://github.com/OpenTS-Developers/OpenTS
git fetch upstream && git rebase upstream/main
python3 tools/port/long_to_int.py code
```

### Backlog an agent can pick up

1. Run the first CI build on aarch64 and fix what fails.
2. Replace the GDI text stubs (`WS_Get_Font`, `OD_Draw_Text`, the pause label in `tactical.cpp`) with text drawn by the engine's own fonts.
3. Test with real game files on a desktop: menus, a skirmish, save and load.
4. Write the button-mapping launcher (see `ROADMAP.md`).
5. Profile on RK3326 and reduce cost per frame.

## Русский

Руководство объясняет агенту, как работать над Linux-портом, не ломая сборку под Windows и правила репозитория.

### Прочитать сначала

1. `AGENTS.md` (правила репозитория), `code/AGENTS.md` (правила для исходников), `CONTRIBUTING.md`, `docs/BUILDING.md`, `docs/STYLE.md`.
2. `docs/port/README.ru.md`: состояние и устройство порта. Таблица состояния — единственное место, где написано, что работает.

### Жёсткие правила (из `AGENTS.md`)

- Не пишите issue, pull request, комментарии к ревью и другие сообщения, адресованные мейнтейнерам основного проекта. Готовьте только код, тесты, документацию и локальные коммиты.
- Не добавляйте в коммиты строки `Co-authored-by` и отметки об участии ИИ.
- Тема коммита в повелительном наклонении, не длиннее 72 символов; тело по умолчанию не нужно.
- Никогда не коммитьте файлы игры, оригинальные бинарники, результаты сборки, учётные данные и состояние IDE.
- Успешная сборка не доказывает работу. Пишите, что именно запускали и где.
- Механические правки держите в отдельных коммитах от изменений поведения.

### Устройство порта

| Путь | Что там |
| --- | --- |
| `CMakeLists.txt`, `code/CMakeLists.txt`, `code/vqalib/CMakeLists.txt`, `thirdparty/CMakeLists.txt` | Ветки `OPENTS_EXPERIMENTAL_LINUX` и `OPENTS_LINUX_GLES`. |
| `code/platform/linux/` | Заменители заголовков Win32. `ms_compat.h` подключается принудительно во все единицы трансляции Linux. |
| `code/win32_compat.cpp` | Реализации вызовов Win32 на POSIX; компилируется только при `OPENTS_LINUX`. |
| `tools/port/` | `long_to_int.py`, `gen_language_table.py`. |
| `port/portmaster/` | Скрипт запуска PortMaster, `port.json`, раскладка геймпада. |
| `.github/workflows/linux.yml` | CI для aarch64 и x86_64. |

Код только для Linux лежит за `#ifdef OPENTS_LINUX` или в `code/platform/linux/`. Не меняйте то, что компилируют сборки Windows.

### Правила для вашего кода

- **Не используйте `long` и `unsigned long`.** В Linux у них 64 бита, а сохранениям, сетевым пакетам и структурам файлов нужны 32. Берите `int`, `unsigned int` или типы из `<cstdint>`. После слияния с основным проектом снова запустите `python3 tools/port/long_to_int.py code` и просмотрите diff. Оставляйте `long` только там, где его требует сторонний интерфейс (например, `Seek(FileHandle, long, int)` из RmlUi в `code/ui/rml/rmlfile.*`).
- Не используйте `%ld`, `%lu` и `%lx` для 32-битных значений.
- Недостающее имя Win32 лучше добавить в `code/platform/linux/windows.h` и `code/win32_compat.cpp`, чем править много мест вызова. Место вызова правьте, когда возможность Windows на Linux не имеет смысла (подкласс окна, мьютекс единственного экземпляра), и оборачивайте в `#ifdef OPENTS_LINUX`.
- `__declspec(property(...))`, `__cdecl` и другие расширения MSVC компилируются, потому что Linux-сборка использует clang с `-fms-extensions`. GCC этот код собрать не может.

### Сборка и проверка

Команды те же, что в английском разделе выше. Ключ `-k 0` показывает все ошибки, а не только первую. Без файлов игры и без GPU можно проверить только старт: запустите `Game` с `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy`, а чтобы узнать, кто завершает процесс, используйте `gdb` с `catch syscall exit_group`. На момент написания процесс завершается в `WinMain` после неудачного `Video_Init`, потому что GPU нет.

### Синхронизация с основным проектом

Добавьте удалённый репозиторий `upstream`, выполните `git fetch upstream && git rebase upstream/main` и снова запустите `tools/port/long_to_int.py`.

### Задачи, которые может взять агент

1. Выполнить первую сборку CI для aarch64 и исправить ошибки.
2. Заменить заглушки текста GDI (`WS_Get_Font`, `OD_Draw_Text`, надпись паузы в `tactical.cpp`) текстом, который рисуют шрифты самого движка.
3. Проверить с настоящими файлами игры на ПК: меню, схватку, сохранение и загрузку.
4. Написать лаунчер с назначением кнопок (см. `ROADMAP.md`).
5. Измерить скорость на RK3326 и снизить стоимость кадра.
