# Building Warlords II

From the repository root, use CMake 3.22 or newer and a C99 compiler. The default build includes the Classic and Deluxe game programs and their asset-free tests.

```powershell
cmake -S . -B build/native
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
```

## Play a Classic turn

Use your own Classic installation. Pass the scenario path without its extension, the matching army definitions and the edition. This example starts the tutorial with the first production slot selected.

```powershell
$game = 'C:/Games/Warlords II Classic'
& build/native/src/modern/warlords2-classic/Release/W2START.exe "$game/TUTORIA/TUTORIA" "$game/TERRAIN0/ARMYTYPE.DAT" 1.02a 1 --play
```

For a repeatable computer expedition, add `--seed 22` to the command above. Enter `end` twice in 1.02 or 1.02a, or three times in 1.11. A computer army marches from Skullcrag to Dragonwood and the session pauses when the city battle begins.

To continue an existing game, pass its save file in place of the scenario path and use `--resume`. The session keeps its changes in memory. [Classic commands and supported gameplay](src/modern/warlords2-classic/README.md)

## Choose a Deluxe scenario

Use your local Deluxe installation. Choose a scenario by number, or append its directory name to open it directly.

```powershell
& build/native/src/modern/warlords2-deluxe/Release/w2dplay.exe --new 'C:/Games/GOG Galaxy/Games/Warlords 2' ERYTHEA
```

Use `human ID` or `off ID` to change a side, then `start` to accept. Start places ruins, items and their guards, assigns cities, and prepares the capitals and their production choices. It then assigns the regions, sets visibility, places the garrisons and selects the first side. In Erythea there are 80 starting armies, and the Sirians go first. The opening hero offer and player turn are still under reconstruction. For playable army orders, open an existing save as described below. [Deluxe scenario setup](src/modern/warlords2-deluxe/README.md)

## Open a Deluxe save

Pass a local Deluxe DOS save to the Deluxe executable. To move armies and play consecutive human turns, also pass the army set named by that scenario. For example, the Round A tournament scenario uses the installed `TOURNAM` set.

```powershell
$game = 'C:/Games/Warlords II Deluxe'
& build/native/src/modern/warlords2-deluxe/Release/w2dplay.exe "$game/SAVE/A19T21S1.SAV" "$game/ARMY/TOURNAM/TOURNAM.DAT"
```

Use `armies` to list your armies, `army ID` to select one and `move X Y` to give it a destination. Use `end` and then `begin` to hand off to the next human player in a supported position. With just the save path, you can still use `cities`, `city ID`, `build SLOT` and `phase` to manage city production. The session keeps its changes in memory. [Deluxe commands and supported gameplay](src/modern/warlords2-deluxe/README.md)

## 16-bit DOS

Use Open Watcom v2, CMake and Ninja for DOS builds. To run the resulting tests, Python 3 and DOSBox are also required on the host. Set the two installation paths to the locations on your machine. [Open Watcom release used for verification](https://github.com/open-watcom/open-watcom-v2/releases/tag/2026-11-01-Build)

```powershell
$env:WATCOM = 'C:/WATCOM'
$env:PATH = "$env:WATCOM/binnt64;$env:PATH"
$env:DOSBOX = 'C:/DOSBox/DOSBox.exe'
cmake -S . -B build/dos16 -G Ninja --toolchain cmake/dos16.cmake
cmake --build build/dos16
ctest --test-dir build/dos16 --output-on-failure
```

## Comparing with the original games

The asset-free tests run without an installation of the game. The per-module documentation describes the additional comparisons that execute original instructions from a local research copy. The [edition inventory](research/editions.tsv) identifies the inputs by SHA-256.
