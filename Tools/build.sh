#!/bin/bash
# Compiles the game code for the Unreal editor.
"/d/UE_5.2/Engine/Build/BatchFiles/Build.bat" HuntGameEditor Win64 Development -Project="$(cygpath -am "$(dirname "$0")/..")/HuntGame.uproject" -CompilerVersion=14.36.32532 -WaitMutex 2>&1 | grep -E "error|warning C|Result|Total exec|up to date" | cut -c1-300 | head -40
