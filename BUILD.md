# Building Warlords II

## Quick start on Windows (`play game.bat`)

Double-click or run **`play game.bat`** from the repository root:

```bat
"play game.bat"
```

`play game.bat` checks for Visual Studio 2022 C++ Build Tools and CMake (auto-installing any missing ones via `winget`), builds the game, auto-detects your original Warlords II installation from Steam or GOG (or prompts with a folder browser), stages the runtime files (`WAR2.exe`, `warlords2.ini`, and a private asset copy) directly in the repository root, and launches the game. Pass `-Edition Deluxe` to launch the Deluxe player or `-BuildOnly` to build without launching.

## Manual CMake build

From the repository root, use CMake 3.22 or newer and a C99 compiler. The default build includes the Classic (`WAR2.exe`, `W2START.exe`) and Deluxe (`w2dplay.exe`) game programs and their 25 asset-free tests.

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

On Windows, interactive `--play` opens a 9-by-9 map using the pictures and palette alongside your Classic installation. Left-click a friendly army, right-click a visible destination, and press **M** to follow the route. The arrow keys scroll, **N** selects the next army, and **E** ends the turn. The **Orders** menu also offers group orders and captured-city decisions. Double-click an owned city and use **City** to inspect, change or stop production. `--resume` opens the same board for a supported Classic save. Select `--console` for typed commands, or `--board` to explicitly request the window when running from another program. Redirected input continues to read commands from the console. The DOS build uses the console for play.

To play through the tutorial battle for Dragonwood, add `--seed 22` or `--seed 23` to the command above. In the console, enter `end` twice in 1.02 or 1.02a, or three times in 1.11. With seed 22, the neutral garrison holds. With seed 23, the army from Skullcrag captures the city. The human player gets control back in round 3 for 1.02 and 1.02a, or round 4 for 1.11. In Classic, infantry sent to intercept the approaching computer army can trigger a field battle. If the computer wins, it can resume the same order and attack Dragonwood. [Replay of the Classic Tutorial expedition](src/modern/warlords2-classic/README.md)

To attack Zekond yourself, start the tutorial with `--play --seed 22` and enter `move 3 50 69`. On victory, choose `occupy`, `pillage`, `sack` or `raze`. With seed 1 the defending city wins.

To continue an existing game, pass its save file in place of the scenario path and use `--resume`. The session keeps its changes in memory. [Classic commands and supported gameplay](src/modern/warlords2-classic/README.md)

## Choose a Deluxe scenario

Use your local Deluxe installation. Choose a scenario by number, or append its directory name to open it directly.

```powershell
& build/native/src/modern/warlords2-deluxe/Release/w2dplay.exe --new 'C:/Games/GOG Galaxy/Games/Warlords 2' ERYTHEA
```

For a computer opponent in Erythea, enter `computer 1` during setup. With `W2D_RUNTIME_SEED=1`, play as the Sirians, accept the opening hero, close the city panel, move army 80 to (85,8) and enter `end`. The Stone Giants send their hero to Ussyrus Stone, capture Wayrith and start training units at Trogaar and Wayrith. The Dwarves then take their turn with 177 gold. Enter `begin`, `accept`, `build 2`, `done`, `army 15` and `move 41 86` to choose production at Khazraine and move Steve the Dwarf. [Deluxe turn comparison](src/modern/warlords2-deluxe/README.md#control-returns-to-the-dwarves)

To play the next round from that position, enter `end`, then use `begin`, `decline`, `done` and `end` for each of the five remaining human sides. At round two, enter `begin` and `end` for the Sirians. The Stone Giants recruit two allies, take Point Haar and embark toward Brillia. When the Dwarves return with 200 gold, enter `begin`, `army 15` and `move 40 86` to move Steve again. [Second Erythea turn](src/modern/warlords2-deluxe/README.md#second-erythea-turn)

To try two human sides in Erythea, enter `human 0` and `human 1`, then `start`. The scenario starts with 80 armies and the Sirians go first. Enter `begin` for the opening hero offer. You can enter `name NAME` before choosing `accept` or `decline`. In the capital, use `build SLOT` to choose production and `done` to return to army orders. Use `armies`, `army ID` and `move X Y` to select and move an army. Enter `end` and then `begin` for the next human side. To play the tutorial opening, choose `TUTORIA` in place of `ERYTHEA`. Enter `begin`, answer the hero offer and close the capital with `done`. Enter `army 6`, `move 50 70` and `attack 50 69` after accepting the hero offer to fight for Zekond. The tutorial displays its original guidance and the available city decisions. [Deluxe scenario setup](src/modern/warlords2-deluxe/README.md)

### Open the Deluxe map on Windows

Once the human side is ready for orders, enter `map`. Left-click one of your armies to select it, right-click a destination to move, and use the arrow keys to pan. Press Esc or close the window to return to the same turn in the console. Battles, city decisions and turn changes still use the console. The map reads the scenario's installed graphics and palette. [Map reconstruction and verification](src/modern/warlords2-deluxe/README.md#native-windows-map)

## Open a Deluxe save

Pass a local Deluxe DOS save to the Deluxe executable. To move armies and play consecutive human turns, also pass the army set named by that scenario. For example, the Round A tournament scenario uses the installed `TOURNAM` set.

```powershell
$game = 'C:/Games/Warlords II Deluxe'
& build/native/src/modern/warlords2-deluxe/Release/w2dplay.exe "$game/SAVE/A19T21S1.SAV" "$game/ARMY/TOURNAM/TOURNAM.DAT"
```

With a saved game, enter `map C:/Games/Warlords II Deluxe` using your own installation path. Supply its matching army set when starting the save to enable movement.

Use `armies` to list your armies, `army ID` to select one and `move X Y` to give it a destination. Use `end` and then `begin` to hand off to the next human player in a supported position. With just the save path, you can still use `cities`, `city ID`, `build SLOT` and `phase` to manage city production. The session keeps its changes in memory. [Deluxe commands and supported gameplay](src/modern/warlords2-deluxe/README.md)

In the Round A Deluxe save above, enter `end`, `begin`, `army 14`, `move 55 79` and `attack 55 79` to fight the seven defenders on that square. The Classic Round A save uses a different position. Its field battle is documented with the replay commands and original executable addresses. [Classic tournament battle](src/modern/warlords2-classic/README.md#human-field-battles)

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
