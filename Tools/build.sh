#!/bin/bash
# Compiles the game code for the Unreal editor. Few steps at a time, because the new compiler needs a lot of memory.
env "UE-LocalDataCachePath=E:\\UE_Cache" "/e/UE_5.9/Engine/Build/BatchFiles/Build.bat" HuntGameEditor Win64 Development -Project="$(cygpath -am "$(dirname "$0")/..")/HuntGame.uproject" -WaitMutex -NoUBA -MaxParallelActions=4 "$@" > "$(dirname "$0")/../Saved/build.log" 2>&1
grep -E "error|warning C|Result|Total exec|up to date" "$(dirname "$0")/../Saved/build.log" | sort -u | cut -c1-300 | head -${LINES_MAX:-60}
