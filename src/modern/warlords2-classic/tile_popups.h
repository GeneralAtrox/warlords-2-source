#ifndef WARLORDS2_CLASSIC_TILE_POPUPS_H
#define WARLORDS2_CLASSIC_TILE_POPUPS_H

#include <stdint.h>

/* The popups that tell what stands on a square (740d, WARLORD2.EXE 1.02). popup is ds:0x4488, layout ds:0x1030. */

/* 740d:0c73: A city: its name, its owner's shields, income and defence, or that it is razed; and a standard that is
 * planted there. */
void w2c_drawCityTilePopup(int16_t city, const uint8_t *popup, const uint8_t *layout, const uint8_t *scenario,
    const uint8_t *map, uint8_t *work);
/* 740d:0fd7: A temple, or a ruin that is or is not explored yet. */
void w2c_drawSiteTilePopup(int16_t site, const uint8_t *popup, const uint8_t *scenario, const uint8_t *map);
/* 740d:10e1: A heading and a line. */
void w2c_drawTwoLineInfoPopup(uint32_t heading, uint32_t line, const uint8_t *popup);
/* 740d:1158: The same popup, for other callers. */
void w2c_drawTwoLineCenteredPopup(uint32_t heading, uint32_t line, const uint8_t *popup);
/* 740d:0bad: The armies on a square side by side, the strongest first. */
void w2c_openTileStackPopup(int16_t x, int16_t y, const uint8_t *popup, const uint8_t *group,
    const uint8_t *armies, uint8_t *work);

#endif
