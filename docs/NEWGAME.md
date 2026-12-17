# Classic new game: chooser, Random Map, Begin and the player setup

What `WAR2.exe` rebuilds between the start screen ([start screen](STARTSCREEN.md)) and the first turn,
in the order a player meets it: New Scenario's chooser, the Random Map panel, Begin's "Creating the
strategic map" scroll, the player setup screen and its two dialogs. Addresses are WARLORD2.EXE 1.02a
segment:offset. The choices end in `W2cNewGame` (`src/modern/warlords2-classic/new_game.h`): the
scenario and its record, the random-map settings, each side's name, player, level and leader, the ten
options, "I am the Greatest" and the scenario segment (`<scn>.SCN`, 12001 bytes) with those choices
written in. The setup screen's Begin hands off to the live 640×480 game screen (`game_screen.c`),
which runs the full match (including save/load and computer turns).

Frames are compared by colour index with DOSBox captures of the original (`tools/capture_original.py`
on MAGNUS). In DOSBox a click on the small 64 by 23 picture buttons (OK, Done) often sticks pressed, so
those captures use Enter and Esc. DOSBox also places the mouse about 1.5% short of the point asked for;
the rebuilt runs click where the original's cursor really was.

## New Scenario's chooser and the Random Map panel

Addresses are WARLORD2.EXE 1.02a. Code: `chooser.c` (the chooser), `random_panel.c` (the random
map panel), `start_screen.c` (7f6f:0000, 0332, 02bf, 011e and the button handlers).

### The chooser (New Scenario, 7f6f:058d, 0725)

- **Data.** Every `SCENARIO.DAT` record (up to 30): the list shows `name`; the crystal ball shows
  name, description, cities (+0x4c), ruins (+0x4e) and players (+0x50). Buttons: JOIN screen 29
  (set 29, `NEWSCNBU.PCK`): 470 line up, 471 line down, 472 page up, 473 page down, 474 OK,
  475 Cancel, 476-482 the seven rows (no picture).
- **Drawing.** 54b4:0000 (1.02 54f6:0000) opens dialog 0x13: the screen under (64,44,512,364) is
  saved, `NEWSCEN.PCK` (picture 59) is drawn at (80,45) 480x360, then a colour 0 frame round
  (79,44,482,362) with a two-pixel shadow right and below. The empty ball (288,100,256,212) is
  saved and put back before each info redraw (09a6). Info: CHANCE17 colours (5,0,3); name
  centred on x=416 at y=101, description at y=174, cities right-aligned to x=368 and ruins from
  x=472 at y=234, players centred at y=254. List (0d55): rows at (112,153+20i), the highlighted
  row white (15), the others colour 5; the list box (112,153,136,140) is cleared to 0 only when
  the top row differs from the last one cleared for (DS 2a6f, kept between openings).
  0a96: the up arrows (470, 472) are greyed when the first row shows scenario 0, the down
  arrows (471, 473) when the last row is empty or the last scenario; with the six stock
  scenarios all four are greyed. 1a16:0001: while a dialog is up, the Enter button (OK) gets a
  black frame with cut corners two and three pixels outside it.
- **Behaviour.** The list opens scrolled so the current scenario is on a row and highlighted.
  A row click highlights it and shows that scenario; 470/471 scroll one row (the highlight
  follows its scenario until it would leave the list, then sticks to the edge row), 472/473
  scroll up to seven rows. OK (0b8e) and Cancel (0ba0) close the dialog (0963, 54b4:06b8 puts
  the screen back) and call 067c: OK stores the scenario (`game->scenario`, `game->record`) and
  turns the random map off (DS 28ec = 0); both then redraw the start screen without its
  background (7f6f:0000(0)). Keys (17c0:0064 with DS 167e set): Enter = OK, Esc = Cancel,
  capitals ignored, Del ignored, every other key (arrows, Alt keys, Ctrl+Q) dings; the menu bar
  does not open. New Scenario stays drawn pressed under the dialog.

### The start screen after a choice (7f6f:0000(0))

Fills (437,0,202,17) white, reloads the start screen's buttons, then 0332 (the scenario
picture from `<picture folder>\PICS\SCENARIO.PCK`, or the random panel), 02bf (the title box
(336,166,248,28) colour 3 with the description, or STRING 0,0 "A Random World", CHANCE17
(15,0,3) centred on 460 at y=172) and 011e (buttons and menus). The screen opens on Erythea
once (DS 2a30); the setup screen's Main Menu redraws everything but keeps the choice.

### The Random Map panel (Random Map = 102, 7f6f:05f5)

- **State** (`W2cRandomMap`, DS 28ee-2903): slider positions 0-6 (start 3,3,2,3), "chosen"
  flags (start all 1), terrain type 0, allies 0. Random Map sets DS 28ec (`game->random_map`),
  redraws panel, title and buttons; it is greyed while the panel shows.
- **Drawing (0332).** The panel box (328,200,264,225) colour 3; per slider i (Water, Hills,
  Cities, Forest = STRING 2,i) the label right-aligned to x=376 at y=215+30i, `STARTBU.PCK`
  (496,80+20*value,120,20), or (496,220) when random, at (384,216+30i), and the value from x=504:
  "(%d%%)" of 5..17 (Water, Hills), "(%d)" of 70..100 (Cities), "(%d%%)" of 9..21 (Forest), or
  "(?)". Then the terrain type (`DATA\TERRAIN.DAT`: u16 count, 0x34-byte records, text at +2) at
  (336,340) and STRING 3,allies at (336,365). One part is redrawn after a change, its box
  (DS 296c) filled first. Buttons (011e): 104-109 shown, 110-113 drawn pressed while their
  slider is random (18a9:05f0 draws even when the look is unchanged, so they show again after
  a row's box is filled).
- **Behaviour.** 106-109 (0512): a release on a chosen slider sets the position
  (mouse x - 384) * 7 / 120; on a random one it makes the slider chosen again with its old
  position. 110-113 (0571): the slider becomes random. 104 (063a): next terrain type, modulo the
  file's count (1 in the stock data). 105 (0661): allies toggles. These are mouse-only in the
  original (17c0:0064 has no keys for them); Enter is still Begin. New Scenario's OK leaves the
  random map.

### Proof

Text: 7ecb:00bf skips only the key colour of the variant as it is after recolouring, so a recoloured
variant (CHANCE17 5,0,3 in the ball) draws its black fringe too (`font.c`, fixed in this job).

`.work/setup/a/run2.sh` (`mb.py --dir setup-a`), 22 frames compared by colour index with DOSBox
captures, all 0 differing pixels, cursor included: `first`; `orig1/chooser`, `orig1/pick_dragon`,
`orig4/enter` (Dragon Realms picked, Enter = OK); `a/cap1/*` (Random Map, Water slider, Hills "?",
Cities slider, a click between 104 and 105, Hills "?" pressed again, Hills slider re-chosen, New
Scenario + Enter leaving the random map); `a/cap4/*` (allies Yes, No, Down arrow in the chooser,
Esc back to the random panel); `a/cap3/*` (a random slider clicked keeps its old position). DOSBox
places the mouse about 1.5% short of the asked point (asked (400,390) lands at (394,377)), so the
rebuilt runs click where the original's cursor really was.

## Begin: "Creating the strategic map" and the player setup screen

The start screen's Begin (1.02a 7f6f:060f) calls 7ba0:0000 (1.02 auto_ui_options_menu) with (1, 1, 1, 0):
draw the setup background, load the scenario under a scroll, then the player setup screen. Dialogs closing
on the setup screen call it with (0, 0, 0, 1): buttons and looks only. Code: `setup_screen.c` (flow,
handlers, keys), `setup_draw.c` (panels, rating, quote, looks), `creating_map.c` (the scroll),
`scenario_load.c` (files and 3c04 fields), `new_game.c`.

### Data

- `<scn>\<scn>.SCN` (12001 bytes) is the scenario segment 3c04, kept in `W2cNewGame.scenario_data`; side
  fields at 0xa0 body, 0xb0 edge, 0xc0 level, 0xd0 controller, 0xe0 leader, 0x137 in play, names at side*0x14;
  0x116 "I am the Greatest", 0x120 random map, 0x12e tutorial, 0x157b city count, cities from 0x157d (0x41 each).
  `.MAP` (34944) and `.RD` (17472) are read by 7ba0:0328 for the game screen; here they are only checked.
- DATA\OPTIONS.DAT: ten u16 (7ba0:2240 read, 228e write); presets DS 239a; QUOTES.DAT: a 2-digit count, then
  per quote a 3-digit length and text, `|` ends a line.
- Pictures: BSCROLL (0x46) and RMAPBAR (0x36) are drawn with colour 10 left out (picture flag 0x20,
  1997:027e); MARBLE (0x19), SETUPBU (0x1f), SSG (0x34) opaque. Positions: DS 23ea-2580 (side rectangles,
  name labels, portraits, player buttons, Character boxes, rating, quote lines, logo).
- Strings: group 0x87 / 0x89 the scroll texts, 6 "Difficulty Rating %d%%", 7 "Options", "Game".

### Drawing

1. SCREEN0-3 quarters from row 17 (805e:092a(0)); the menu bar redrawn as its menus are (234a:1204(0)).
2. Scroll (dialog 0x17, 54b4:0000): the screen under (144,54,368,351) kept, BSCROLL at (160,55). Text lines in
   CHANCE17 (0,7,1) centred on x 328 from y 161, 20 apart (805e:1471); the bar outline colour 0 at
   (232,255,192,25) (4bab:01b5); progress (4bab:01ff): RMAPBAR (0,0,(p+10)/10*16+16,21) at (232,257), the scroll
   put back under (296,237,64,17), "p%" centred at (328,237). Loading: 0, 20 (.SCN read), 60 (.MAP/.RD), 100
   (cities reset, 623c:0000), then 10 BIOS ticks. Creating (8344:234b): the scroll put back under
   (200,175,248,105), the new text, 10% per tenth of the 112 map columns. The mouse is hidden throughout.
3. Scroll taken down, STANDARD.PAL, OPTIONS.DAT read; MARBLE at (16,30); the eight panels (7ba0:0639:
   frame in the side's two colours, name on a colour-3 label, portrait, player button, Character box);
   the rating (0bb0) over a marble patch; SSG.PCK at (440,277); the quote (0f8d, dice(1, count, 0));
   "Options" (512,48) and "Game" (512,206); button set 3 and its looks (041b).

### Behaviour

- Player button (125-132, 0a53): human, Knight, Lord, Warlord, Off, human; the old look rolls through three
  frames a BIOS tick apart; the leader is cleared. Portrait / Character (133-140, 149-156): Setup Side
  for a side in play. Presets (145-147) copy the first six options; the matching one shows
  pressed. Edit Options (148): Game Options. I am the Greatest (143/144): every side a computer
  Warlord, or off. Recall Options (157): OPTIONS.DAT again. Random Characters (158, greyed without a
  computer side): dice(1, cards-1, 0) leader per computer side.
- Begin (141, Enter): dings when no side plays; else writes OPTIONS.DAT, fixes the sides (not in play:
  computer Knight; Off: out of play, capital neutral; human: level Warlord), copies the options into 3c04 and
  returns the game. Main Menu (142, Esc): back to the start screen. Menus: only Load game / Load map (when
  saved), Save map (random map) and Quit; Ctrl+Q quits. Right button: help (not rebuilt).
- Tutorial scenario: options from preset 0, straight to Begin. Random map: generates all six
  `RANDOM\*` files via the proven Random Map generator (`w2c_generateRandomMapFiles` in
  `random_map_gen.c`) before entering the live game screen.

### Proof

`WAR2 --headless --no-opening --quote 1`, Begin clicked at (156,398): frames match `orig5/b0` (Loading
100%), `b1` (Creating 10%), `b2` (60%), `orig6/setup`, `cycle1`, `cycle2` with 0 differing pixels. With
`--quote 9` the captures `.work/setup/c/orig7` (Advanced, I am the Greatest on and off, Recall Options, Lich
King cycled twice) match except the cursor box (DOSBox put the mouse a few pixels off at the screen corner).
Enter starts the game (choices reported); every side Off then Enter dings and stays; Esc returns to the
start screen; Ctrl+Q quits.

### Setup Side close (follow-up)
- 2029 OK repaints the side panel (0639(side,1), marble source x rounded down to 8); 1fdc Cancel does not.
  w2c_runSetupSide returns W2C_SCREEN_CANCELLED for Cancel (new enum value), and act() repaints only on DONE.
- D's capA steps in place match with `--quote 11` (not 10): side0, side0_closed, side1, side1_down, side1_pick,
  side1_typing, side1_renamed, side1_ok all 0 differing pixels over the full frame. In `setup`, 172 px differ
  at (153,385)-(165,413), only around where the cursor is after the first click.

## The setup screen's dialogs: Game Options and Setup Side

Two dialogs the player setup screen opens: Game Options (Edit Options) and Setup Side (a side's portrait or
Character box). Code: `game_dialogs.c` (the dialog event loop, `--dialog` proofs), `options_dialog.c`,
`side_dialog.c`, `text_input.c`, `dialog_draw.c` (dialog box, bevel, field, shield, default-button frame).
Addresses are WARLORD2.EXE 1.02a.

### Data

- Dialog 4 of the dialog tables (DS 0x6a8 rectangle, 0x638 picture corner): (120, 50, 400, 360), picture 25
  `MARBLE.PCK`. Game Options uses JOIN.DAT screen 4 (buttons 159-168 options, 169-171 presets, 172 Done);
  Setup Side screen 27 (457 OK, 458 Cancel, 459 name field, 460/461 one up/down, 462/463 page up/down,
  464-468 leader rows).
- STRING.DAT group 8 "Game Options", 9 and 10 the two headings, 4 the option names, 5 Average/Strong/Active;
  "On"/"Off" and every Setup Side text are DS strings (0x25c7-0x2634). Presets: DS 0x239a.
- Leaders: `CARDS\<K|L|W>nnn.DSC` by the side's level (Knight, Lord, Warlord), numbered from 0 while the
  file exists (796c:03d9 case 7); the first line is the name, lines 1-6 the description (7ba0:20e1).
  The line scan steps over each CR's LF without looking at the next character, so of two CRs in a row
  the second stays in the line before.
- Shields: `TERRAIN0\SHIELDS.PCK` (picture 5), 40 by 40 per side at x = side * 40 (860e:0bf7 kind 0).

### Drawing

- Dialog open (54b4:0000): the screen under (x-16, y-1, w+32, h+4) is saved; the picture is drawn over
  the rectangle, a black outline one pixel outside, a two-pixel black shadow right and below. Close
  (54b4:06b8) puts the saved screen back. 54b4:0727 redraws part of the picture (values, leader text).
- A button of the Enter list drawn while a dialog is open gets a two-line black frame with cut corners,
  2 and 3 pixels outside it (1a16:0001): Done, OK.
- Game Options (7ba0:12cf): "Game Options" CHANCE36 white centred at (320, 55); white lines at y 111/250
  and black at 112/251, from x 160 for 320 pixels, broken under the headings (colour 3, text width + 8);
  headings centred at (320, 104) and (320, 243). Options in two columns (x 128, 320), rows 30 apart from
  y 131 (the six that affect the rating) and 270; values yellow (colour 7) 128 to the right. View
  Production shows Off when its value is 1. Changing one of the first six redraws the rating under the
  dialog (7ba0:0bb0).
- Setup Side (7ba0:1810): "Setup Side" CHANCE36 at (320, 55); two frames (138,107,368,67) and
  (138,194,368,165), each an outline in the side's edge colour and two in its body colour, one pixel up
  and left each; "Side Name" (160,96) and "Leader" (160,181) in the side's colours on colour 3; shields at
  (144,122), (456,122), (144,202); "Retype the name of this side" centred at (320,116); the name field
  (229,138,188,22): colour 3, bevel 4/2, name at +3,+2; black underlines and "Name" (196,203),
  "Description" (384,203); the list box (188,248,188,102). A human side shows "N/A" twice and no list. A
  computer side lists five leaders at (196, 252 + 19 n) in its level's colour (Knight 5, Lord 7, Warlord 9),
  the chosen one white; the chosen leader's name at (192,224) and six description lines at (384, 224 + 20 n).

### Behaviour

- Buttons act on release over them. With a dialog open the menus take no keys; capital letters are
  ignored, Enter and Esc press Done (Game Options) or OK / Cancel (Setup Side) at once, every other key
  dings (17c0:0064, 17c0:03ef), Ctrl+Q included.
- Game Options: an option button cycles Neutral Cities Average, Strong, Active and switches the others; a
  preset sets the first six options; a preset button shows pressed while the six equal it (7ba0:1246).
- Setup Side: rows with a leader can be picked (the row's leader becomes the side's); the arrows move the
  list one or up to five leaders and are greyed where it cannot move and for a human side. The list opens
  with the side's leader in the last row when it is past the fifth. Clicking the name field types a new
  name (7b41:03a6): the field starts empty, letters ' ' to 'z' up to 14 while the name is under 128
  pixels, Backspace, Enter keeps, Esc or Del keeps the old name; a '`' cursor blinks white/blue every ten
  BIOS ticks; the mouse cursor is hidden meanwhile. Cancel restores the name and leader. A side the
  scenario lacks opens nothing.
- Results: `game->options`, `game->sides[side].name/leader` and the same fields in `scenario_data`.

### Proof

`WAR2 --dialog options` / `--dialog side:N[:knight|lord|warlord]` open a dialog on Erythea at once. Frames
compared by colour index with DOSBox captures `.work/setup/d/capA` and `capB` (mouse placed where the
capture's cursor is): opt, opt_toggle, opt_toggle5, opt_adv (a click between the preset buttons), side0
(human), side1 (Knight), side1_down (one down), side1_pick (row picked), side1_typing (typing "ab"),
side1_renamed: 0 differing pixels inside the dialog. In place through the setup screen (`--quote 10`), the
same frames differ only in the quote panel; after OK the side panel's marble differs (setup screen redraw).
