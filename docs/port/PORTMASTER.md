# PortMaster package / Пакет PortMaster

## English

The package is `OpenTS.sh` plus the `opents` folder. CI stages it in the `OpenTS-aarch64-portmaster` artifact. To install by hand:

1. Copy `OpenTS.sh` into the ports folder of the handheld (for example `/roms/ports/`).
2. Copy the `opents` folder beside it. It must contain `Game`, `ui/`, `port.json` and `opents.gptk`.
3. Copy the Tiberian Sun files (`*.mix` and the rest of the game folder) into `opents/gamedata/`.
4. Restart the front end and start **OpenTS** from the Ports list.

The script writes `opents/log.txt` on every start; attach it to bug reports. The gamepad layout is `opents.gptk`: the left stick moves the pointer, `A` is the left mouse button, `B` the right one, the right stick and the D-pad scroll the map.

Known limit: the build has not run on a device yet, so the script, the layout and `port.json` are unverified.

## Русский

Пакет состоит из `OpenTS.sh` и папки `opents`. CI собирает его в артефакт `OpenTS-aarch64-portmaster`. Ручная установка:

1. Скопируйте `OpenTS.sh` в папку ports на консоли (например, `/roms/ports/`).
2. Рядом скопируйте папку `opents`. В ней должны быть `Game`, `ui/`, `port.json` и `opents.gptk`.
3. Скопируйте файлы Tiberian Sun (`*.mix` и остальную папку игры) в `opents/gamedata/`.
4. Перезапустите оболочку и запустите **OpenTS** из списка Ports.

Скрипт при каждом запуске пишет `opents/log.txt`; прикладывайте его к сообщениям об ошибках. Раскладка геймпада лежит в `opents.gptk`: левый стик двигает указатель, `A` — левая кнопка мыши, `B` — правая, правый стик и крестовина прокручивают карту.

Известное ограничение: сборка пока не запускалась на устройстве, поэтому скрипт, раскладка и `port.json` не проверены.
