# Warlords II source reconstruction

> **Original game required for assets:** [Buy Warlords I + II on GOG](https://www.gog.com/en/game/warlords_i_ii) · [Buy Warlords I + II on Steam](https://store.steampowered.com/app/2916210/Warlords_I_II/)

A standalone C99 reconstruction of **Warlords II Classic** (`1.02`, `1.02a`, `1.11`) and **Warlords II Deluxe** (`2.2`–`2.2.6`) for Windows and 16-bit DOS.

Run **`play game.bat`** on Windows to build and launch the game (auto-installs missing Visual Studio Build Tools and CMake via `winget`, auto-detects your original Steam or GOG Warlords II folder, and creates runtime files right in the folder where `play game.bat` is run).

- **Classic `1.02`:** **1,073 / 1,585** compiled (`0` open, `0` set aside; remaining `512` are natively replaced Borland/DOS/VGA runtime & driver skips) — plays the opening, start screen, scenario chooser, Random Maps, full 640×480 game screen, sound, and save/load in `WAR2.exe`. Verified with **100/100** parallel `--ai-only --headless` AI-vs-AI games in `1.91s` (`0` failures) and systematic Warlords I + Warlords III (`0.10b`) naming inference.
- **Classic `1.02a` & `1.11`:** Capstone masked matcher matches `751` (`1.02a`) and `724` (`1.11`) strict recursive functions (`1,374` / `1,221` local bodies), with all **16/16** `1.11` rule changes proven at 200 cases each and documented in [PATCH_DIFFERENCES.md](docs/PATCH_DIFFERENCES.md).
- **Deluxe `2.2.4` (`2.2`–`2.2.6`):** All **25 reconstruction lanes complete** (**1,793 / 2,498** compiled in `2.2.4`, **8,712** compiled entries across all 9 editions, `0` `/W4 /WX` warnings, `25/25` CTests passing). `w2dplay.exe` plays the native 256-color SVGA front-end and full interactive in-game loop (startup, scenario chooser, player setup, custom sets, hero offers, city production, combat & conquest modals, empire status, end-turn AI progression, and victory screen) and passes **100/100** parallel `--ai-only --headless` AI-vs-AI games in `0.28s` (`0` failures).

## Screenshots

| Deluxe Main Menu (SVGA) | Classic Main Menu |
| :---: | :---: |
| ![Warlords II Deluxe Main Menu](docs/screenshots/main-menu.png) | ![Warlords II Classic Main Menu](docs/screenshots/classic-menu.png) |

| Deluxe Scenario Chooser | Classic Erythea Map & Hero |
| :---: | :---: |
| ![Warlords II Deluxe Scenario Chooser](docs/screenshots/scenario-chooser.png) | ![Warlords II Classic Erythea Gameplay](docs/screenshots/start.png) |

| Deluxe SVGA Map & Opening Hero Offer |
| :---: |
| ![Warlords II Deluxe SVGA Map & Hero Offer](docs/screenshots/deluxe-map.png) |

### Documentation
- [Build and run the game](BUILD.md)
- [Differences between patches and editions](docs/PATCH_DIFFERENCES.md)
- [Roadmap and reconstruction plan](docs/ROADMAP.md)
- [Warlords II Classic source](src/modern/warlords2-classic/README.md) · [Function naming evidence](src/modern/warlords2-classic/name-map.tsv)
- [Warlords II Deluxe source](src/modern/warlords2-deluxe/README.md) · [Function naming evidence](src/modern/warlords2-deluxe/name-map.tsv)
- [Original executables, functions and call maps](research/README.md)
- [Verified optimizations](research/optimizations.md)

[Warlords I](https://github.com/GeneralAtrox/warlords-1-source) · [Warlords III](https://github.com/GeneralAtrox/warlords-3-darklords-rising-source)
