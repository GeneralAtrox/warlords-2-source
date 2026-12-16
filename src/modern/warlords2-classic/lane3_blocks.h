#ifndef WARLORDS2_CLASSIC_LANE3_BLOCKS_H
#define WARLORDS2_CLASSIC_LANE3_BLOCKS_H

#include <stdint.h>

/* Block forms of the Lane 3 dialog rules for dos_check (comparison library only). Each
 * takes the original's globals as blocks and calls the live function. The dialog's own
 * drawing (6a89:0e4a, 89e0:1fd2) and the button look routine (18a9:066e) run as
 * original callees. UI blocks, in order: the UI list far pointer at ds:0x4c40, its
 * header, the border word at ds:0x166a and the 0x21-byte elements; `sc` is the
 * scenario segment 3c04 from offset 0 (current side at 0x110, fight orders at 0x60b). */
#define W2C_L3_UI uint8_t *uiPtr, uint8_t *uiHead, uint8_t *border, uint8_t *elems

void w2c_setFightingOrderLooksBlock(W2C_L3_UI, const uint8_t *selected);
void w2c_moveFightingOrderSlotEarlierBlock(W2C_L3_UI, uint8_t *sc, uint8_t *selected);
void w2c_moveFightingOrderSlotLaterBlock(W2C_L3_UI, uint8_t *sc, uint8_t *selected);
void w2c_selectOrSwapFightingOrderSlotBlock(int16_t rank, W2C_L3_UI, uint8_t *sc, uint8_t *selected);
void w2c_resetDefaultFightingOrderBlock(W2C_L3_UI, uint8_t *sc, uint8_t *selected);

void w2c_setStackBonusDialogLooksBlock(W2C_L3_UI, const uint8_t *top);
void w2c_scrollStackBonusLineUpBlock(W2C_L3_UI, uint8_t *top);
void w2c_scrollStackBonusLineDownBlock(W2C_L3_UI, uint8_t *top);
void w2c_scrollStackBonusPageUpBlock(W2C_L3_UI, uint8_t *top);
void w2c_scrollStackBonusPageDownBlock(W2C_L3_UI, uint8_t *top);

void w2c_setStackGroupDialogLooksBlock(W2C_L3_UI, const uint8_t *count);
void w2c_setSignpostDialogLooksBlock(W2C_L3_UI);

/* lane3_blocks_b.c: the map animation, viewport, item, site and popup rules. */
void w2c_resetMapAnimCounterBlock(uint8_t *ticks);
void w2c_startMapCursorAnimBlock(int16_t x, int16_t y, int16_t kind, int16_t frame, uint8_t *anim);
void w2c_clearAmbientMapAnimsBlock(uint8_t *count, uint8_t *tables);
void w2c_registerAmbientMapAnimBlock(int16_t x, int16_t y, int16_t kind, int16_t delay, uint8_t *count,
                                     uint8_t *tables);
int16_t w2c_isTileInTacticalViewportBlock(int16_t x, int16_t y, const uint8_t *view);
void w2c_dirtyAllTacticalSquaresBlock(uint8_t *squares, uint8_t *pictureSquares, uint8_t *redrawAll);
int16_t w2c_countHeroCarriedItemsBlock(const uint8_t *army, const uint8_t *sc, const uint8_t *armies);
int16_t w2c_countTileGroundItemsBlock(const uint8_t *army, const uint8_t *sc, const uint8_t *armies);
int16_t w2c_getNearestSiteAtBlock(int16_t x, int16_t y, int16_t seenOnly, const uint8_t *sc);
void w2c_clampPopupCoordsToMapViewBlock(uint8_t *rect, int16_t x, int16_t y);

#endif
