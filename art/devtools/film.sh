#!/bin/bash
# film.sh tag cols width max -- args : run + sheet
t=$1; c=$2; w=$3; n=$4; shift 5; bash /k/art/devtools/run.sh $t "$@" | grep -v "Duel ready" | tail -${TL:-3}; python /k/art/sheet.py $t $c $w 0 1 $n
