#!/bin/bash
# Puts the packaged game and the steps in one file to send to friends: Packaged/WildlyUnfair-<version>.zip
cd "$(dirname "$0")/.."
rm -rf Packaged/Windows/HuntGame/Saved Packaged/Windows/HuntGame/Binaries/Win64/steam_appid.txt Packaged/Windows/HuntGame/Binaries/Win64/*.pdb
cp "Tools/HOW TO PLAY.txt" "Tools/THIRD-PARTY NOTICES.txt" Packaged/Windows/
python - "$1" <<'P'
import sys, zipfile, pathlib
root = pathlib.Path("Packaged/Windows"); out = pathlib.Path(f"Packaged/WildlyUnfair-{sys.argv[1]}.zip")
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for f in sorted(root.rglob("*")):
        if f.is_file() and not f.name.startswith("Manifest_") and f.name != "d3d12SDKLayers.dll": z.write(f, pathlib.Path("Wildly Unfair") / ("Wildly Unfair.exe" if f == root / "HuntGame.exe" else f.relative_to(root)))
assert zipfile.ZipFile(out).testzip() is None
print(out.resolve(), out.stat().st_size // 2**20, "MB")
P
