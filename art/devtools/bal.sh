#!/bin/bash
# bal.sh seconds skill:seed ... : small window fights, results only
q=$1; shift; for a in "$@"; do IFS=: read s d x <<< "$a"; (bash /k/art/devtools/run.sh bal_${s}_$d -nullrhi -nosound -duelstart=fight -duelbot=$s -seed=$d -quitat=$q $x > /dev/null; echo "== skill $s seed $d: $(grep -c 'RESULT death' /k/shots/bal_${s}_$d/log.txt) deaths, $(grep -c 'RESULT win' /k/shots/bal_${s}_$d/log.txt) wins"; grep -h "RESULT" /k/shots/bal_${s}_$d/log.txt | sed 's/.*RESULT//' | head -14; grep "t=" /k/shots/bal_${s}_$d/log.txt | tail -1 | sed 's/.*Display//' ) & done; wait
