#include "dlane12_d.h"

#include <string.h>

#include "scenario_world.h"

/* 90f2:03c5: state is the game-state segment (3ba8), tiles segment 2dc1 from offset 0, records the 29 army type
   records the far pointer at ds:0x2406 holds (9d28:15c0 looks a type up by the record's first word), and seed the
   scenario dice state. The original returns nothing; the live function's 0 (no cities, more than 100, or a
   production type outside 0-28 other than -1) is outside what the spec generates. */
void w2d_setupScenarioCitiesBlocks(uint8_t *state, uint8_t *tiles, const uint8_t *records, uint32_t *seed)
{
    W2DScenario scenario;
    memset(&scenario, 0, sizeof(scenario));
    scenario.state = state;
    scenario.tiles = tiles;
    memcpy(scenario.units, records, sizeof(scenario.units));
    (void)w2d_setupScenarioCities(&scenario, seed);
}
