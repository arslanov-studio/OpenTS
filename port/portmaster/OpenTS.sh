#!/bin/bash
# PortMaster launcher for OpenTS. Place this file in the ports folder beside the "opents" folder.

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source $controlfolder/control.txt
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR=/$directory/ports/opents
cd "$GAMEDIR" || exit 1

> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1

# The Tiberian Sun files (the .mix archives) go into "$GAMEDIR/gamedata".
if ! ls "$GAMEDIR"/gamedata/*.mix >/dev/null 2>&1 && ! ls "$GAMEDIR"/gamedata/*.MIX >/dev/null 2>&1; then
  echo "Tiberian Sun data not found in $GAMEDIR/gamedata"
  echo "Tiberian Sun-Daten fehlen / Файлы Tiberian Sun не найдены: $GAMEDIR/gamedata"
  sleep 8
  pm_finish
  exit 1
fi

export LD_LIBRARY_PATH="$GAMEDIR/libs.${DEVICE_ARCH}:$LD_LIBRARY_PATH"
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
export HOME="$GAMEDIR/home"
mkdir -p "$HOME"

# The game is driven by mouse and keyboard; gptokeyb turns the gamepad into both.
# Edit opents.gptk to change the button layout.
$GPTOKEYB "Game" -c "$GAMEDIR/opents.gptk" &
pm_platform_helper "$GAMEDIR/Game" >/dev/null

# The engine writes its own log under $HOME; copy it into log.txt so one file has everything.
(
  sleep 5
  debuglog=$(ls -t "$HOME"/.local/state/OpenTS/DEBUG_*.LOG 2>/dev/null | head -n 1)
  [ -n "$debuglog" ] && tail -n +1 -F "$debuglog" >> "$GAMEDIR/log.txt" 2>/dev/null
) &
logpid=$!

./Game -DATADIR="$GAMEDIR/gamedata"

kill $logpid 2>/dev/null

pm_finish
