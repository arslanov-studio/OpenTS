# Roadmap / План

[English / Русский: each row has both languages.]

| # | Stage / Этап | State / Состояние |
| --- | --- | --- |
| 0 | Audit of Windows and x86 dependencies. / Аудит зависимостей от Windows и x86. | Done / Готово |
| 1 | Linux x86_64 build with clang. / Сборка под Linux x86_64 clang. | Done: compiles, links, starts. / Готово: собирается, линкуется, запускается. |
| 2 | OpenGL ES renderer for Mali GPUs. / Рендерер OpenGL ES для GPU Mali. | Code added; untested on a device. / Код добавлен; на устройстве не проверен. |
| 3 | aarch64 build in CI. / Сборка aarch64 в CI. | Workflow written; first run pending. / Workflow написан; первый запуск впереди. |
| 4 | Run with original game files on a PC. / Запуск с оригинальными файлами на ПК. | Needs the game files. / Нужны файлы игры. |
| 5 | Gamepad control through gptokeyb. / Управление геймпадом через gptokeyb. | Default layout written (`port/portmaster/opents/opents.gptk`). / Раскладка по умолчанию написана. |
| 6 | Performance on RK3326 (Cortex-A35, 1 GB RAM, 640x480). / Производительность на RK3326. | Not started. / Не начато. |
| 7 | PortMaster package and submission. / Пакет PortMaster и его отправка. | Skeleton. / Заготовка. |
| 8 | Launcher with button assignment. / Лаунчер с назначением кнопок. | Planned (see below). / В планах (см. ниже). |

## Launcher with button assignment / Лаунчер с назначением кнопок

**English.** After the game runs on a device, add a small launcher that starts before `Game`. It shows the actions the game needs (select, command, stop, guard, group, scroll, menu), lets the player press a handheld button for each, and writes the result to `opents.gptk`. It also offers presets and a reset to the default layout. The launcher must work with the D-pad and face buttons only, because many handhelds have no touch screen.

**Русский.** Когда игра заработает на устройстве, нужно добавить небольшой лаунчер, который запускается перед `Game`. Он показывает действия, нужные игре (выбор, команда, стоп, охрана, группа, прокрутка, меню), позволяет нажать кнопку консоли для каждого из них и записывает результат в `opents.gptk`. Также нужны готовые наборы и сброс к раскладке по умолчанию. Лаунчер должен управляться крестовиной и основными кнопками, потому что у многих консолей нет сенсорного экрана.

## Open questions / Открытые вопросы

- Whether 1 GB of RAM and a Cortex-A35 run the game at a playable speed at 640x480. / Хватит ли 1 ГБ ОЗУ и Cortex-A35 для играбельной скорости при 640x480.
- Whether PortMaster accepts a port built from a Windows-first engine with a compatibility layer. / Примет ли PortMaster порт движка с уровнем совместимости.
- How the original movies (VQA) and music behave on ARM. / Как на ARM работают оригинальные ролики (VQA) и музыка.
