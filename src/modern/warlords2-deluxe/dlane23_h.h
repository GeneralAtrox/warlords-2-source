#ifndef WARLORDS2_DELUXE_DLANE23_H_H
#define WARLORDS2_DELUXE_DLANE23_H_H

#include <stdint.h>

#include "dlane23_h_calls.h"

/* Lane 23 group h (research/check-specs-deluxe-lane23h.tsv): Warlords II Deluxe 2.2.4 segments a95a, the progress
   dialog (dialog 0x25) shown while a random map is made or a game loads, and ade8, the signposts: the file
   CURRENT.SGN and the signpost dialog (0x18). Each routine takes the original's globals as blocks in the original
   byte layout; the original callees are bound through dlane23_h_calls.c. A routine whose original keeps a path or a
   file record in its own stack frame takes that frame (bp-N..bp-1) as the block `frame`. */

#define L23H_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L23H_DATA(offset) L23H_FAR(0x4573, offset)

/* CURRENT.SGN: a count word, then records of two words (x, y) and two 50-byte lines. */
enum { L23H_POST_X = 0, L23H_POST_Y = 2, L23H_POST_LINE1 = 4, L23H_POST_LINE2 = 0x36, L23H_POST_SIZE = 0x68 };
enum { L23H_OPEN_READ = 0x8001 };

static __inline int16_t l23h_rd16(const uint8_t *block, unsigned at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

/* A far pointer cell's four bytes as one value (offset low, segment high). */
static __inline uint32_t l23h_far(const uint8_t *cell)
{
    return (uint32_t)(uint16_t)l23h_rd16(cell, 0) | (uint32_t)(uint16_t)l23h_rd16(cell, 2) << 16;
}

static __inline void l23h_wr16(uint8_t *block, unsigned at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

/* dlane23_h_progress.c */
void w2d_openProgressDialog(const int16_t *dialogs, uint8_t *shared, const int16_t *texts);
void w2d_closeProgressDialog(const uint8_t *shared);
void w2d_showProgress(int16_t percent);
void w2d_setProgressTexts(uint32_t title, uint32_t first, uint32_t second, uint32_t third, uint32_t fourth,
    uint32_t tail, uint32_t end);
void w2d_progressLegal(void);
int16_t w2d_progressEvent(const int16_t *event);
void w2d_progressCursor(void);
void w2d_progressPrePost(int16_t phase);
void w2d_progressDraw(void);

/* dlane23_h_signpost.c */
void w2d_readSignpostText(int16_t x, int16_t y, uint8_t *line1, uint8_t *line2, uint8_t *frame);
void w2d_writeSignpostText(int16_t x, int16_t y, const uint8_t *line1, const uint8_t *line2, uint8_t *frame);
void w2d_copyScenarioSignposts(const uint8_t *scenario, uint8_t *frame);
void w2d_openSignpostDialog(const uint8_t *selected, const uint8_t *armies, const uint8_t *tiles,
    const uint8_t *classes, const uint8_t *frame, uint8_t **handle, uint8_t *signs);
void w2d_setSignpostDialogText(const uint8_t *posts, const uint8_t *signs, uint8_t *text);

#endif
