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

Unreal Engine 5.2 itself (Epic's licence), Steamworks (Valve), Ogg and Vorbis, Boost, Intel TBB and Open Image Denoise, and Microsoft and NVIDIA files. Before a release: check each licence, add a notices file with the texts they and Roboto ask for, and leave out debugging files such as `d3d12SDKLayers.dll`.
