#!/bin/bash
# build.sh name...  builds fighters in parallel and makes contact sheets
BL="/c/Program Files/Blender Foundation/Blender 5.2/blender.exe"
for p in "$@"; do ( "$BL" -b --python K:/art/bl/$p.py -- --render > K:/art/data/$p.log 2>&1; grep -E "VERTS|BADBONE|NOPARENT|FACE|Error|line [0-9]+" K:/art/data/$p.log | grep -v EnvSampler | head -12 ) & done; wait
python K:/art/sheet.py "$@"
