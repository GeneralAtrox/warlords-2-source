#ifndef WARLORDS2_DELUXE_DLANE20_F_H
#define WARLORDS2_DELUXE_DLANE20_F_H

#include <stdint.h>

#include "dlane20_f_calls.h"

/* Lane 20 group f (research/check-specs-deluxe-lane20f.tsv): the sage dialog of overlay segment a979, Deluxe
   2.2.4 (dialog 0x14; W3 0.10b Thesage.cpp). Each routine takes the original's globals as blocks in the original
   byte layout; the original callees are bound through dlane20_f_calls.c. game is the game-state segment 3ba8
   (side 0x110, hidden-map option 0x124, site count 0x80f, 31-byte site records from 0x811, 29-byte items from
   0xce9), map the tile segment 2dc1 (0xe0 bytes a row), point the sage's square (ds:0x98bc y, ds:0x98be x),
   count, list and names the sage's list (ds:0x87c4, 0x8b92 words, 0x87d2 32-byte names), labels "Gold" and
   "Allies" (ds:0x284c, 0x2851), lines the text line count ds:0x98ba, strings the text handle ds:0x00af,
   selected the selected army's square (far pointer ds:0x8048), text ds:0x999e, frame the original's 128-byte
   stack buffer, event the dialog event (word 0 its type, 1 its message, 3-4 a long, 7-8 x, y). */

/* dlane20_f_sage.c */
void w2d_revealSageTreasure(int16_t choice, const int16_t *count, const int16_t *list, const int16_t *point,
    const int16_t *strings, uint8_t *game, const int16_t *selected, uint8_t *text, uint8_t *frame);
void w2d_openSageDialog(int16_t site, const int16_t *strings, int16_t *lines, const int16_t *count,
    const uint8_t *game);
void w2d_addSageLine(uint32_t text, int16_t *lines);
void w2d_findSageList(const uint8_t *game, const uint8_t *map, const int16_t *point, int16_t *count,
    int16_t *list, uint8_t *names, const uint8_t *labels);
void w2d_sageLegal(void);
int16_t w2d_sageEvent(int16_t *event);
void w2d_sageCursor(void);
void w2d_sagePrePost(int16_t phase);
void w2d_sageDraw(void);

#endif
