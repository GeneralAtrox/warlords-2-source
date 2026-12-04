# Classic opening: what START.EXE does

Traced by disassembling the original `START.EXE` from a Classic 1.02a installation. The native version is [opening.c](../src/modern/warlords2-classic/opening.c); see [the plan](ROADMAP.md).

Source: START.EXE 74,570 bytes, MZ, plain Borland C++ 1991 large model with FP emulation (INT 34h-3Dh). Not packed.
Offsets below are IMAGE offsets (file offset minus 0xC00 header). DS = image 0x10430 (DS:x = image 0x10430+x).
Far calls seg:off resolve to image seg*16+off.

## 1. Screen mode
VGA BIOS mode 0x12, 640x480, 16 colours, 4 EGA-style bit planes. Mode table at DS:0x783 + 4*0x1a (type 4: 640x480, BIOS mode 18);
set by 0x81e1 -> 0xb9ef (INT 10h). Main hard-codes type 4 (DS:0x1498=4, main 0x625a..0x62f8). No fallback to 350-line modes is used.
Palette: 16 entries, files `%2d %2d %2d` x16 (0-99 percent). DAC value = (int)((p+0.5)*0.64), identical to
palette_channel() in map_picture.c (float consts at DS:0x305=0.5f, DS:0x309=0.64). Entry i goes to DAC i, but 6->0x14 and 8..15->0x38..0x3F
(same as w2c_setGamePalette). Set instantly with INT 10h AX=1010h one register at a time (0x54d6 -> 0x56a2). There are NO stepped palette fades.
Palette selector: 0 = START\LOGO.PAL, 1 = START\SCREEN0.PAL, 2 = BLACK.PAL (root).

## 2. Sequence (all durations are BIOS ticks, 18.2065 Hz, 1 tick = 54.93 ms; sequence function 0x5751)
Timing source: delay(n) at 0x5be5 reads the tick count (INT 1A AH=0 via biostime) and spins until start+n <= now,
calling the skip check each spin; leaves early within the last 2 s before midnight (0x5bb9). No PIT programming, no 0x46C peeking.
Wipe = 0x5c3d(picture): 240 iterations k=0..239 copying picture row 2k (from top) and row 479-2k (from bottom) to the screen
(640x1 line blits), i.e. interlaced meet-in-the-middle reveal; delay(1 tick) every 4th iteration (k%4==0) = 60 ticks = 3.30 s.
1. t=0: load START\DING0.SND (if sound), start XMI (see 3), palette 2 (black). Screen is black.
2. Load SSG.PCK (640x480), palette 0 (LOGO.PAL), wipe (3.30 s). Free. Hold delay(10) = 0.55 s. [0x5751..0x57c9]
3. Load BLACK.PCK (all index 0), wipe over the logo (3.30 s). Free. Palette 2.
4. Load START.PCK (640x480 warrior and dragon), palette 1 (SCREEN0.PAL), wipe (3.30 s). Free. Hold delay(20) = 1.10 s.
5. Title: capture screen rect (80,0,480x240) as background; load STEXT.PCK (480x210 "Warlords II" lettering, colour 13 = transparent key).
   Loop A: h=6,12..210 (35 steps): composite bg rows 0..h plus the bottom h rows of the lettering (masked) into a 480x210 buffer, wait vertical
   retrace (0x67cc, port 3DAh bit 3), blit buffer rows 0..h to screen at (80,0); Borland delay(20 ms). Lettering descends from the top, ends at y=0.
   Loop B: s=6,12..30 (5 steps): redraw 6 rows of saved bg at (80,s-6), draw full lettering at (80,s), retrace wait, delay(20 ms).
   Final title rect = screen (80,30,480x210). Native: about 35+5 steps at about 33 ms (retrace-limited), approx 1.3 s total. [0x5843..0x5a60]
6. Re-capture screen (80,30,480x210) as clean bg. Play the chime (DING0.SND) now. [0x5a78..0x5a85]
7. Sparkles (0x5cf7 load SPARKLE.PCK 128x41 = four 32x41 frames, key colour 13; 0x5d9d add; 0x5df9 draw/advance; table DS:0x40a, 31 entries):
   31 iterations; each iteration: skip check, add one sparkle at table entry i (top-left screen coords), advance and draw every active sparkle
   (max 20 slots) one frame, delay(1 tick). Each sparkle lives 7 frames using sheet x offsets 96,64,32,0,32,64,96. Entries 24..30 are 0xFFFF
   (off-screen padding so the last sparkle finishes). 31 ticks = 1.70 s. Positions (x,y), i=0..23:
   (88,59)(104,105)(136,58)(144,106)(168,151)(192,81)(224,93)(232,132)(256,143)(256,108)(288,98)(312,60)(328,139)(336,109)(368,142)(352,93)
   (384,112)(392,99)(424,112)(448,96)(464,130)(472,56)(496,100)(512,149). Redraw region is (80,30,480x210) from the clean bg each step.
   Then restore clean bg, free, delay(20) = 1.10 s. [0x5acc]
8. Capture screen (80,260,480x210) as credits bg. Seven credit pages in order DESIGN, ART, DEVEL, MUSIC, ASSIST, TESTING, TESTING2 (.GFX):
   draw text directly on the screen over the picture (0x5fe9, origin (80,260)), delay(60) = 3.30 s, restore bg, delay(5) = 0.27 s.
   65 ticks per page = 3.57 s; 7 pages = 455 ticks = 24.99 s. [0x5cb4, call list 0x5aec..0x5b38]
9. Free chime, load BLACK.PCK, wipe to black (3.30 s), free, palette 2. Return to main, exit(0).
Total about 44.0 s at the nominal tick rate (3.30*4 + 0.55 + 1.10*2 + 1.3 + 1.70 + 24.99). The 7 Hz (7 frame) sparkle/page timings are tick quantised: 
on a 55 ms tick wait the real wait is "until the count advances", so use exact multiples of 54.925 ms.

## 3. Music and sound
SOUND.DAT (text) `<digital driver file|NO_SOUND> <MIDI .ADV file|NO_SOUND> <int>` parsed by 0xba97 (sscanf "%s %s %d"; the int goes to DS:0xab4).
Music file = `START\` + letter + `ANIM.XMI`, built by 0xbdf1: MT32MPU.ADV -> M (MANIM.XMI); SC32MPU.ADV and GF1MIDI.ADV -> R (RANIM.XMI);
any other ADV (SB/FM/Adlib etc) -> S (SANIM.XMI). NO_SOUND for MIDI = no music. XMI: 4 channels, 376 notes, 48.9 s at 120 Hz, no loop controllers.
Starts at t=0 (0xbed4, before any picture, flags 0 = no loop). Not restarted. It is cut when the opening exits (~44 s) by sound shutdown 0xbd62.
Chime: DING0.SND is headerless unsigned 8-bit mono PCM, 15,105 bytes, played via DIGPAK at 11000 Hz (DS:0x1a78 = 0x2af8): 1.373 s, once, at step 6.
Played only when the digital field is not NO_SOUND and not IBMBAK.COM. Free at 0x5b3e.
In this install SOUND.DAT is `NO_SOUND NO_SOUND 0`, so the original would run silent.

## 4. Input and exit code
Only keyboard. Skip check 0x5b89 runs in every wipe iteration, every delay spin, every sparkle step, every scroll step: INT 21h AH=0Bh (kbhit);
if a key is waiting, INT 21h AH=07h reads it; Space (0x20), Esc (0x1B) or Enter (0x0D) = skip the WHOLE opening at once (palette to black, then shutdown
0x635e(0)); any other key is consumed and ignored. No mouse or controller test in the opening (mouse library code exists but is not called by the sequence).
Ctrl-C/Ctrl-Break/INT 9 Ctrl-C and critical-error hooks (0x6a7b, 0x6ac3, 0x6b28) swallow them. Exit code: 0 on normal end AND on skip (0x625a..0x6359, 0x5ba8).
Other codes: 1 (command-line argument given, or low memory), 5 (sound init failure after a keypress). WAR2.BAT tests `NOT ERRORLEVEL 0`, which is never true,
so WARLORD2.EXE always follows. Exit 0 does not reset to text mode (non-zero exit does, via INT 10h AX=3).

## 5. File formats
.PCK: identical to map_picture.c. 6-byte header (word 1 = 0x0001 in all five files, unknown meaning; word w; word h), then 4 planes each w/8*h bytes
packed (cmd<128 literal count+1; else 16-bit back distance (cmd*256+next, as negative) and count = next+1, overlapping copy). Verified: all five START .PCK files
decode to the exact file length. SSG 640x480, START 640x480, BLACK 640x480 (all zero), STEXT 480x210, SPARKLE 128x41. Colour 13 is the transparency key for STEXT and SPARKLE
(used by the masked blit at 0x7cc5 with a mask made at 0xb7ff). Pixel value = plane bits 0..3 (plane 0 is bit 0).
.PAL: 16 lines of `RR GG BB` percent text (CRLF). LOGO.PAL: 0 black, 1 99/70/00 gold... 15 white. SCREEN0.PAL: used with START/STEXT/SPARKLE and the credits (index 15 = white).
.GFX credit pages: ASCII with CRLF, commands start with '#': `#H` heading style (font Chance36, colour 15), `#T` text style (font Chance17, colour 15),
`#C(xxx,yyy)|text|` centred text at (x,y) relative to the page origin (80,260), `#E` end. Also supported by the interpreter but unused: `#L(x,y)|..|` left, `#R(x,y)|..|` right,
`#F`. Pages use x=240 (screen centre 320) and y from 2 to 192. Fonts: root CHANCE36.FNT/.FIN and CHANCE17.FNT/.FIN loaded at 0x48e2 (not decoded here).
.SND: raw unsigned 8-bit mono, no header, 11000 Hz (see 3). .XMI: Miles XMIDI, standard.

## 6. Function index (image offsets)
main 0x625a; sequence 0x5751; skip 0x5b89; delay 0x5be5; midnight guard 0x5bb9; wipe 0x5c3d; credit page 0x5cb4; sparkle 0x5cf7/0x5d4b/0x5d9d/0x5df9;
GFX interpreter 0x5fe9 (jump table at 0x617a, number parse 0x619e, point parse 0x61d9, string parse 0x6224, centre 0x5ee2, left 0x5ecb, right 0x5f0f);
palette 0x54d6 (+0x56d6 file read, 0x56a2 DAC set); PCK loader 0x65f3 (inner decoder 0x6524..0x65f2); blit 0x7492 (src,sx,sy,w,h,dst,dx,dy), masked blit 0x7cc5,
create bitmap 0x8396, free 0x8ae5, font init 0x48a9/0x48e2; video init 0x81e1, detect 0x6bfc, retrace wait 0x67cc; sound init 0xba97, music name 0xbdf1, music start 0xbed4,
stop 0xbf28, snd load 0xbfab, snd free 0xc0e0, snd play 0xc120, sound shutdown 0xbd62; exit 0x635e; kbhit 0x36c9; getch 0x34f5; delay(ms) 0x2f22.

## 7. Unproven
- Exact glyph drawing (shadow, anti-alias) of the credit text and the font file formats (.FNT/.FIN) were not decoded; the text is drawn by 0x9eea over the live picture.
- Borland delay(20 ms) calibration and the real cost of the retrace wait on the original, so loop A/B timing is an estimate (about 1.0 to 1.5 s).
- Whether MIDPAK cuts notes instantly at exit (assumed from 0xbd62) and what the third SOUND.DAT integer controls.
- Pixel-exact order of wipe rows within one 4-iteration group relative to the tick edge (the visible result is the same).
- PCK header word 1 meaning (value 1 in every file).
