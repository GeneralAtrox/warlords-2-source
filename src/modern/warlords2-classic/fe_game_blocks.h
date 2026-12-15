#ifndef WARLORDS2_CLASSIC_FE_GAME_BLOCKS_H
#define WARLORDS2_CLASSIC_FE_GAME_BLOCKS_H
#include <stdint.h>

/* The game screen's button and menu rules (8065:0418, 8065:0174, 8065:0519) in block form for dos_check. The
 * original UI element routines (18a9:066e, 03b3, 05f0), menu routines (2372:0eab, 0ef8), 8c07:09e7 and 545c:00aa
 * run as original callees. Blocks, in order: the UI list far pointer at ds:0x4c40, its header, the border word at
 * ds:0x166a and the 0x21-byte elements; the menu bar far pointer at ds:0x6f28, its header, menus and commands, the
 * four shortcut ids at ds:0x3fa2; the selected-army far pointer at ds:0x5e62, the move words at ds:0x2ea6,
 * 3c04:0x0.., the army records (armies[1..count] from 2e1d:0x8880 + 0x16 * n), the map tiles, the overlay map, the
 * stack count (ds:0x30f6) and flags (ds:0x6842), cities owned (ds:0x5dea), the saved game and map flags (ds:0x4712,
 * 0x4672) and the view point (ds:0x3250). */
void w2c_gameButtonsOffBlock(uint8_t *uiPtr, uint8_t *uiHead, uint8_t *border, uint8_t *elems);

#define W2C_GAME_BLOCKS                                                                                           \
    uint8_t *uiPtr, uint8_t *uiHead, uint8_t *border, uint8_t *elems, uint8_t *menuPtr, uint8_t *menuHead,         \
        uint8_t *menus, uint8_t *cmds, uint8_t *shortcuts, uint8_t *selPtr, uint8_t *moves, uint8_t *sc,           \
        uint8_t *armies, uint8_t *tiles, uint8_t *overlay, uint8_t *stackCount, uint8_t *included,                 \
        uint8_t *cities, uint8_t *saved, uint8_t *maps, uint8_t *viewport
void w2c_gameButtonLooksBlock(W2C_GAME_BLOCKS);
void w2c_gameMenuEnablesBlock(W2C_GAME_BLOCKS);

#endif
