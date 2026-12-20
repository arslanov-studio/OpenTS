# Roadmap / План

Each row has both languages. / В каждой строке есть оба языка.

| # | Stage / Этап | State / Состояние |
| --- | --- | --- |
| 0 | Audit of Windows and x86 dependencies. / Аудит зависимостей от Windows и x86. | Done / Готово |
| 1 | Linux build with clang. / Сборка под Linux clang. | Done: x86_64 and aarch64 build in CI. / Готово: x86_64 и aarch64 собираются в CI. |
| 2 | OpenGL ES renderer. / Рендерер OpenGL ES. | Done: runs on the tested handheld. / Готово: работает на проверенной консоли. |
| 3 | Run with original game files. / Запуск с оригинальными файлами. | Done: menu, sound, movies and the first GDI mission on a handheld. / Готово: меню, звук, ролики и первая миссия GDI на консоли. |
| 4 | Gamepad control through gptokeyb. / Управление геймпадом через gptokeyb. | Done for pointer, clicks and scrolling. / Готово для указателя, щелчков и прокрутки. |
| 5 | Launcher with button assignment, D-pad pointer, text code page and screen size. / Лаунчер с назначением кнопок, указателем на крестовине, кодовой страницей и размером экрана. | Built; D-pad pointer and remapping are not confirmed on a device. / Написан; указатель на крестовине и переназначение на устройстве не подтверждены. |
| 6 | PortMaster package. / Пакет PortMaster. | Built by CI; not submitted. / Собирается в CI; не отправлен. |
| 7 | Test on the R36S and other firmwares. / Проверка на R36S и других прошивках. | Not started. / Не начато. |
| 8 | Performance measurements on RK3326. / Измерение скорости на RK3326. | Not started. / Не начато. |

## Open items / Открытые задачи

- Replace the GDI text stubs (pause label) with text drawn by the engine's fonts. / Заменить заглушки текста GDI (надпись паузы) текстом, который рисуют шрифты движка.
- Draw the menus at 4:3 scale when the game size is larger than 640x480. This needs the frame to switch to 640x480 outside missions, which touches mission start and end; it was left out because it could not be tested without a mission. / Растягивать меню до 4:3 при размере игры больше 640x480. Для этого кадр должен переключаться на 640x480 вне миссий, что затрагивает начало и конец миссии; задачу отложили, потому что её нельзя проверить без миссии.
- Find the cause of the crash reported after raising the in-game game speed. / Найти причину вылета, о котором сообщили после повышения скорости игры в её настройках.
- Try save and load, and multiplayer between ARM and Windows. / Проверить сохранение и загрузку и сетевую игру между ARM и Windows.
- Submit the package to PortMaster once a second device has confirmed it. / Отправить пакет в PortMaster, когда его подтвердит второе устройство.
