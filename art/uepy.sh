#!/bin/bash
# usage: [UEPY_RHI=1] uepy.sh script.py [extra args]   -> runs a UE python script headless, prints only relevant lines
S="$1"; shift; N=$(basename "$S" .py); L=/k/art/data/$N.log; R="-nullrhi"; [ -n "$UEPY_RHI" ] && R="-AllowCommandletRendering"
cd /k/Duel; timeout 560 "${UE_ROOT}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "K:\\Duel\\Duel.uproject" -run=pythonscript -script="K:/art/ue/$S $*" -unattended -nosplash $R -abslog="K:/art/data/$N.log" > /dev/null 2>&1
echo "exit $?"; grep -E "LogPython: |Error:|LogMaterial: Warning|error X" "$L" | grep -vE "init_unreal|pip-enabled|Python resource|LogInit: Display|Content Module|Registered test|Using Python|startup perm|registering <class|enabled via|toolset" | sed -E 's/^\[[^]]*\]\[ *[0-9]+\]//' | cut -c1-400 | head -${UEPY_LINES:-50}
