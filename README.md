# Warlords II source reconstruction

A standalone C99 reconstruction of **Warlords II Classic** (`1.02`, `1.02a`, `1.11`) and **Warlords II Deluxe** (`2.2`–`2.2.6`) for Windows and 16-bit DOS.

Run **`play game.bat`** on Windows to build and launch the game (auto-installs missing Visual Studio Build Tools and CMake via `winget`, auto-detects your original Steam or GOG Warlords II folder, and creates runtime files right in the folder where `play game.bat` is run).

- **Classic `1.02`:** **0 open, 0 set aside** (`769` rebuilt/proven, `520` natively replaced runtime/driver skips) — plays opening, start screen, scenario chooser, Random Maps, full 640×480 game screen, sound, and save/load in `WAR2.exe`.
- **Classic `1.02a` & `1.11`:** Capstone masked matcher matches `751` (`1.02a`) and `724` (`1.11`) strict recursive functions, with all 16 `1.11` rule changes documented.
- **Deluxe `2.2.4` (`2.2`–`2.2.6`):** Active 4-lane parallel reconstruction underway (`2.2.4` anchor; `92%–97%` body similarity across all 5 sibling Deluxe releases).

### Documentation
- [Build and run the game](BUILD.md)
- [Differences between patches and editions](docs/PATCH_DIFFERENCES.md)
- [Roadmap and reconstruction plan](docs/ROADMAP.md)
- [Warlords II Classic source](src/modern/warlords2-classic/README.md) · [Function naming evidence](src/modern/warlords2-classic/name-map.tsv)
- [Warlords II Deluxe source](src/modern/warlords2-deluxe/README.md) · [Function naming evidence](src/modern/warlords2-deluxe/name-map.tsv)
- [Original executables, functions and call maps](research/README.md)
- [Verified optimizations](research/optimizations.md)

[Warlords I](https://github.com/GeneralAtrox/warlords-1-source) · [Warlords III](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source)
