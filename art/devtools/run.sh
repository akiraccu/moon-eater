#!/bin/bash
# run.sh <tag> [args...]  offscreen run; screenshots to K:/shots/<tag>
export MSYS_NO_PATHCONV=1; T=$1; shift; mkdir -p /k/shots/$T; rm -f /k/shots/$T/*.png
"${UE_ROOT}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "K:/Duel/Duel.uproject" -game -RenderOffscreen -windowed -ResX=${RX:-1280} -ResY=${RY:-720} -unattended -nosplash -nopause -stdout -UseFixedTimeStep -FPS=${FPS:-60} -abslog="K:/shots/$T/log.txt" -shotdir="K:/shots/$T" "$@" > /dev/null 2>&1
grep -E "LogDuel|Error:|Fatal|Assert|Ensure" /k/shots/$T/log.txt | sed 's/^\[[^]]*\]\[[^]]*\]//' | sort -u | tail -${TL:-25} | cut -c1-420
