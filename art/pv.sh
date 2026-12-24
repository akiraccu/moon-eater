#!/bin/bash
# pv.sh who view out n name1 name2 ... : renders strips, 4 Blenders in parallel, one row per clip
who=$1; view=$2; out=$3; n=$4; shift 4; BL="/c/Program Files/Blender Foundation/Blender 5.2/blender.exe"; A=("$@"); P=4
for ((i=0;i<P;i++)); do L=""; for ((j=i;j<${#A[@]};j+=P)); do L="$L,${A[j]}"; done; L=${L#,}; [ -n "$L" ] && ( "$BL" -b --python K:/art/bl/preview.py -- $who $view $L x $n 2>&1 | grep -E "Error|line [0-9]+" | grep -v EnvSampler | head -3 ) & done; wait
python K:/art/strip.py $view "K:/art/data/$(basename $out)" $n "$@"
