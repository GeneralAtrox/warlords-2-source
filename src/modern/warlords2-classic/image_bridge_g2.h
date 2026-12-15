#ifndef WARLORDS2_CLASSIC_IMAGE_BRIDGE_G2_H
#define WARLORDS2_CLASSIC_IMAGE_BRIDGE_G2_H

#include "image_bridge.h"

/* Comparison library only. More record layouts for twins that call the live
 * hero-item, group and site code; no game rule lives here.
 *
 *   carried list: count word ds:0x482e, name slots ds:0x483c (30 of 32 bytes),
 *   item id words ds:0x4bfc (30). The live listing fills them as 796c:03d9. */
enum { W2C_G2_CARRIED = 30, W2C_G2_NAME = 32, W2C_G2_ITEM_BASE = 9 };

void w2c_g2CarriedIn(W2cBridge *b, const uint8_t *count, const uint8_t *ids, const uint8_t *names);
void w2c_g2CarriedOut(const W2cBridge *b, uint8_t *count, uint8_t *ids, uint8_t *names);
/* The item block at 3c04:0xce0 holds the 22 records nine bytes in. */
void w2c_g2ItemsIn(W2cBridge *b, const uint8_t *block);
void w2c_g2ItemsOut(const W2cBridge *b, uint8_t *block);

/* Map words of the first rows rows (112 words a row), both ways. */
void w2c_g2TilesIn(W2cBridge *b, const uint8_t *map, int rows);
void w2c_g2TilesOut(const W2cBridge *b, uint8_t *map, int rows);
/* The far-pointer list at ds:0x5e1e that armies_at_tile fills (offset word, segment word, eight cells),
   from the slots the live w2c_armiesAtTile left in world.tile_armies. */
void w2c_g2ArmyListOut(const W2cBridge *b, uint8_t *list, uint16_t segment);
/* The offset a live army has in the DOS armies segment (2e1d:0x8880 + 22 * index). */
uint16_t w2c_g2ArmyOffset(const W2cBridge *b, const W2cSelectedArmy *army);

#endif
