# OpenTS for Android 4.4 · ARMv7

This experimental target uses the Linux port from `arslanov-studio/OpenTS` at
`007b8634`. The Android app runs the engine locally. No PC, root or network
connection is part of the design. [Build 4](https://github.com/arslanov-studio/OpenTS/actions/runs/52758274652)
compiled commit `b4956314`, passed the controls test and verified the APK signature
for API 19. **Launch on Android hardware remains unverified.** The PortMaster test results apply only to Linux.

## Что понадобится

Нужны Android 4.4 (API 19), процессор ARMv7 с VFPv3-D16 и свои файлы
Tiberian Sun. В заголовке бинарного файла указаны Linux 3.2 и NEON.
На устройствах без NEON совместимость неизвестна. Совместимость с конкретной прошивкой зависит от ядра и
возможности запустить движок из внутренней папки приложения. Пока нет
звука. Возможны ошибки отрисовки меню. Скорость на устройстве неизвестна.

1. Скачайте [архив сборки №4](https://github.com/arslanov-studio/OpenTS/actions/runs/52758274652/artifacts/18244781196), распакуйте и установите APK.
   Для скачивания может потребоваться вход в GitHub. Срок хранения архива — до 30 марта 2027 года.
2. Откройте **OpenTS ARMv7**. Скопируйте содержимое папки игры в каталог,
   который приложение покажет на первом экране. Пример пути во внутренней памяти
   — `Android/data/studio.arslanov.opents/files/gamedata/TIBSUN.MIX`.
   Скопируйте также остальные архивы, INI и подпапки.
3. Откройте **Настройки управления и языка**. Для русских ресурсов оставьте
   **Кириллица 1251**, для английских выберите **Western 1252**.
   Нажмите **Сохранить**, затем **Запустить игру**.
4. Если игра закрывается, проверьте `engine.log` рядом с папкой `gamedata`.
   Для диагностики нужны модель устройства, версия Android, текст ошибки и журнал.

**Перед удалением приложения скопируйте свои данные в другое место.**
Тестовые APK подписываются разными ключами. Для замены сборки может
потребоваться удаление предыдущей версии. Android может удалить её файлы,
включая `gamedata`, настройки и сохранения.

### Управление

| Действие | Геймпад по умолчанию | Сенсор |
| --- | --- | --- |
| Выбрать или отдать приказ | A | Коснуться цели |
| Выделить рамкой | Удерживать A и двигать левый стик | Провести пальцем |
| Правый клик | B | Нажать ПКМ, затем коснуться цели |
| Прокрутить карту | Правый стик или крестовина | Вести курсор к краю карты |
| Подтвердить / отменить | Start / Select | Enter / Esc или системная кнопка «Назад» для Esc |
| S / G | X / Y | — |
| Ctrl / Shift | L1 / R1 | — |
| X / Tab | L2 / R2 | — |

Левый стик двигает курсор. Можно переназначить 12 кнопок, включая L3 и R3,
изменить скорость и мёртвую зону. Повторное нажатие **ПКМ** отменяет
ожидание правого клика. **Выход** или аппаратная кнопка **Menu** завершают процесс после подтверждения.
Предварительно сохраните игру. Сохранения между Linux ARM64 и ARMv7
переносить не следует.

## Build and test

On Ubuntu 24.04 install Clang 18, g++-arm-linux-gnueabihf, CMake, Ninja,
Git, Python 3, JDK 17, unzip and the Android SDK. Set `ANDROID_HOME` and
install SDK platform 35 and Build Tools 35.0.0. Run from the repository root.

```sh
git submodule update --init --recursive
javac --release 8 -encoding UTF-8 -d build/controls port/android/src/Controls.java port/android/tests/ControlsTest.java
java -ea -cp build/controls studio.arslanov.opents.ControlsTest
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=port/android/armv7.cmake -DOPENTS_KITKAT=ON
cmake --build build --target OpenTS --parallel 4
arm-linux-gnueabihf-strip build/bin/Game
bash port/android/package.sh
```

The [workflow](../../.github/workflows/android-4.4.yml) checks a small static
ARM program with QEMU. The APK step verifies the signature for API 19 and
the manifest minimum. Output goes to `build/kitkat/`. The temporary signing
key is discarded after packaging. The test APK includes the engine, repository
UI and notices. Supply your own game files separately.

### Implementation and test boundaries

The Java activity uses Android views, gamepad events and a 640×480 bitmap.
The child is a static ARM Linux executable with its own C++ runtime. It needs a
compatible Linux kernel and permission to execute from the app's private
files directory. Leave device security settings unchanged if launch fails.

SDL3 runs its Linux dummy video driver. The software renderer composites
the RGB565 game surface and RmlUi geometry. The activity reads 614400 bytes
per frame from the output pipe. Input packets carry six bytes (action, pressed,
little-endian X and Y). The engine dispatches them through its SDL event path.
The Android target omits audio output, stencil clipping and ImGui developer
overlays. The Linux and Windows targets retain their existing renderers.

For the first device test, check startup without data, then with data, the
main menu, a mission, selection by dragging, right click, edge scrolling,
pause/resume and controller reconnection. Verify settings after restarting
the app. Keep saves on the build that created them.
