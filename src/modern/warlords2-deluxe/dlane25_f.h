#ifndef WARLORDS2_DELUXE_DLANE25_F_H
#define WARLORDS2_DELUXE_DLANE25_F_H

#include <stdint.h>

#include "dlane25_f_calls.h"

/* Lane 25 group f (research/check-specs-deluxe-lane25f.tsv): the message, question and text-entry dialogs of
   Deluxe 2.2.4 segment bec9 with their five handlers, and the text stream of segment bf0b. Each routine takes the
   original's globals as blocks in the original byte layout; the original callees are bound through
   dlane25_f_calls.c. Dialog globals: ds:0x33ba the dialog has answer buttons, ds:0x33bb the far pointer to the
   edit buffer, ds:0x33bf the second button is shown, ds:0xa5c4 the dialog's help topic, ds:0xa5c6 any key or
   click answers 1, ds:0xa81a the text the edit field returns. Text texts are far pointers passed through. */

#define L25F_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L25F_DATA(offset) L25F_FAR(0x4573, offset)
#define L25F_STUB(offset) L25F_FAR(0x4568, offset)

static __inline int16_t l25f_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static __inline void l25f_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

static __inline uint32_t l25f_rd32(const uint8_t *block, unsigned at)
{
    return (uint16_t)l25f_rd16(block, at) | (uint32_t)(uint16_t)l25f_rd16(block, at + 2) << 16;
}

static __inline void l25f_wr32(uint8_t *block, unsigned at, uint32_t value)
{
    l25f_wr16(block, at, (int16_t)(uint16_t)value);
    l25f_wr16(block, at + 2, (int16_t)(uint16_t)(value >> 16));
}

/* The text stream record (0x165 bytes). */
enum {
    L25F_MODE = 0, L25F_KIND = 1, L25F_NAME = 2, L25F_SOURCE = 0x52, L25F_HANDLE = 0xa2, L25F_STREAM = 0xa4,
    L25F_LENGTH = 0x102, L25F_RECT = 0x104, L25F_LEFT = 0x10c, L25F_RIGHT = 0x10e, L25F_MARK = 0x110,
    L25F_ROW = 0x114, L25F_STYLE = 0x116, L25F_FONT = 0x117, L25F_COLUMN = 0x119, L25F_WORD = 0x139,
    L25F_INK = 0x13a, L25F_LINE = 0x142, L25F_COUNT = 0x143, L25F_BUFFER = 0x145, L25F_NUMBER = 0x155,
    L25F_SCROLL = 0x157, L25F_TOP = 0x159, L25F_FONT2 = 0x15b, L25F_INK2 = 0x15d
};

/* dlane25_f_message.c */
void w2d_showMessageBox(uint32_t first, uint32_t second, uint8_t *buttons, uint8_t *modal, int16_t *topic);
void w2d_showWaitMessage(uint32_t first, uint32_t second, uint8_t *buttons, uint8_t *modal, int16_t *topic);
int16_t w2d_askYesNo(uint32_t line1, uint32_t line2, uint32_t line3, uint32_t line4, uint32_t line5,
    uint8_t *buttons, uint8_t *modal, int16_t *topic, uint8_t *second);
int16_t w2d_askTextEntry(uint32_t line1, uint32_t line2, uint32_t line3, uint8_t *text, int16_t cancel,
    int16_t limit, uint8_t *buttons, uint8_t *modal, int16_t *topic, uint8_t *second, uint8_t *edit);

/* dlane25_f_handlers.c */
void w2d_messageBoxLegal(const uint8_t *buttons, const uint8_t *second);
int16_t w2d_messageBoxEvent(const uint8_t *event, const uint8_t *modal, uint8_t *edit, const uint8_t *entered);
void w2d_messageBoxCursor(void);
void w2d_messageBoxPrePost(int16_t phase, const int16_t *topic);
void w2d_messageBoxDraw(void);

/* dlane25_f_stream.c */
uint32_t w2d_openTextStream(uint8_t *box, uint32_t box_far, int16_t mode, const uint8_t *source,
    uint32_t source_far, const uint8_t *member, int16_t handle, int16_t stream, int16_t kind, int16_t font,
    int16_t ink, int16_t paper, int16_t shade, int16_t extra, int16_t alloc, const int16_t *rect,
    int16_t *counter, uint8_t *frame);
void w2d_closeTextStream(const uint8_t *box, uint8_t *frame);

/* dlane25_f_place.c */
void w2d_placeTextStream(uint8_t *box, int16_t x, int16_t y, int16_t width, int16_t height, int16_t *rect);
void w2d_rewindTextStream(uint8_t *box);
void w2d_homeTextStream(uint8_t *box);
int16_t w2d_textStreamRow(const uint8_t *box);

#endif
