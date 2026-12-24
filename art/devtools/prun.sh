#!/bin/bash
# prun.sh tag args : run the PACKAGED game offscreen from its real path
export MSYS_NO_PATHCONV=1; T=$1; shift; mkdir -p /k/shots/$T; rm -f /k/shots/$T/*.png
D="./Build/Windows/Duel/Binaries/Win64"
E=$(ls "$D"/*.exe | head -1); timeout ${TO:-100} "$E" -RenderOffscreen -windowed -ResX=${RX:-1280} -ResY=${RY:-720} -unattended -nosplash ${RT:--UseFixedTimeStep -FPS=60} -shotdir=K:/shots/$T "$@" >/dev/null 2>&1; echo "$T exit $? shots $(ls /k/shots/$T/*.png 2>/dev/null | wc -l)"
