#include "dlane12_d.h"

#include <string.h>

#include "dlane7_api.h"
#include "orders.h"
#include "production.h"
#include "saved_player.h"
#include "scenario_garrison.h"

/* DOS 2.2.4 segment 2dc1 holds the 112 by 156 tile words, then the 22-byte army records from offset 0x8880. */
enum { ARMY_TABLE = 0x8880 };
typedef char w2d_army_size_check[sizeof(W2DArmy) == 22 ? 1 : -1];

static int16_t word16(const uint8_t *p)
{
    return (int16_t)(p[0] | p[1] << 8);
}

static void put16(uint8_t *p, int16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((uint16_t)value >> 8);
}

/* The original sends each update through w2d_ccUpdateArmy (1762:173b). */
typedef struct {
    const uint8_t *armies;
    uint8_t *work;
} SyncTarget;

static void send_update(void *context, W2DOrderEvent kind, int16_t a, int16_t b, W2DArmy *army)
{
    const SyncTarget *target = (const SyncTarget *)context;
    (void)a;
    (void)b;
    if (kind == W2D_UPDATE_ARMY)
        w2d_ccUpdateArmy(target->armies, (const uint8_t *)army, target->work);
}

/* 6e89:134d: group is the 8 far pointers at ds:0x8028, armies the army table (segment 2dc1 offset 0x8880) and
   work the 0x18-byte message buffer w2d_ccUpdateArmy fills (a stack local in the original). */
void w2d_syncSelectedArmyGroupBlocks(const uint8_t *group, uint8_t *armies, uint8_t *work)
{
    W2DArmyMap map;
    W2DArmyOrders orders;
    SyncTarget target;
    memset(&map, 0, sizeof(map));
    memset(&orders, 0, sizeof(orders));
    for (int i = 0; i < 8; ++i) {
        uint16_t offset = (uint16_t)word16(group + 4 * i), segment = (uint16_t)word16(group + 4 * i + 2);
        map.group[i] = (offset | segment) ? (W2DArmy *)(armies + (uint16_t)(offset - ARMY_TABLE)) : NULL;
    }
    target.armies = armies;
    target.work = work;
    orders.map = &map;
    orders.context = &target;
    orders.event = send_update;
    w2d_syncSelectedArmyGroup(&orders);
}

/* 73a3:0b6e: state is the game-state segment (3ba8), tiles the tile words of segment 2dc1. */
int16_t w2d_findNearestCityInRegionBlocks(uint8_t *state, uint8_t *tiles, int16_t x, int16_t y, int16_t region)
{
    W2DScenario scenario;
    W2DPoint origin;
    memset(&scenario, 0, sizeof(scenario));
    scenario.state = state;
    scenario.tiles = tiles;
    origin.x = x;
    origin.y = y;
    return (int16_t)w2d_findNearestCityInRegion(&scenario, origin, (uint16_t)region);
}

/* The original draws the square with 91a2:33ca (x, y, 0). */
static void draw_square(void *context, W2DPoint at)
{
    (void)context;
    W2D_CALL(w2d_l12_dDrawSquare)(at.x, at.y, 0);
}

/* 76ab:0338: the army count (0x181) and camera (0x175: top, left, bottom, right) are in the game-state segment,
   map is segment 2dc1 from offset 0 (tiles, then the army table), view the word w2d_viewIdentifier returns
   (segment 3e97 offset 0) and windows the open-window count at ds:0x37e2. */
void w2d_installNewArmyBlocks(int16_t index, const uint8_t *record, uint8_t *state, uint8_t *map,
                              const uint8_t *view, const uint8_t *windows)
{
    W2DArmyMap armies = {0};
    W2DAssaultState game = {0};
    W2DVictory world = {0};
    W2DProduction production = {0};
    W2DArmy army;
    memcpy(&army, record, sizeof(army));
    armies.tiles = map;
    armies.armies = (W2DArmy *)(map + ARMY_TABLE);
    armies.army_count = word16(state + 0x181);
    for (int i = 0; i < 4; ++i)
        game.camera[i] = word16(state + 0x175 + 2 * i);
    world.game = &game;
    world.map = &armies;
    world.panel.open_windows = word16(windows);
    production.world = &world;
    production.current_view = word16(view);
    production.draw_square = draw_square;
    w2d_installNewArmy(&production, index, &army);
    put16(state + 0x181, armies.army_count);
}

/* 7d09:0000: records is the 29 62-byte army type records the far pointer at ds:0x2406 holds (9d28:15c0 copies
   the one whose first word is the type), attributes the 29 six-byte rows at ds:0x8160. */
void w2d_buildArmyMovementAttributesBlocks(const uint8_t *records, uint8_t *attributes)
{
    w2d_buildArmyMovementAttributes((const uint8_t(*)[62])records, (uint8_t(*)[6])attributes);
}
