# Plan: a Warlords II a person can play from start to finish

The finish line, Classic first: launch the Windows program, see the original start screen with its
music, pick a scenario and players on the game's own screens, play a whole match against computer
opponents to victory or defeat with the original sound and music, saving and loading on the way,
without a crash. Deluxe follows on the same code. Direction and its source: [owner's direction](USER_FEEDBACK.md).

## Where it stands (2026-12-17)

- **Classic `1.02`:** **1,073 / 1,585** compiled (**0 open, 0 set aside**; remaining `512` are natively replaced Borland/DOS/VGA runtime/driver skips). Plays the opening, 640×480 menu bar, start screen, scenario chooser, Random Map generator, full game screen, sound (`w2_sound.c`), and 10-slot save/load (`game_save.c`) in `WAR2.exe`. Verified with **100/100** parallel `--ai-only --headless` AI-vs-AI games in `1.91s` (`0` failures), lockstep verified against DOS through 92 side-turns (Seed 22) and 87 side-turns (Seed 7), and enriched with systematic Warlords I + Warlords III (`0.10b`) naming inference (`558` `w3-equivalent`, `895` `w3-corroborated`).
- **Classic `1.02a` & `1.11`:** Capstone masked matcher (`tools/match_classic_editions.py`) matches `751` (`1.02a`) and `724` (`1.11`) strict recursive functions (`1,374` / `1,221` local bodies); all **16/16** confirmed `1.11` rule/option changes are proven at 200 cases each and documented in [PATCH_DIFFERENCES.md](PATCH_DIFFERENCES.md).
- **Deluxe `2.2.4` (`2.2`–`2.2.6`):** All **25 reconstruction lanes complete** (**1,793 / 2,498** compiled in `2.2.4`, **8,712** compiled entries across all 9 editions; `878–1,052` strict recursive compiled entries and `92.2%–97.3%` local body similarity across all 5 sibling Deluxe releases). `w2dplay.exe` plays the native 256-color SVGA front-end and full interactive in-game loop (city production, combat & conquest modals, empire/diplomacy status, next-army cycling, end-turn computer warlord turns, later hero offers, victory dialog) and passes **100/100** parallel `--ai-only --headless` AI-vs-AI games in `0.28s` (`0` failures). All Classic and Deluxe files compile cleanly at `/W4 /WX` with 0 warnings and pass `25/25` CTests.

## Original files

The owner's Classic 1.02a installation is complete: program, opening, pictures, fonts, text and layout
tables, music, sound, cursors, help and all six scenarios. Its location is in `LOCATIONS.md` (local only).

## Gap list, in order

1. **Opening.** The opening is a separate program, `START.EXE`, which `WAR2.BAT` runs before the game
   (only when no save is named on the command line). It shows the SSG logo, the start picture with
   sparkles and its lettering, and the credits (`START\*.PCK`, `START\*.GFX`, `LOGO.PAL`,
   `SCREEN0.PAL`) to its own music (`START\MANIM.XMI`, `RANIM.XMI`, `SANIM.XMI` for MT-32, Sound Canvas
   and speaker) and a chime (`DING0.SND`). Spec: [opening](OPENING.md). **Done, pending the owner's look and listen:** `WAR2.exe` plays the
   whole opening (logo, picture, title, sparkles, chime, seven credit pages, the music) in about
   44 s, with the original skip keys. Each still frame matches an independent decode of the original
   files pixel for pixel; whether the music sounds right through Windows' synthesizer is not checked.
2. **Boot.** A native start-up that takes the installation folder and loads what the original loads
   before the first screen: text and file-name tables (`STRING.DAT`, `ERROR.DAT`, `FILE.DAT`), screen
   layout (`AREA.DAT`, `BUTTON.DAT`, `JOIN.DAT`), palettes, fonts, mouse cursors (`UDB\UDB.CUR`), save
   and map slot names. **Partly done:** the string, file-name and layout tables, `SCENARIO.DAT`,
   `OPTIONS.DAT`, the slot lists, `STANDARD.PAL`, the three fonts and the arrow cursor (`STAND.PCK`)
   are read (`ui_data.c`, `ui_kit.c`). `UDB\UDB.CUR` is not.
3. **The game screen and its menu bar.** Classic has no separate title program: it opens on the
   640 by 480 game screen with the menu bar (SSG, Game, Order, Report, Hero, View, History, Turn), and
   that bar is the main menu. The current window uses standard Windows menus and a 9 by 9 map, not the
   original screen. **Bar done on the start screen:** `WAR2.exe` draws the original bar and its
   drop-downs and runs them with the mouse (hold on a title, release on an item) and the keyboard
   (Alt keys, F1/Ins, arrows, Enter, Esc, item keys that flash their title). Frames match the
   original's pixel for pixel. Not yet used on the map screen. Spec: [start screen](STARTSCREEN.md).
4. **Start screen and new game.** **Done up to the first turn, matching the original pixel for
   pixel:** the start screen (background, four buttons, the chosen scenario's name and picture,
   music, the Game menu's greyed items, Quit); New Scenario's chooser (list, arrows, crystal-ball
   details, OK, Cancel); the Random Map panel (four terrain sliders and their "?" buttons, terrain
   type, allies); Begin's "Creating the strategic map" scroll with its progress bar; the player setup
   screen (eight sides cycling Human, Knight, Lord, Warlord, Off; presets, I am the Greatest, Recall
   Options, Random Characters, difficulty rating, quote, Begin, Main Menu); Game Options (ten options,
   three presets); Setup Side (name typing, leader list and description). Mouse and keyboard as in the
   original. The setup screen's Begin hands the choices over in `W2cNewGame` (`new_game.h`) and stops
   where the first turn's game screen would start. Not rebuilt: Load Game, generating a random map
   (`RANDOM\*`, step 10), the Tutorial's text page, right-button help, the advisor and the start-game
   music cue. Spec: [front end](FRONTEND.md), [start screen](STARTSCREEN.md),
   [new game](NEWGAME.md).
5. **The dialog kit** behind steps 3, 4 and every later screen: fonts and text, buttons, message
   boxes, list pickers, dialog open and close. Partly rebuilt for the new-game screens (dialog open,
   close and partial redraw with the background kept, the Enter button's frame, bevels, text input,
   lines); each lives in that screen's files (`chooser.c`, `dialog_draw.c`, `setup_draw.c`,
   `text_input.c`) and is not yet one shared kit. Message boxes and list pickers are not rebuilt.
6. **A whole match with computer players, on any scenario.** **Done (proven & lockstep-verified):** all Classic `1.02` game-rule, AI, combat, hero, quest, ruin, and temple functions are rebuilt and proven (`0 open game rules`), with whole-match lockstep verified via `tools/lockstep_match.py` through 92 side-turns (Seed 22) and 87 side-turns (Seed 7).
7. **The other game screens** (city, army, hero, reports, history, battle, dialogs): **Proven (`0 open front-end/UI` in Classic `1.02`)**; live UI wiring for sound, save/load, and Random Maps is complete, with remaining dialog screens available to hook into `WAR2.exe`.
8. **Music and sound.** **Done:** all 15 Classic sound/music cue functions proven; native Windows audio (`src/modern/common/w2_sound.c`) and `w2c_soundOpen`/`w2c_soundClose` wired in `war2.c` (skipped in `--headless`).
9. **Save and load from the game's own screens.** **Done:** 10-slot save writer (`save_game_writer.c`, `game_save.c`) proven and wired to `Alt+S` in `game_screen.c`, with loader bugs (`0x10f3` and full 1,068-byte AI records) fixed and verified round-trip.
10. **Random maps (`RANDOM\RANDOM.*`).** **Done:** all 99 Random Map functions rebuilt (`random_map_*.c`, 89 proven at 200 cases) and wired into `setup_screen.c` (`w2c_generateRandomMapFiles`).

Housekeeping: all Classic `.c`/`.h` files are <= 400 lines and compile at `/W4 /WX` with 0 warnings. The shared checker lives in `tools/dos_check` (vendored from `D:\dos-decomp-kit` with 3-way parity across Warlords I and II).

## Stopped until the front end passes

Turn-by-turn exact replays of single scenarios (Erythea, Sorcery, Dragon) and new Deluxe gameplay code.
The unreviewed Deluxe city-delivery work and three other rescued Deluxe changes are kept on local
branches `claude/deluxe-production-rescue` and `claude/rescue-*`, not merged into `main`.

## How Classic and Deluxe will share code

`research/classic-deluxe-matches.tsv` has 462 rows, but that is 78 Classic functions matched in each
of six Deluxe releases, and they are all DOS plumbing: start-up code, file reading, string routines,
the MIDPAK and DIGPAK music and sound drivers, one rectangle copy. No game rule and no screen is
byte-identical between the two games. A Windows rebuild replaces that plumbing anyway, so sharing
works at two other levels:

1. **One platform layer for both** (new `src/modern/common`): window, 640 by 480 frame and palette,
   keyboard and mouse events, case-insensitive file lookup in an installation, XMIDI music, sample
   playback, save-file reading and writing. Built for Classic's front end first and used by Deluxe
   from the start, so a fix lands once.
2. **Game rules that behave the same.** Deluxe grew out of Classic; movement, route search, turn order
   and production exist in both trees. Where the existing comparisons show the same results for both
   games, the Deluxe copy is replaced by the Classic function plus an edition switch, one family at a
   time, each move proven by one comparison run against the originals before and after. Movement and
   route search first.

## How each step is proven

One comparison against the original DOS program per playable change, then a short checklist for the
owner to try. No new per-function test programs or one-off verifier and tracing scripts.

## The decompilation bar (the Warlords III standard)

The user, 2026-12-05: "complete the decompilation to the same standard as Warlords 3". Warlords III's
reconstruction holds its code to these points, adapted here to a DOS game with no original source:

1. **Every game function is rebuilt in C.** Each indexed 1.02 entry that is game code (not the Borland
   runtime and memory manager, which are replaced natively) has a C function named in `research/functions.tsv`.
2. **Every rebuilt function is proven against the original.** The shared checker (`python -m dos_check`)
   runs it beside the original 1.02 (or Deluxe 2.2.4) code and every row in `research/check-specs.tsv` /
   `research/check-specs-deluxe.tsv` matches. Where 1.02a, 1.11, or sibling Deluxe editions have the same
   function, masked matching propagates it cleanly.
3. **Every function has a name with evidence.** No `FUN_` labels: each name cites a symbol, a community
   label confirmed by the code, or the behaviour the checker proved.
4. **The call graph is complete.** Every call, including calls through stored pointers, resolves to a
   function (`research/calls.tsv` has no unresolved targets).
5. **The game plays from the rebuilt code.** The finish line at the top of this page, on `WAR2.exe`'s own double-click Windows start-up path.

Current reconstruction coverage (2026-12-17, from `research/coverage.tsv` and `research/functions.tsv`):

| Edition | Indexed | Compiled | Remaining (runtime/driver skips + static-inlined) |
|---|---:|---:|---:|
| Classic `1.02` | 1,585 | **1,073** | 512 |
| Classic `1.02a` | 1,600 | **522** | 1,078 (`751` strict / `1,374` local body matches) |
| Classic `1.11` | 1,641 | **515** | 1,126 (`724` strict / `1,221` local body matches; `16/16` rule diffs proven) |
| Deluxe `2.2.4` (anchor) | 2,498 | **1,793** | 705 (all 25 lanes complete) |
| Deluxe `2.2` / `2.2.3` / `2.2.4-fast-pc` / `2.2.5-demo` / `2.2.6` | 2,433–2,444 | **878–1,052** | 1,388–1,556 (`92.2%–97.3%` local body matches) |
| **All 9 editions total** | **19,517** | **8,712** | **10,805** |
| 4. Unresolved call targets | 1,141 call records, all nine releases | 0 |
| 5. Playable | start screen to Begin | a whole match |

Of the 1,293, 812 are front-end and sound routines (rebuilt as native screens, not one by one), and the
296 older turn-model functions still need block-form versions before the checker can prove them.
Deluxe (six releases, about 2,440 entries each, 224 with C) follows Classic on the shared code.
