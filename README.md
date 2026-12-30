# OpenTS · Android 4.4 · ARMv7

**[Скачать архив с тестовым APK · сборка №4](https://github.com/arslanov-studio/OpenTS/actions/runs/52758274652/artifacts/18244781196)**

Сборка прошла проверку подписи для Android 4.4. На устройстве запуск пока не проверяли.
Есть сенсорное управление и настройка геймпада. Звук отключён.

**[Установка, управление и сборка / Android guide](port/android/README.md)** · [GitHub Actions](https://github.com/arslanov-studio/OpenTS/actions?query=branch%3Aandroid-4.4)

This branch targets Android 4.4 (API 19) on 32-bit ARMv7. [Build 4](https://github.com/arslanov-studio/OpenTS/actions/runs/52758274652)
produced a signed test APK. Device testing is pending. The PortMaster package below is for Linux.

---

# OpenTS · Command & Conquer: Tiberian Sun · R36S / PortMaster

[Русский](#ru) · [English](#en) · [Разработчикам и ИИ / Developers & AI](#dev) · Linux ARM64

<a id="ru"></a>

## Русский

> **При разработке порта ориентировались на R36S.** Тесты проводили на **PowKiddy RGB20 Pro с Aurknix**. На самой R36S игру пока не проверяли.

**[Скачать OpenTS для PortMaster · 20.12.2026](https://github.com/arslanov-studio/OpenTS/releases/download/portmaster-2026.12.20/OpenTS-aarch64-portmaster.zip)** · [Релиз](https://github.com/arslanov-studio/OpenTS/releases/tag/portmaster-2026.12.20) · [SHA-256](https://github.com/arslanov-studio/OpenTS/releases/download/portmaster-2026.12.20/SHA256SUMS.txt)

В архиве есть движок, лаунчер и раскладка геймпада. Нужны **свои файлы Tiberian Sun** и консоль с 64-битным Linux, [PortMaster](https://portmaster.games/), OpenGL ES 3.1 и glibc 2.35 или новее.

### Установка

1. Распакуйте `OpenTS-aarch64-portmaster.zip` прямо в папку `ports` на карте памяти. Проверьте, что `OpenTS.sh` и папка `opents` лежат рядом.
2. Создайте `ports/opents/gamedata/`. Скопируйте туда **содержимое** папки установленной игры, включая архивы `.mix`, файлы `.ini` и подпапки. Пример правильного пути — `ports/opents/gamedata/TIBSUN.MIX`.
3. Обновите список игр или перезапустите оболочку. Откройте **Ports → OpenTS**. На экране **Press any button for settings** нажмите любую кнопку в течение двух секунд, иначе игра запустится автоматически.
4. Для русской версии выберите **Game text → Cyrillic (1251)**. Оставьте **Game size → 640×480** и нажмите **Start**. Выбор кодировки влияет на отображение текста. Для перевода нужны русские файлы игры.

<img src="docs/port/launcher.svg" width="480" alt="Схема меню OpenTS. Для русской версии в строке Game text выбрано Cyrillic (1251), размер игры 640×480.">

В лаунчере **↑ ↓** выбирают строку, **← →** меняют значение, **A** подтверждает выбор, **B** возвращает из меню кнопок. В **Buttons…** можно переназначить кнопки. Если карта движется сама, увеличьте **Stick dead zone**.

### Управление в игре

| На консоли | По умолчанию |
|---|---|
| Левый стик | Двигать курсор |
| Правый стик или крестовина | Прокручивать карту |
| **A** | Левая кнопка мыши. Удерживайте и ведите курсор, чтобы выделить группу рамкой |
| **B** | Правая кнопка мыши |
| **X** / **Y** | Клавиши `S` / `G` |
| **L1** / **R1** | `Ctrl` / `Shift` |
| **L2** / **R2** | `X` / `Tab` |
| **Start** / **Select** | `Enter` / `Esc` |
| **L3** / **R3** | Свободны для назначения |

**Если игра не запускается**, проверьте, что архивы `.mix` или `.MIX` лежат прямо в `gamedata`. Откройте `ports/opents/log.txt` до следующего запуска. Если видите `could not be read completely`, заново скопируйте указанный файл.

На PowKiddy проверили звук, ролики и первую миссию GDI до экрана результатов. Сохранение, загрузку и сетевую игру пока не проверяли. [Все настройки](docs/port/PORTMASTER.md#русский) · [Результаты тестов и ограничения](docs/port/README.ru.md)

---

<a id="en"></a>

## English

> **The R36S was the reference device for this port.** Hardware testing took place on a **PowKiddy RGB20 Pro running Aurknix**. The R36S itself remains untested.

**[Download OpenTS for PortMaster · 20 Dec 2026](https://github.com/arslanov-studio/OpenTS/releases/download/portmaster-2026.12.20/OpenTS-aarch64-portmaster.zip)** · [Release](https://github.com/arslanov-studio/OpenTS/releases/tag/portmaster-2026.12.20) · [SHA-256](https://github.com/arslanov-studio/OpenTS/releases/download/portmaster-2026.12.20/SHA256SUMS.txt)

The archive includes the engine, launcher and controller layout. You need **your own Tiberian Sun game files** and a handheld running ARM64 Linux with [PortMaster](https://portmaster.games/), OpenGL ES 3.1 and glibc 2.35 or later.

### Installation

1. Extract `OpenTS-aarch64-portmaster.zip` directly into `ports` on the SD card. Keep `OpenTS.sh` and the `opents` folder side by side.
2. Create `ports/opents/gamedata/`. Copy the **contents** of your installed game directory into it, including the `.mix` archives, `.ini` files and subfolders. Check for a path such as `ports/opents/gamedata/TIBSUN.MIX`.
3. Refresh the game list or restart the frontend. Open **Ports → OpenTS**. When you see **Press any button for settings**, press a button within two seconds to open the launcher settings. Otherwise the game starts automatically.
4. Start with **Game size → 640×480** and press **Start**. Leave **Game text** at **Western (1252)** for English files. The diagram shows **Cyrillic (1251)** for Russian files. This setting selects the text encoding.

<img src="docs/port/launcher.svg" width="480" alt="OpenTS launcher diagram showing the Cyrillic (1251) option for Russian game files and a game size of 640×480.">

In the launcher, **↑ ↓** select a row, **← →** change a value, **A** confirms and **B** returns from button settings. Open **Buttons…** to remap the controls. Increase **Stick dead zone** if the map scrolls on its own.

### In-game controls

| Control | Default action |
|---|---|
| Left stick | Move the pointer |
| Right stick or D-pad | Scroll the map |
| **A** | Left click. Hold and drag to select a group of units |
| **B** | Right click |
| **X** / **Y** | `S` / `G` |
| **L1** / **R1** | `Ctrl` / `Shift` |
| **L2** / **R2** | `X` / `Tab` |
| **Start** / **Select** | `Enter` / `Esc` |
| **L3** / **R3** | Unassigned |

**If the game fails to start**, check for `.mix` or `.MIX` files directly inside `gamedata`. Read `ports/opents/log.txt` before the next launch overwrites it. If you see `could not be read completely`, copy the named file again.

Handheld testing covered sound, movies and the first GDI mission through the score screen. Save, load and multiplayer remain untested. [Launcher settings](docs/port/PORTMASTER.md#english) · [Test results and limitations](docs/port/README.md)

---

<a id="dev"></a>

## Разработчикам и ИИ / Developers & AI

- **[Руководство для ИИ / LLM guide](docs/port/LLM-GUIDE.md)** · [AGENTS.md](AGENTS.md) · [CLAUDE.md](CLAUDE.md)
- [Сборка и устройство порта](docs/port/README.ru.md) · [Build and architecture](docs/port/README.md) · [План / Roadmap](docs/port/ROADMAP.md)
- [Linux port #17](https://github.com/arslanov-studio/OpenTS/actions/runs/50617856610) · [Исходники релиза / Release source](https://github.com/arslanov-studio/OpenTS/tree/42fea733ff7e0f246c2c36fdd6850620d4c69585) · [CI](.github/workflows/linux.yml)

[arslanov-studio](https://github.com/arslanov-studio) maintains this independent Linux port of [OpenTS](https://github.com/OpenTS-Developers/OpenTS). This project is unaffiliated with Electronic Arts.

[GPL-3.0-or-later and additional Section 7 terms](LICENSE.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Acknowledgements](ACKNOWLEDGEMENTS.md)
