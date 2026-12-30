# Wildly Unfair

Hunters against animals: a team game where friends hunt each other in the wilderness. Seven maps, each with its own animal: forest (deer), savanna (kangaroo), snowy mountain (goat), swamp (otter), jungle (monkey), volcano (dragon, hunted by wizards; the map file is still called `Ruins`) and Groundhog hill (groundhog, in tunnels under a farm; `Burrow` in the code).

Made with Unreal Engine 5.2.

## Folders

- `Source/HuntGame`: the game code
- `Content`: materials, sounds, pictures and the maps
- `Config`: settings, including the first round lengths (`DefaultGame.ini`) and the usual keys (`DefaultInput.ini`)
- `Tools`: scripts that compile the game and make its sounds, materials and maps
- `ASSETS.md`: where every asset comes from, and its licence

## Changing the feel of the chase

- Time limits: the host sets them in the game. The first values are in `Config/DefaultGame.ini`
- Coins: limits and team size rules in `NewPurses` in `HuntState.cpp`
- Beasts: what fills the meter in `FillBeast` calls in `HuntGameMode.cpp`, everything they do in `WildBeasts.cpp`, their models in `WildBeastMeshes.cpp`
- Lunch, the pot and the podium: `HuntCamp.cpp`. Awards: `HuntAwards.cpp`. The game in the cage: `TickLoosen` in `AnimalCharacter.cpp`
- The Great Escape: `HuntEscape.cpp` and `TickEscape` in `HuntGameMode.cpp`
- Net gun, RPG and dynamite: `HuntArms.cpp`, and `NetHit` and `Explode` in `HuntGameMode.cpp`
- Wild herds: `Herd.cpp`. Knocking hunters down: `HitHunter` in `HuntGameMode.cpp`
- Shop: prices in `HuntState.cpp`, effects in `Buy` in `HuntGameMode.cpp`
- Walking and running: step length, timing and pose of every animal in `WildRig.cpp`
- Lava: `HeatSeconds` and the rest in `AnimalCharacter.h`, the freeze spell in `HunterCharacter.h`
- Playlist: `HuntSetup.cpp` (the board) and `HuntGameMode.cpp` (the rounds)
- Keys that players can change: `HuntKeys.cpp`
- Outfits, colors and what they cost: `HuntLooks.cpp`. Hit feel: `HuntFeel.cpp`. Graphics settings: `HuntGraphics.cpp`
- The tutorial: `Tasks` in `HuntLesson.cpp`
- Light, sky and clouds of each map: `SetMood` in `WildMaps.cpp` and `BuildClouds` in `WildWorld.cpp`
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
- `-HuntTeams=3-1`: three hunters against one animal
- `-HuntPranks`: the host steals the lunch, breaks the pot and frees a friend
- `-HuntLoosen`: a caged player plays the game in the cage (with `-HuntDrive`)
- `-HuntSmoke` (with `-HuntDrive`): hunters throw smoke into small tunnels, and a groundhog sits in it
- `-HuntBeast`: the beast meter is full as soon as the hunt begins (add `-HuntDrive -HuntBeastDrive` to play the beast by itself). With `-HuntPoses -HuntPhotos` it photographs the beast
- `-HuntLessonDrive` (forest only): the tutorial plays itself, and the log says where it gets stuck
- `-HuntPhotos -HuntLooks`: pictures of outfits and colors. `-HuntWardrobe` opens the wardrobe in the menu, `-HuntFame=9000` unlocks it all
- `-HuntQuality=0` to `3`: a fixed graphics setting
- `-HuntThrow`: every animal keeps jumping and throwing a dart gun, and the log says how far each one went
- `-HuntCredits`: the menu opens with the credits
- `-HuntHungry`: computer animals look for food as keenly as a person would
- `-HuntCaged`: start the hunt with one computer deer caged
- `-HuntSoup`: and put it in the pot (with `-HuntCarry`, only onto a hunter's shoulders)
- `-HuntPot`: a camera on the pot
- `-HuntCoins=99 -HuntShop`: coins for everyone, and buy everything in turn
- `-HuntEscape`: the Great Escape opens as soon as the hunt begins
- `-HuntCaves`: a tunnel caves in every 6 seconds on Groundhog hill
- `-HuntOwnCoins`: everyone has their own coins
- `-HuntStorm`: bad weather all the time
- `-HuntDrive`: moves the player automatically
- `-HuntShots=6`: a screenshot every 6 seconds, saved in `Saved/Shots`
- `-HuntShotTest`: fires thousands of test shots and counts those stopped by something that isn't drawn there
- `-HuntPhotos -HuntShots=2`: photographs deer hiding in bushes and trees (add `-HuntPoster` for loading screen pictures)
- `-HuntPhotos -HuntPortrait -HuntShots=2`: photographs a deer and a hunter from close by, from all sides
- `-HuntPoses -HuntPhotos`: photographs every pose of the map's animal (add `-HuntDance` for taunts, the costume and the stolen gun)
- `-HuntBrave`, `-HuntArmed`, `-HuntCostume`: computer animals that always fight, always have a dart gun, or always get the wrong costume
- `-HuntList=0-0-5`: a playlist, by map number
- `-HuntSpectate`: watches everybody in turn when caged or out (with `-HuntCagePeople`, the host cages every person who plays an animal)
- `-HuntLava`: puts the players in the lava every 24 seconds (add `-HuntFreeze` to freeze it under them)
- `-HuntHog` (with `-HuntDrive`): a groundhog shows a small tunnel, digging through a wall, a hole, and popping up under a hunter
- `-HuntParade -benchmark -fps=30`: an animal and a hunter walk, run, turn and jump in front of a camera, and the log says how much their feet slide (add `-HuntMan` to film the hunter)
- `-HuntClicks=5_c_.2_.6+7_d_.1_.5_.2_.5+9_k_F`: clicks, drags and presses keys at those seconds
- `-HuntHop`: moves to the next map after every round
- `-server -HuntSteamTest`: a test server with a Steam account of its own; join it with `-HuntJoin=steam.<number from its log>`
- `-nosteam`: plain network instead of Steam, to run a host and a guest on one PC
- `-HuntHelp`: opens the main menu with the how-to-play page showing

## Remaking the pictures

1. `python Tools/make_leaves.py <folder>` and `python Tools/make_ui.py <folder> <Roboto-Black.ttf> [forest picture]`
2. Run `Tools/create_assets.py` in the Unreal editor with `HUNT_PICTURES` set to that folder and `HUNT_SOUNDS` to the folder from `make_sounds.py`.
