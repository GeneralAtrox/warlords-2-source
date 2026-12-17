#ifndef WARLORDS2_DELUXE_DLANE13_VICTORY_H
#define WARLORDS2_DELUXE_DLANE13_VICTORY_H

#include "dlane13.h"
#include "victory.h"

/* The live conquest state (W2DVictory) bound to the DOS globals: game state 3ba8, the unit records behind the far
   pointer at ds:0x2406 and the two flag bytes at ds:0x783f (show_ui, network). */
typedef struct {
    W2DVictory v;
    W2DAssaultState game;
    W2DArmyMap map;
    W2DCity movement[L13_CITY_LIMIT];
    W2DCityRecord scratch[L13_CITY_LIMIT];
    int16_t levels[8], costs[29];
    uint8_t *state, *text, *work, *panel;
    const uint8_t *menu, *event;
    int16_t side, commanded, kept;
    uint8_t enabled;
} L13Victory;

W2DVictory *w2d_l13_victory(L13Victory *c, uint8_t *state, const uint8_t *records, const uint8_t *flags);
void w2d_l13_victoryBack(const L13Victory *c);

/* dlane13_victory.c */
int16_t w2d_findSackAmountBlocks(int16_t city, uint8_t *state, const uint8_t *records);
int16_t w2d_findPillageAmountBlocks(int16_t city, uint8_t *state, const uint8_t *records);
void w2d_pillageProductionBlocks(int16_t city, uint8_t *state, const uint8_t *records, uint8_t *loss);
void w2d_sackProductionBlocks(int16_t city, uint8_t *state, const uint8_t *records, uint8_t *loss);
void w2d_msgSackBlocks(int16_t side, int16_t city, int16_t penalty, uint8_t *state, const uint8_t *records,
                       uint8_t *loss, const uint8_t *flags);
void w2d_msgPillageBlocks(int16_t side, int16_t city, int16_t penalty, uint8_t *state, const uint8_t *records,
                          uint8_t *loss, const uint8_t *flags);
void w2d_msgRazeBlocks(int16_t side, int16_t city, int16_t penalty, uint8_t *state, uint8_t *tiles,
                       const uint8_t *flags);

/* dlane13_conquest.c: menu is ds:0x23f2 (city word, active byte at +2, the razed message format at +4), flags
   ds:0x783f, panel ds:0xf10 (mode, action, -, city, x, y, selected slot words), windows ds:0x37e2, text and work the
   message buffer and the order's six bytes the original builds on its stack (left zero). */
void w2d_victoryLegalBlocks(const uint8_t *menu, uint8_t *state, const uint8_t *records);
void w2d_openOccupiedProductionBlocks(const uint8_t *menu, uint8_t *state, uint8_t *panel, const uint8_t *windows);
void w2d_chooseOccupyBlocks(uint8_t *menu, uint8_t *state, uint8_t *panel, const uint8_t *windows);
void w2d_choosePillageBlocks(uint8_t *menu, uint8_t *state, const uint8_t *flags, uint32_t *seed, uint8_t *work);
void w2d_chooseSackBlocks(uint8_t *menu, uint8_t *state, const uint8_t *flags, uint32_t *seed, uint8_t *work);
void w2d_chooseRazeBlocks(uint8_t *menu, uint8_t *state, const uint8_t *flags, uint32_t *seed, uint8_t *work,
                          uint8_t *text);
int16_t w2d_victoryEventBlocks(const uint8_t *event, uint8_t *menu, uint8_t *state, const uint8_t *records,
                               const uint8_t *flags, uint8_t *panel, const uint8_t *windows,
                               const uint8_t *selected, uint32_t *seed, uint8_t *work, uint8_t *text);

#endif
