#ifndef WARLORDS2_CLASSIC_ARMY_STACK_DIALOGS_H
#define WARLORDS2_CLASSIC_ARMY_STACK_DIALOGS_H

#include <stdint.h>

#include "game_logic.h"

/* Lane 3 army and stack dialogs (WARLORD2.EXE 1.02 overlay 89e0), shared by WAR2 and
 * the comparison library. The group toggles of the stack dialog (89e0:157d, 166f, 16c5,
 * 1704) already have their live behaviour in groups.c (w2c_toggleGroupArmy and its
 * neighbours); they are wrapped there, not written again here. */

/* 89e0:1425: the stack dialog's looks for `count` armies (DS 0x30f6): Info and OK
 * normal, Group and Ungroup (0x14f, 0x14e) greyed below two armies, each army's two
 * buttons (0x150 + i, 0x158 + i) normal for the armies shown and greyed for the rest
 * of the eight rows. */
void w2c_setStackGroupDialogLooks(int16_t count, const W2cButtonOps *buttons);

/* 6c1b:0c27 and 0cad over the 22 item records at 3c04:0xcfd (hero_inspect_items.c):
 * what army index `army` holds, counting kind 8 once and adding kind 2's amounts,
 * and the amounts of its kind 1 items. */
enum { W2C_ITEMS = 22, W2C_ITEM_SIZE = 29 };
int16_t w2c_countHeroCarriedItems(const uint8_t *items, int16_t army);
int16_t w2c_countTileGroundItems(const uint8_t *items, int16_t army);

/* 828e:06fd (strategic_overlays.c): the index of the site nearest (x, y) among
 * those the side knows, -1 when none is nearer than 1000. With the hidden map on
 * (3c04:0x124) and seen_only set, a site whose square the side has not seen
 * (8611:15ff mode 1) is passed over. */
typedef struct {
    void *context;
    int16_t (*distance)(void *context, int16_t x1, int16_t y1, int16_t x2, int16_t y2); /* 1a8b:0acc */
    int16_t (*visible)(void *context, int16_t mode, int16_t x, int16_t y);             /* 8611:15ff */
} W2cSiteOps;
typedef struct {
    const uint8_t *sites; /* the 31-byte records at 3c04:0x811 */
    int16_t count, side, hidden_map; /* 3c04:0x80f, 0x110, 0x124 */
    const W2cSiteOps *ops;
} W2cSiteSearch;
int16_t w2c_getNearestSiteAt(const W2cSiteSearch *search, int16_t x, int16_t y, int16_t seen_only);

/* 740d:1486 (army_popup.c): the popup rectangle (left, top, width, height). */
void w2c_clampPopupCoordsToMapView(int16_t rect[4], int16_t x, int16_t y);

#endif
