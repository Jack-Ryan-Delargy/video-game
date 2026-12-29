# Unfair Game

Hunters against animals: a team game where friends hunt each other in the wilderness. Six maps, each with its own animal: forest (deer), savanna (kangaroo), snowy mountain (goat), swamp (otter), jungle (monkey) and ruins (dragon, hunted by wizards).

Made with Unreal Engine 5.2.

## Folders

- `Source/HuntGame`: the game code
- `Content`: materials, sounds, pictures and the maps
- `Config`: settings, including round length (`DefaultGame.ini`) and keys (`DefaultInput.ini`)
- `Tools`: scripts that compile the game and make its sounds, materials and maps
- `ASSETS.md`: where every asset comes from, and its licence

## Changing the feel of the chase

- Time limits: the host sets them in the game. The first values are in `Config/DefaultGame.ini`
- Shop: prices in `HuntState.cpp`, effects in `Buy` in `HuntGameMode.cpp`
- Weather: `Storms` in `WildWorld.cpp`
- Speeds: `SpeedFor` in `HunterCharacter.h` and the table in `WildRig.cpp`
- Dart and sleep times: `DartHit` in `HuntGameMode.cpp`

## Playing online

Friends join through Steam's own connection, using Steam's free test app (it shows as "Spacewar"), so nothing has to be published. The host's code is their Steam account number in short form (`HuntSteam.cpp`). Everyone needs the same version: raise `ProjectVersion` in `Config/DefaultGame.ini` and the label in `MenuGameMode.cpp` for each one that is sent out.

`Tools/package.sh`, then `Tools/zip.sh <version>`, makes the one file to send, with `Tools/HOW TO PLAY.txt` inside.

## Unattended test

Add these to `UnrealEditor-Cmd.exe HuntGame.uproject /Game/Maps/Forest -game`:

- `-HuntWatch`: computer players only
- `-HuntAuto -HuntRole=deer` (or `hunter`): start at once on that team
- `-HuntRound=60 -HuntHide=6 -HuntFinal=12`: shorter rounds, in seconds
- `-HuntCaged`: start the hunt with one computer deer caged
- `-HuntSoup`: and put it in the pot (with `-HuntCarry`, only onto a hunter's shoulders)
- `-HuntPot`: a camera on the pot
- `-HuntCoins=99 -HuntShop`: coins for everyone, and buy everything in turn
- `-HuntStorm`: bad weather all the time
- `-HuntDrive`: moves the player automatically
- `-HuntShots=6`: a screenshot every 6 seconds, saved in `Saved/Shots`
- `-HuntShotTest`: fires thousands of test shots and counts those stopped by something that isn't drawn there
- `-HuntPhotos -HuntShots=2`: photographs deer hiding in bushes and trees (add `-HuntPoster` for loading screen pictures)
- `-HuntPhotos -HuntPortrait -HuntShots=2`: photographs a deer and a hunter from close by, from all sides
- `-HuntPoses -HuntPhotos`: photographs every pose of the map's animal (add `-HuntDance` for taunts, the costume and the stolen gun)
- `-HuntBrave`, `-HuntArmed`, `-HuntCostume`: computer animals that always fight, always have a dart gun, or always get the wrong costume
- `-HuntHop`: moves to the next map after every round
- `-server -HuntSteamTest`: a test server with a Steam account of its own; join it with `-HuntJoin=steam.<number from its log>`
- `-nosteam`: plain network instead of Steam, to run a host and a guest on one PC
- `-HuntHelp`: opens the main menu with the how-to-play page showing

## Remaking the pictures

1. `python Tools/make_leaves.py <folder>` and `python Tools/make_ui.py <folder> <Roboto-Black.ttf> [forest picture]`
2. Run `Tools/create_assets.py` in the Unreal editor with `HUNT_PICTURES` set to that folder and `HUNT_SOUNDS` to the folder from `make_sounds.py`.
