#ifndef WARLORDS2_DELUXE_DLANE23_E_H
#define WARLORDS2_DELUXE_DLANE23_E_H

#include <stdint.h>

#include "dlane23_e_calls.h"

/* Segment 9bca of Warlords II Deluxe 2.2.4: choosing the scenario's art sets after a load, resetting the picture
   cache for a screen mode, and the two picture-to-picture copies with no load checks. Every frame argument is the
   original's locals (bp-N..bp-1), so the traced callees read and write the same bytes on both sides. */

#define L23E_DATA(offset) ((uint32_t)0x4573u << 16 | (uint16_t)(offset))

static inline int16_t l23e_rd16(const uint8_t *p, int at)
{
    return (int16_t)(p[at] | p[at + 1] << 8);
}

static inline void l23e_wr16(uint8_t *p, int at, int16_t v)
{
    p[at] = (uint8_t)v;
    p[at + 1] = (uint8_t)((uint16_t)v >> 8);
}

static inline void l23e_wr32(uint8_t *p, int at, uint32_t v)
{
    l23e_wr16(p, at, (int16_t)(uint16_t)v);
    l23e_wr16(p, at + 2, (int16_t)(uint16_t)(v >> 16));
}

/* 2.2.4 9bca:0000 */
void w2d_reloadBasePictures(const int16_t *mode, int16_t *current, uint8_t *frame);
/* 2.2.4 9bca:009c */
void w2d_assignScenarioArtSets(const uint8_t *scenario, uint8_t *sets, int16_t *group, uint8_t *art,
                               uint8_t *path, uint8_t *text, uint8_t *frame);
/* 2.2.4 9bca:09a5 */
int16_t w2d_copyPictureRect(int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dst, int16_t dx,
                            int16_t dy, uint8_t *frame);
/* 2.2.4 9bca:0a38 */
int16_t w2d_transPictureRect(int16_t src, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t dst, int16_t dx,
                             int16_t dy, uint8_t *frame);

#endif
