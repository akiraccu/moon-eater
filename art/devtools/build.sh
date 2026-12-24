#!/bin/bash
cd /k; "${UE_ROOT}/Engine/Build/BatchFiles/Build.bat" DuelEditor Win64 Development -project="K:\\Duel\\Duel.uproject" -waitmutex 2>&1 | grep -E "error|warning C|warning:|Result|Total time" | sort -u | cut -c1-330 | head -${1:-30}
