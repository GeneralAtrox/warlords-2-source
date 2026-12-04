# Classic front end: what the original does from start-up to the first turn

Traced from Classic 1.02 (`WARLORD2.EXE`) with the community decompile and the Ghidra exports. Addresses are the Ghidra addresses used in `research/functions.tsv`. This is the specification for rebuilding the front end; see [the plan](ROADMAP.md).

Addresses are Ghidra seg:off as in decompiled\index.txt and research\functions.tsv (hand-label file war2_labels.txt uses the same minus 0x1000 on the segment: label 6bab = Ghidra 7bab).
Key finding: there is NO separate title screen or main-menu program. main() builds the game screen (menu bar + map area), shows a start screen on it, and the "main menu" is the in-game menu bar (SSG Game Order Report Hero View History Turn). New game / Load are items in the Game menu.
Evidence thin: docs/re/ui.md and sound.md named in jstrand README are NOT in the local copy; no Classic install is on disk (a Classic installation absent), so DATA\FILE.DAT / STRING.DAT contents (exact music file names, menu text beyond EXE literals) were not read. No intro animation/logo code found; "-n No startup animation" is in the usage text but its flag handler was not traced.

## Ordered flow
1. 1000:0000 _start -> runtime init -> 1a4c:000b main (cmd-line switches x h s m v n via table; usage text puts() on bad switch; /x extended mem, /h no expanded/extended, /s alt army names, /m mono (laptop), /v no talking advisor, /n no startup animation).
2. 1ea3:0000 memory check (INT 12h; <240K -> "Sorry, not enough memory to load game"); 152a:0251 small init.
3. 25de:08ef Borland overlay/EMS-XMS manager setup (runtime).
4. 1ea3:008c video detect (INT 10h 1Ah) / mode; 2012:0043 set up 640x480 planar VGA screen/page table (DAT 4125:3465 records); 251d:0009 swap file SWAP.DAT, bitmap heap (1d28:000e), mouse/blit init (24b0:000a, 1ecc:0009).
5. 7ecb:03a0 load_string_files: DATA\STRING.DAT, DATA\ERROR.DAT, DATA\FILE.DAT (get_string 7ecb:04f0, get_file_string 7ecb:0505).
6. 255e:0005 sound_init: reads SOUND.DAT ("%s %s %d": digital driver DIGPAK + music MIDPAK .ADV; MT32MPU.ADV / SC32MPU.ADV seen); failure prints "Can't init sound" and continues silent. 7dda:0bc5 sound_options_load: DATA\OPTIONS.SND (music/effects/speech flags) + loads 4 resident .8SN samples (FILE.DAT group 0x40).
7. 79fa:02cd loads DATA\AREA.DAT, DATA\BUTTON.DAT, DATA\JOIN.DAT (widget/hotspot data; "Join data not found" fatal otherwise).
8. 1e8f:004b/0093/00f8, 7ecb:... dice_seed (7ecb:0356 srand(time)).
9. 7b20:0000 loads palettes: standard.pal, black.pal, terrain%d\war2.pal (via DATA\... ; ERROR.DAT message if open fails); 7721:0e5f DATA\SAVEINFO.DAT, 7721:1029 DATA\MAPINFO.DAT (save-slot and map-slot name lists).
10. 8611:0ccf allocate 0x4440-byte 156x112 map buffer; 78a8:0000 load fonts via 78a8:0059 "%s.fnt/.fin" (names Chance36, Chance17, a third from 4125:1479).
11. 7ae8:0052 build the menu bar (8 titles from table 4125:1adc, 0x2e-byte records; widths from text size via 21e2:0ab8; bar height from font).
12. 18a9:000e = main UI loop (never returns until quit). Before looping: 18a9:01e7(500); 18a9:025f draws bar (7ae8:02d8 -> 2372:132f); 18a9:01f9: clears 8 side flags, 545c:02fb loads UDB\UDB.CUR (mouse cursor set; UDB\UDB.DAT = user-defined buttons), "join" layout load, 18a9:07ed, then 7f77:0000(1) = the START SCREEN setup.
13. 7f77:0000(1): loads standard.pal, scenario list from DATA\SCENARIO.DAT (default scenario "Erythea", a 4125:2a6e string; special name "random" = random world), random-map terrain choices (STRING.DAT 0,2,3), 7f77:011e enables/greys the Game-menu items, then music_cue(0) (menu/title music) and advisor_speak(2) (greeting). Then 7ecb:01f1 flushes input.
14. Loop: sound_poll (255e:02ab) each pass; 21b5:0003 get event (key via bioskey/getch, mouse via 22bf:0944); keys -> 17be:0064 (board_proc, key dispatcher; Alt-shortcuts from table; Esc/Enter default buttons); mouse -> 1726:0009 (click handler -> menu bar, buttons, map).
15. Game menu items (EXE text, offset 0x34e80): About Warlords II; Settings (alt X); Shortcuts (alt U); New game (alt N); Save game (alt S); Load game (alt L); Save map (alt M); Load map (alt Z); Quit. Other bars: Order (Fight Order, Move All, Disband, Signpost, Resign); Report (Army, City, Gold, Production, Winning, Diplomacy, Quest...); Hero (Inspect, Plant Flag, Levels, Search, Army Bonus, Items); View (Build, Cities, Production, Vectoring, Ruins, Stack); History (City, Events, Gold, Winners, Triumphs); Turn (End Turn alt E); SSG (about/credits: 7721:0072 advisor_speak(4) + version string).
16. New game (7721:019d -> 7b4c:0088 confirm dialog from STRING.DAT group 0x2d) -> 7721:0203 reset all armies (1000 x 1b62:03be release), 7f77:0000(1) again -> back to start screen. Start screen = scenario/setup panel 7bab:0416 (8 side rows).
17. Scenario choice: 7bab:0000 auto_ui_options_menu(random?, ...) -> 7bab:0194 load <scn>\<scn>.scn + .map (7bab:0323 load_scenario_map "%s\%s.map"; fatal ERROR.DAT msg on failure; "Creating strategic map" STRING.DAT 137) or 7bab:10e8 random_map_setup (RANDOM\RANDOM.DAT/.MAP/.SCN/.SGN/.RD/.SPC; terrain/size strings). Then 54f6:0000 dialog frame, DATA\OPTIONS.DAT read (7bab:223b), 7bab:0634 side panel draw, 7bab:0bab difficulty_rating, 7bab:0f88 DATA\QUOTES.DAT random quote, STRING.DAT group 7 captions.
18. Player setup: per side row (Human / Computer ("Not used" / "Enhanced" / "Observe" via 64d2:0137 ui_side_setup_list, toggles 64d2:04cc/0508/053f); click a row -> 7bab:16ea -> 7bab:180b "Setup Side" dialog: name (default from side table), type, hero list (list_carried_items), 7bab:1be6 / 1d0f (name/colour/flag; 7bab:20dc reads name lists). Difficulty/option checkboxes: 7bab:12ca "difficulty affecting" dialog (STRING.DAT 4,5,8,9,10), ten game options (neutral cities, diplomacy, quests, hidden map, view enemies, view production, intense combat, quick start, military advisor, random turns). Load game: 7721:026b list (SAVE_any.DAT, 10 slots, names in SAVEINFO.DAT) -> 7721:02d3 load. Settings (Game menu, alt X): music/effects/speech toggles 64d2:0576 -> DATA\OPTIONS.SND.
19. Start: 7bab:0cfe start_game_from_setup: needs >=1 non-"3" side else sound_chord; writes DATA\OPTIONS.DAT; fixes side types; music_cue(0xb); advisor_speak(1); copies the 10 options to scenario state; 5db9:0519; 8065:0aeb; 8065:0a6e if hidden map; then 8065:0000 game_screen_start(1,...).
20. 8065:0000 game_screen_start(new=1): turn_order, next_side, draw_turn_strip (7cc6:0952), 79fa:0000 (setup_capitals 79fa:07ca, setup_garrisons, random sites, diplomacy_init, army move flags), redraw map (8611/834b), warn "no humans" (STRING.DAT 14) if all computer, then turn_loop = FIRST TURN begins.
Music cues (7dda:0000 music_cue(cue) -> FILE.DAT group -> music_load_xmi 255e:032f "SOUND\" + s/m/r (speaker/MT-32/Sound Canvas prefix) + name .XMI, music_play 255e:0412): cue0 FILE.DAT idx 8 (start screen/menu); 3: 9; 1: 10; 2: random of 10/11/12 by game state; 4: 12; 5: 13; 6: 14?; 7..0xb -> idx 15..19 (0xb = game start). Literals seen: STARTUP.XMI, INT2.XMI, INT12.XMI. Exact mapping needs FILE.DAT (not on disk). Samples: SOUND\*.8SN (dramatic, war, splash, turn), advisor speech SOUND\vmess00.TXT / vgreet0.TXT etc. (7dda:026f advisor_speak; subtitles .TXT 7dda:0d01).

## UI building blocks
| function | role | rebuilt | Deluxe-shared |
|---|---|---|---|
| 22bf:0757 / 22bf:07a5 | mouse show / hide (save-under blit via fn ptr 451b:2a74) | no | no |
| 22bf:036f / 22bf:002b | mouse cursor / save-bitmap init | no | no |
| 22bf:0944, 22bf:08b1, 22bf:0af4 | mouse button/position poll, hit test | no | no |
| 21b5:0003 / 21b5:0065 | get event (key+mouse) | no | no |
| 17be:0064 | key dispatcher (named board_proc) | yes (board_proc) | no |
| 1726:0009 | mouse click dispatcher | no | no |
| 78a8:0059 / 78a8:0000 | font loader (.fnt/.fin) | no | no |
| 21e2:01f7/0401/04aa, 7ecb:00bf/00d6 | draw text / centered text, 21e2:0ab8 measure | no | no |
| 78a8:06ae / 18a9:066e,03b3,05f0 | hotspot-by-id lookup (JOIN.DAT) and button enable/state | no | no |
| 54f6:0000 / 54f6:069c | open/close dialog frame (saves background) | no | no |
| 7b4c:0088 / 796c:0000 | message/confirm box, list picker | no | no |
| 2372:132f, 2372:102d, 2372:0047, 2372:122f, 7ae8:0052 | menu bar draw, redraw, open menu, build | no | no |
| 7b20:0000 (+01f3, 0229) | palette load / set (w2c_setGamePalette) | yes | no |
| 2012:0043, 2012:01fe..., 251d:00cf | screen/page setup, plane blits, mask build (w2c_makePictureMask) | partly (mask yes) | no |
| 197b:0005 / 1719:0059 | .PCK picture loader / decode | yes | not in matches |
| 255e:0005, 255e:02ab, 255e:0412, 255e:032f | sound_init, poll, music_play, load xmi | no | no |
| 7dda:0000, 7dda:0bc5, 7dda:026f | music_cue, sound_options_load, advisor_speak | no | no |
| 7bab:0cfe | start_game_from_setup (w2c_configureSetupSides) | yes (setup config only) | no |
| 7bab:0194 | scenario load (w2c_prepareScenarioData) | yes | no |
| 216d:002e | rect copy | no | yes (only one of this list in classic-deluxe-matches.tsv) |
| everything else listed (main 1a4c:000b, 18a9:000e, 7f77:0000, 7bab:0000, 7bab:0416, 7bab:0634, 7bab:180b, 7bab:12ca, 64d2:0137, 7721:019d/026b/0414, 8065:0000, 79fa:02cd, 7ecb:03a0) | no | no |

Only 296 of 1593 Classic 1.02 entries have a compiled name; none is a front-end screen. startup.c/scenario_start.c/new_world.c rebuild game-state setup (city production, capitals, world), not UI. Few Classic UI functions are byte-shared with Deluxe: the classic-deluxe-matches.tsv hit for these is only 216d:002e (matches exist mostly for runtime/library code).

## Data files the front end needs from a Classic install
WARLORD2.EXE (reference only); DATA\STRING.DAT, ERROR.DAT, FILE.DAT, AREA.DAT, BUTTON.DAT, JOIN.DAT, SCENARIO.DAT, TERRAIN.DAT, OPTIONS.DAT, OPTIONS.SND, QUOTES.DAT, SAVEINFO.DAT, MAPINFO.DAT; standard.pal, black.pal, terrain%d\war2.pal, TERRAIN%d\MAPCOLOR.DAT, STAND.PCK, files_any .PCK (terrain/unit pictures); fonts *.fnt/.fin (Chance36, Chance17, ...); UDB\UDB.CUR, UDB\UDB.DAT; help\warlord2.hlp, HELP\HMOUSE.GFX, HKEYS.GFX, HITEM.GFX; <scenario>\<scenario>.scn/.map/.sgn/.itm (six shipped scenarios), RANDOM\RANDOM.DAT/.MAP/.SCN/.SGN/.RD/.SPC, SAVE\*.DAT, SAVE\RMAPTEMP.DAT; sound: SOUND.DAT, MIDPAK/DIGPAK drivers and .ADV timbres, SOUND\*.XMI (STARTUP, INT2, INT12 ...), SOUND\*.8SN, vmess/vgreet .TXT; SWAP.DAT (created at run time).
