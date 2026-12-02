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

To continue an existing game, pass its save file in place of the scenario path and use `--resume`. The session keeps its changes in memory. [Classic commands and supported gameplay](src/modern/warlords2-classic/README.md)

## Open a Deluxe save

Pass a local Deluxe DOS save to the Deluxe executable. Use `cities` to find an owned city, `city ID` to inspect it, `build SLOT` to order a unit and `phase` to advance city production.

```powershell
& build/native/src/modern/warlords2-deluxe/Release/w2dplay.exe 'C:/Games/Warlords II Deluxe/SAVE/GAME.SAV'
```

The input save stays on disk and the session keeps its changes in memory. [Deluxe commands and supported gameplay](src/modern/warlords2-deluxe/README.md)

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
