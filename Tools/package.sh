#!/bin/bash
# Makes a version that runs without Unreal, in Packaged/Windows.
export MSYS_NO_PATHCONV=1
ROOT="$(cygpath -am "$(dirname "$0")/..")"
D:/UE_5.2/Engine/Build/BatchFiles/RunUAT.bat BuildCookRun -project="$ROOT/HuntGame.uproject" -noP4 -ubtargs="-CompilerVersion=14.36.32532" -platform=Win64 \
  -clientconfig=Development -build -cook -stage -pak -prereqs -nodebuginfo -archive -archivedirectory="$ROOT/Packaged" -unattended -utf8output
