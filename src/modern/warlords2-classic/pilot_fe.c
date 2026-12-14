#include "pilot_fe.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 1e68:000a (FUN_1e68_000a): waits for the start of the next vertical retrace, then for its end (input
   status port 3DAh bit 3). */
void w2c_waitVerticalRetrace(W2cVga *vga)
{
    while (!(w2c_vgaIn(vga, 0x3da) & 8))
        ;
    while (w2c_vgaIn(vga, 0x3da) & 8)
        ;
}

/* 1.02 1e68:0018 (FUN_1e68_0018): selects one plane for reading (graphics controller read map, index 4) and
   writing (sequencer map mask, index 2: 1 << plane, 0 from plane 8 on). Returns AX as the original leaves it. */
uint16_t w2c_selectVgaPlane(W2cVga *vga, int16_t plane)
{
    uint8_t count = (uint8_t)plane & 0x1f, mask = count < 8 ? (uint8_t)(1u << count) : 0;
    w2c_vgaOutWord(vga, 0x3ce, (uint16_t)((uint8_t)plane << 8 | 4));
    w2c_vgaOutWord(vga, 0x3c4, (uint16_t)(mask << 8 | 2));
    return (uint16_t)(mask << 8 | 2);
}

uint16_t w2c_selectVgaPlaneLowBits(W2cVga *vga, int16_t plane)
{
    uint8_t mask = (uint8_t)(1u << (plane & 3));
    w2c_vgaOutWord(vga, 0x3ce, (uint16_t)((uint8_t)plane << 8 | 4));
    w2c_vgaOutWord(vga, 0x3c4, (uint16_t)(mask << 8 | 2));
    return (uint16_t)(mask << 8 | 2);
}

/* 1.02 5c52:0247 (FUN_5c52_0247): when the word at ds:0x3384 is set, restores the bit mask (GC 8 = FFh) and
   write mode 0 (GC 5 = 0) after a glyph is drawn. */
void w2c_resetVgaWriteMode(W2cVga *vga, const uint8_t *restore)
{
    if (word16(restore, 0) == 0)
        return;
    w2c_vgaOut(vga, 0x3ce, 8);
    w2c_vgaOut(vga, 0x3cf, 0xff);
    w2c_vgaOut(vga, 0x3ce, 5);
    w2c_vgaOut(vga, 0x3cf, 0);
}

/* 1.02 5c52:0144 (FUN_5c52_0144): draws character ch of the BIOS 8x8 font (F000:FA6E, romFont) at text cell
   (column, row) of the planar screen in colour `color`, inverse when `inverse` is set. The row width is 80 bytes
   when the adapter word (far pointer ds:0x34e7) is 1, 2 or 4, else 40. Write mode 2 with all planes enabled:
   the cell's last line is cleared first and read back into the latches, then each font line becomes the bit
   mask for one write of the colour. restore is the word at ds:0x3384 (w2c_resetVgaWriteMode). romFont points at
   F000:FA6E; a character from 80h up (sign-extended) reads below it. */
static int glyphSkipsLatchLoad;

void w2c_drawRomGlyph(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont, const uint8_t *restore,
                      int16_t column, int16_t row, int16_t ch, int16_t color, int16_t inverse)
{
    uint16_t kind = word16(adapter, 0), width = (kind == 1 || kind == 2 || kind == 4) ? 0x50 : 0x28;
    uint16_t at = (uint16_t)((uint16_t)((uint16_t)row << 3) * width + (uint16_t)column);
    uint16_t font = (uint16_t)((uint16_t)ch << 3), last = (uint16_t)(at + width * 7);
    w2c_vgaOut(vga, 0x3ce, 5);
    w2c_vgaOut(vga, 0x3cf, 2);
    w2c_vgaOut(vga, 0x3c4, 2);
    w2c_vgaOut(vga, 0x3c5, 0xf);
    w2c_vgaOut(vga, 0x3ce, 8);
    w2c_vgaOut(vga, 0x3cf, 0xff);
    w2c_vgaWrite(vga, last, 0);
    if (!glyphSkipsLatchLoad)
        w2c_vgaRead(vga, last);
    for (int line = 0; line < 8; ++line) {
        uint8_t bits = romFont[(int16_t)(uint16_t)(font + line)]; /* F000:FA6E + a signed offset */
        w2c_vgaOut(vga, 0x3cf, inverse ? (uint8_t)(bits ^ 0xff) : bits);
        w2c_vgaWrite(vga, at, (uint8_t)color);
        at = (uint16_t)(at + width);
    }
    w2c_resetVgaWriteMode(vga, restore);
}

/* Wrong on purpose (the negative check): leaves the latches as they were instead of loading the cleared line. */
void w2c_drawRomGlyphNoLatchLoad(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont, const uint8_t *restore,
                                 int16_t column, int16_t row, int16_t ch, int16_t color, int16_t inverse)
{
    glyphSkipsLatchLoad = 1;
    w2c_drawRomGlyph(vga, adapter, romFont, restore, column, row, ch, color, inverse);
    glyphSkipsLatchLoad = 0;
}

/* 1.02 1ec0:000e (FUN_1ec0_000e): reads the mouse (INT 33h AX=3); stores x >> [ds:0x69b6] (arithmetic) and y in
   the words at ds:0x3560/0x3562 and returns the button bits. */
uint16_t w2c_readMouseState(W2cInput *input, const uint8_t *shift, uint8_t *position)
{
    uint16_t regs[4] = {3, 0, 0, 0};
    w2c_mouseInt(input, regs);
    put16(position, 0, (uint16_t)((int)(int16_t)regs[2] >> (shift[0] & 0x1f)));
    put16(position, 2, regs[3]);
    return regs[1];
}

/* 1.02 7ecb:01dc (FUN_7ecb_01dc): empties the keyboard: getch while kbhit (Borland runtime, with the ungetch
   pair at ds:0x3ebe). */
void w2c_drainKeyboard(W2cInput *input, uint8_t *unget)
{
    while (w2c_kbhitBlock(input, unget))
        w2c_getchBlock(input, unget);
}

/* 1.02 1e68:003a: enables all four planes for writing (sequencer map mask = 0Fh); returns AX = 0F02h. */
uint16_t w2c_enableAllVgaPlanes(W2cVga *vga)
{
    w2c_vgaOutWord(vga, 0x3c4, 0x0f02);
    return 0x0f02;
}

/* 1.02 1e68:0047: graphics controller mode register (index 5) = mode; returns AX = mode << 8 | 5. */
uint16_t w2c_setVgaGcMode(W2cVga *vga, int16_t mode)
{
    uint16_t ax = (uint16_t)((uint8_t)mode << 8 | 5);
    w2c_vgaOutWord(vga, 0x3ce, ax);
    return ax;
}

/* 1.02 5c52:005a: draws a NUL-terminated string of at most 80 characters with w2c_drawRomGlyph, one text cell
   to the right per character (characters sign-extended, as the original's CBW). */
void w2c_drawRomString(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont, const uint8_t *restore,
                       int16_t column, int16_t row, const char *text, int16_t color, int16_t inverse)
{
    for (int count = 0; count < 0x50 && *text; ++count, ++text, ++column)
        w2c_drawRomGlyph(vga, adapter, romFont, restore, column, row, (int16_t)(signed char)*text, color, inverse);
}

/* Wrong on purpose (the negative check): every character one cell too far right. */
void w2c_drawRomStringShifted(W2cVga *vga, const uint8_t *adapter, const uint8_t *romFont, const uint8_t *restore,
                              int16_t column, int16_t row, const char *text, int16_t color, int16_t inverse)
{
    w2c_drawRomString(vga, adapter, romFont, restore, (int16_t)(column + 1), row, text, color, inverse);
}

/* 1.02 1ec0:0046: moves the mouse cursor (INT 33h AX=4). */
void w2c_setMousePosition(W2cInput *input, int16_t x, int16_t y)
{
    uint16_t regs[4] = {4, 0, (uint16_t)x, (uint16_t)y};
    w2c_mouseInt(input, regs);
}

/* 1.02 1ec0:0067: the mouse's horizontal (AX=7) then vertical (AX=8) range. */
void w2c_setMouseRange(W2cInput *input, int16_t left, int16_t top, int16_t right, int16_t bottom)
{
    uint16_t horizontal[4] = {7, 0, (uint16_t)left, (uint16_t)right};
    uint16_t vertical[4] = {8, 0, (uint16_t)top, (uint16_t)bottom};
    w2c_mouseInt(input, horizontal);
    w2c_mouseInt(input, vertical);
}

/* 1.02 1ec0:0082: shows (AX=1) the mouse cursor when show is non-zero, else hides it (AX=2). */
void w2c_showMouseCursor(W2cInput *input, int16_t show)
{
    uint16_t regs[4] = {show ? 1 : 2, 0, 0, 0};
    w2c_mouseInt(input, regs);
}

/* 1.02 1ec0:0056: reads the motion counters (INT 33h AX=0Bh) into the words at ds:0x3564/0x3566; returns 0. */
uint16_t w2c_readMouseMotion(W2cInput *input, uint8_t *motion)
{
    uint16_t regs[4] = {0x0b, 0, 0, 0};
    w2c_mouseInt(input, regs);
    put16(motion, 0, regs[2]);
    put16(motion, 2, regs[3]);
    return 0;
}

/* 1.02 22bf:0944: the mouse buttons (bits 0-2) when the mouse is present (word at ds:0x3574), else 0. */
uint16_t w2c_mouseButtons(W2cInput *input, const uint8_t *present, const uint8_t *shift, uint8_t *position)
{
    if (word16(present, 0) == 0)
        return 0;
    return w2c_readMouseState(input, shift, position) & 7;
}
