# Where the art and sound come from

Every asset is listed here before it is used. Only assets whose licence allows a commercial release are allowed.

| Asset | Source | Licence |
| --- | --- | --- |
| All models (animals, beasts, hunters, wizards, trees, camp and the rest) | Made for this game by code, in `Source/HuntGame/LowPoly.cpp`, `WildMeshes.cpp`, `WildBurrowMeshes.cpp` and `WildBeastMeshes.cpp` | Our own |
| Layout of all seven maps | Made for this game by code, in `Source/HuntGame/WildWorld.cpp` and `WildBurrow.cpp` | Our own |
| Materials in `Content/Art` | Made for this game, by `Tools/create_assets.py` | Our own |
| Leaf picture, title, icons, boards and scope in `Content/Art` and `Content/UI` | Made for this game, by `Tools/make_leaves.py` and `Tools/make_ui.py`. The title letters start from Roboto Black | Our own (Roboto: Apache 2.0) |
| Loading picture and start-up picture | Photographed inside the game (`-HuntPoster`) | Our own |
| Sounds in `Content/Sounds` | Made for this game, by `Tools/make_sounds.py` | Our own |
| On-screen font (Roboto) | Comes with Unreal Engine | Apache 2.0 |

The models and sounds were made by AI-written code. Check Steam's AI disclosure form before release.

## What Unreal Engine adds to the packaged game

Unreal Engine 5.2 itself (Epic's licence), Steamworks (Valve), Microsoft and NVIDIA files, and about 35 open source parts. `Tools/make_notices.py` puts their licence texts in `Tools/THIRD-PARTY NOTICES.txt`, `Tools/zip.sh` ships that file next to the game, and the Credits board in the menu names Unreal the way Epic asks. `d3d12SDKLayers.dll`, a debugging file, is left out. Run the script again after a change of Unreal version, and compare its list with the libraries in the build. Before a release, a person should still read the NVIDIA and Microsoft terms.
