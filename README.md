# video-game

Hunters vs Animals: a team game where friends hunt each other in the wilderness. This is the first test version: one forest, hunters and deer.

Made with Unreal Engine 5.2.

## Folders

- `Source/HuntGame`: the game code
- `Content`: materials, sounds and the two maps
- `Config`: settings, including round length (`DefaultGame.ini`) and keys (`DefaultInput.ini`)
- `Tools`: scripts that compile the game and make its sounds, materials and maps
- `ASSETS.md`: where every asset comes from, and its licence

## Changing the feel of the chase

- Round, hiding and final push lengths: `Config/DefaultGame.ini`
- Speeds: `SpeedFor` in `HunterCharacter.h` and `DeerCharacter.cpp`
- Dart and sleep times: `DartHit` in `HuntGameMode.cpp`

## Unattended test

Add these to `UnrealEditor-Cmd.exe HuntGame.uproject /Game/Maps/Forest -game`:

- `-HuntWatch`: computer players only
- `-HuntAuto -HuntRole=deer` (or `hunter`): start at once on that team
- `-HuntRound=60 -HuntHide=6 -HuntFinal=12`: shorter rounds, in seconds
- `-HuntCaged`: start the hunt with one computer deer caged
- `-HuntDrive`: moves the player automatically
- `-HuntShots=6`: a screenshot every 6 seconds, saved in `Saved/Shots`
- `-HuntShotTest`: fires thousands of test shots and counts those stopped by something that isn't drawn there
- `-HuntPhotos -HuntShots=2`: photographs deer hiding in bushes and trees (add `-HuntPoster` for loading screen pictures)
- `-HuntPhotos -HuntPortrait -HuntShots=2`: photographs a deer and a hunter from close by, from all sides
- `-HuntHelp`: opens the main menu with the how-to-play page showing

## Remaking the pictures

1. `python Tools/make_leaves.py <folder>` and `python Tools/make_ui.py <folder> <Roboto-Black.ttf> [forest picture]`
2. Run `Tools/create_assets.py` in the Unreal editor with `HUNT_PICTURES` set to that folder and `HUNT_SOUNDS` to the folder from `make_sounds.py`.
