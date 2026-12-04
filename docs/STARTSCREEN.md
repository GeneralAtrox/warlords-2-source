# Classic start screen

The first screen of Warlords II Classic after the opening, as `WAR2.exe` rebuilds it. Addresses are
WARLORD2.EXE 1.02a segment:offset. Code: `src/modern/warlords2-classic/` `ui_data.c` (data files),
`ui_kit.c` (pictures, buttons, cursor), `menu_bar.c` and `menu_table.c` (the bar),
`start_screen.c` (the screen), `script.c` (headless input).

## Data

- `DATA\STRING.DAT`, `FILE.DAT`, `ERROR.DAT`: a header of {u16 group offset, u16 count}, each group
  a list of u16 string offsets. FILE.DAT names every file: group 66 the four background quarters
  (`STARTUP0-3`), group 3 the pictures, group 24 the cursor sheet (`STAND.PCK`), groups 7 and 8 the
  music folder and name (`SOUND\` + `R` + `STARTUP.XMI`).
- `AREA.DAT`, `BUTTON.DAT`, `JOIN.DAT`: hot areas, buttons (id, value, look, active, rectangle, the
  source of each look in the picture), and which sets each screen uses. The start screen is screen 1.
- `SCENARIO.DAT`: 84-byte records; +0x14 folder, +0x1c description, +0x44 picture folder. The
  screen opens on Erythea, the default the program names at start.
- `SAVEINFO.DAT` / `MAPINFO.DAT`: per slot a flag byte, a 2-digit length and the name. A slot counts
  when flagged and `SAVE\SAVEn.DAT` (or `SAVE\RMAPn.DAT`) exists.
- Fonts (`TEXT`, `CHANCE36`, `CHANCE17` .FNT/.FIN): up to four stored colour variants. 78a8:06ae picks
  the variant with the asked body, edge and key colours, or recolours the last one from variant 0.

## Drawing (7f6f:011e, 7f77, 7ae8:02d8)

1. Palette `STANDARD.PAL`.
2. Bar: fill (0,0,640,17) colour 15; titles in TEXT at (x+2,1), x from 8, each box rounded text
   width + 8, next title 16 further. The bar is drawn while every menu is enabled, so all titles stay
   black after the menus are turned off. 8cd0:0998 then fills (437,0,202,17) colour 15.
3. Background quarters from row 17 down (top quarters source rows 17-239), order TL, TR, BL, BR.
4. Panel: fill (336,166,248,28) colour 3; the description in CHANCE17 colours (15,0,3) centred on
   x=460 at y=172; picture 2 (`<scenario>\PICS\SCENARIO.PCK`) source (0,0,264,225) at (328,200).
5. Buttons from `STARTBU.PCK`: New Scenario (100), Random Map (102) and Begin (103) normal, Load Game
   (101) normal with a saved game, else greyed; 104-113 hidden.
6. Menus: every item off, then Load game (if a saved game), Load map (if a saved map) and Quit on.
7. Cursor: `STAND.PCK` cursor 0, 16 by 16, key colour 10, hot spot at its top left.

## Behaviour (18ac:000f, 17c0:0064, 234a)

- A press on a normal button shows it pressed; on a pressed or greyed one it dings. While held the
  look follows the mouse; release over it acts. Right button: help (not rebuilt).
- Menus: hold the left button on a title, release over an item. Keyboard: the Alt key of a title
  (SSG Alt+A, Game Alt+F, Order Alt+O, Report Alt+R, Hero Alt+H, View Alt+V, History Alt+Y,
  Turn Alt+T), F1 or Ins reopens the last; Up/Down move over enabled items, Left/Right change menu,
  Enter picks, Esc closes (and dings). An item's own key (Ctrl+Q, Alt+L ...) lights its title for
  three BIOS ticks and does nothing if the item is off.
- Enter is Begin. Esc and unknown keys ding. Capital letters are ignored. Quit ends the program
  (the original first shows its "Farewell, Warlord!" picture, not rebuilt).

## Proof

`WAR2.exe INSTALL --headless --no-opening --shots DIR --input "300:shot first;..."` on MAGNUS. Frames
compared by colour index with the DOSBox captures in `.work\frontend\original`: `first`, `menu_down`
(Alt+F, Down), `menu_right` (then Right) and `menu_closed` (then Esc) match with 0 differing pixels,
cursor included; `menu_game` differs only by the cursor and the Quit highlight, as the capture was
taken from the keyboard.
