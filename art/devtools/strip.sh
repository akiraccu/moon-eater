#!/bin/bash
# strip.sh tag:force:phase:from:every ... (max 4 in parallel)
for a in "$@"; do IFS=: read t f p s e q x <<< "$a"; bash /k/art/devtools/run.sh $t -duelstart=fight -duelbot=${BOT:-1} -duelphase=$p -force=$f -seed=4 -quitat=${q:-6} -shotfrom=$s -shotevery=$e -dbgcam=${DBG:-430} $x > /dev/null & done; wait
for a in "$@"; do t=${a%%:*}; python /k/art/sheet.py $t ${C:-6} ${W:-320} 0 1 ${N:-36}; done
