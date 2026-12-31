#!/bin/bash
# Makes a version that runs without Unreal, in Packaged/Windows.
export MSYS_NO_PATHCONV=1
ROOT="$(cygpath -am "$(dirname "$0")/..")"
E:/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat BuildCookRun -project="$ROOT/HuntGame.uproject" -noP4 -platform=Win64 \
  -clientconfig=Development -build -cook -stage -pak -prereqs -nodebuginfo -archive -archivedirectory="$ROOT/Packaged" -unattended -utf8output
