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
