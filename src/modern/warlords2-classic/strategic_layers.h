#ifndef WARLORDS2_CLASSIC_STRATEGIC_LAYERS_H
#define WARLORDS2_CLASSIC_STRATEGIC_LAYERS_H

#include <stdint.h>

/* What is drawn over the strategic map (834b, WARLORD2.EXE 1.02). An area is in squares of the map, two pixels each;
 * whole is ds:0x2a88, used when no area is given. marks, ds:0x2c2e, are the signs' places in picture 9: nine owners' shields,
 * the vector signs at 0x48, the sides' army dots at 0x90 and their size at 0xb8. Each sign is there for every shift in a byte. */

/* 834b:05e4: The map again, with the ruins and temples the side knows of on it; a frame round the chosen one. */
void w2c_drawStrategicSites(const uint8_t *area, int16_t chosen, const uint8_t *whole, const uint8_t *icons,
    const uint8_t *scenario, const uint8_t *map, const uint8_t *seen, uint8_t *work);
/* 834b:0ed7: Every city that is seen as its owner's shield, a frame round the chosen one. A small area goes to the
 * picture at ds:0x2cea instead, from origin on. */
void w2c_drawStrategicCityOwners(const uint8_t *area, int16_t chosen, const uint8_t *other_side,
    const uint8_t *hiding, const uint8_t *origin, const uint8_t *marks, const uint8_t *scenario,
    const uint8_t *map, const uint8_t *seen, uint8_t *work);
/* 834b:12d3: Every city that is seen as the shield of the owner in owners, -1 for a razed one: the neutral shield,
 * crossed out. The area is not used. */
void w2c_drawStrategicCityOwnersTurn(const uint8_t *owners, const uint8_t *marks, const uint8_t *scenario,
    const uint8_t *seen);
/* 834b:158d: A dot in its side's colour for every square with armies that is seen: of one side, of one type, not the
 * current side's (others), not in cities (outside). Also marks those squares on the map. The area is not
 * used. */
void w2c_drawStrategicArmies(int16_t only_side, int16_t only_type, int16_t others, int16_t outside,
    const uint8_t *marks, const uint8_t *scenario, uint8_t *map, const uint8_t *seen, const uint8_t *armies);

#endif
