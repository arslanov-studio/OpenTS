# OpenTS для Linux-консолей (R36S и похожие)

[English](README.md) · **Русский** · [Roadmap / План](ROADMAP.md) · [Руководство для LLM / Guide for LLM agents](LLM-GUIDE.md) · [PortMaster](PORTMASTER.md)

Этот форк переносит [OpenTS](https://github.com/OpenTS-Developers/OpenTS), открытый движок *Command & Conquer: Tiberian Sun*, на Linux для ARM-консолей вроде R36S и упаковывает его для [PortMaster](https://portmaster.games/). Это независимый эксперимент. Основной проект поддерживает только Windows и Visual Studio 2022, см. [docs/BUILDING.md](../BUILDING.md).

## Состояние

| Что | Состояние |
| --- | --- |
| Сборка на Linux x86_64 (clang) | Компилируется и линкуется. |
| Запуск на Linux x86_64 | Запускается, открывает окно и останавливается на старте графики: на тестовой машине не было GPU. |
| Игра с оригинальными файлами | Не проверялось. |
| Сборка под aarch64 с OpenGL ES | Настроена в CI, ещё не запускалась. |
| Запуск на консоли | Не проверялось. |
| Пакет PortMaster | Только заготовка (`port/portmaster/`). |
| Лаунчер с назначением кнопок | В планах. |

Только эта таблица утверждает, что работает. Меняйте её, когда проверили очередной пункт, и пишите, как именно проверяли.

## Что понадобится

- Копия *Tiberian Sun* (файлы `.mix` из версии *Command & Conquer The Ultimate Collection* в Steam или EA App). Проект не содержит и не распространяет файлы игры.
- Консоль с Linux-прошивкой, которую поддерживает PortMaster. Целевые прошивки: dArkOS и ROCKNIX на устройствах с RK3326, например R36S.

## Сборка

Нужны: clang 16 или новее, CMake 3.23 или новее, Ninja, Python 3, стандартная библиотека C++ с `std::format` и форматированием времени (libstdc++ 13 или новее), а также пакеты разработки libdrm, gbm, EGL, GLES, udev и xkbcommon (на настольном ПК ещё Wayland, X11 и ALSA).

```bash
git clone --recurse-submodules https://github.com/arslanov-studio/opents
cd opents && git checkout port/linux-aarch64

# Проверка на ПК (x86_64, настольный OpenGL):
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Release -DOPENTS_EXPERIMENTAL_LINUX=ON
cmake --build build --target OpenTS

# Вариант для консолей (OpenGL ES, без X11):
cmake -S . -B build-gles -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_BUILD_TYPE=Release -DOPENTS_EXPERIMENTAL_LINUX=ON -DOPENTS_LINUX_GLES=ON -DSDL_X11=OFF
cmake --build build-gles --target OpenTS
```

Исполняемый файл: `build/bin/Game`. Папка `ui` рядом с ним должна лежать вместе с ним. Запуск: `-DATADIR=/путь/к/файлам/tiberian-sun`.

Workflow GitHub Actions `.github/workflows/linux.yml` собирает пакет для aarch64 при каждом push в ветки `port/**` и выкладывает его как артефакт.

## Как устроен порт

| Часть | Назначение |
| --- | --- |
| `code/platform/linux/` | Заголовки, заменяющие `windows.h` и другие заголовки Win32. Типы сохраняют ширину как в Win32. |
| `code/win32_compat.cpp` | Версии вызовов Win32 на POSIX: файлы, поиск в каталогах, время и копия вызовов GDI в памяти для программного кадрового буфера. |
| `tools/port/long_to_int.py` | Заменяет `long` на `int`. В Windows у `long` 32 бита, в Linux 64, а сохранения и сетевые пакеты хранят эти размеры. |
| `tools/port/gen_language_table.py` | Строит таблицу строк интерфейса из `language.rc`, поэтому `Language.dll` на Linux не нужен. |
| `OPENTS_EXPERIMENTAL_LINUX` | Переключатель CMake для сборки под Linux. Настройки сборок Windows не меняются. Замена `long` затрагивает и исходники Windows, но там `long` и `int` оба 32-битные, поэтому ширина ни одного типа не меняется. |
| `OPENTS_LINUX_GLES` | Собирает bgfx под OpenGL ES 3.1 и делает его рендерером по умолчанию. |

## Известные пробелы

- Текст, который движок рисует шрифтами Windows GDI (например, надпись паузы), не отображается.
- Отмена захвата мыши на уровне окна, проверка единственного экземпляра и запрос версии файла на Linux ничего не делают.
- Сетевая игра между Linux ARM и Windows не пробовалась и может рассинхронизироваться из-за различий в вычислениях с плавающей точкой. Одиночная игра это не затрагивает.
- Сохранения из Linux-сборки должны совпадать по формату с Windows, но это не сравнивалось.

## Лицензия

OpenTS распространяется по GPL-3.0-or-later с дополнительными условиями для материалов, происходящих из исходного кода Electronic Arts, см. [LICENSE.md](../../LICENSE.md). Изменения для Linux в этом форке идут под той же лицензией. Проект не связан с Electronic Arts и не одобрен ею.
