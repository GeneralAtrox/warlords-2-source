#include "pilot_db.h"

#include <string.h>

#include "assault.h"
#include "computer_assault.h"
#include "map_display.h"
#include "palette_cycle.h"
#include "production.h"
#include "scenario_garrison.h"
#include "strategy.h"
#include "victory.h"

enum { CYCLE_BYTES = 481, DISPLAY_BYTES = 669, ARMY_BYTES = 22, CITY_RECORD = 65 };

static int16_t rw(const uint8_t *block)
{
    return (int16_t)(block[0] | block[1] << 8);
}

static void put_word(uint8_t *block, int16_t value)
{
    block[0] = (uint8_t)value;
    block[1] = (uint8_t)((uint16_t)value >> 8);
}

static void load_cycles(W2DPaletteCycles *c, const uint8_t *block)
{
    memset(c, 0, sizeof *c);
    memcpy(c, block, CYCLE_BYTES);
}

/* 2.2.4 253f:0a00 (2.2.6 23e2:09fe): takes the first free of the eight 60-byte cycle records at ds:0x35d2, sets
   it up for one colour and copies count RGB triples from the far pointer. */
void w2d_xAddSingleColorCycleBlocks(uint8_t *cycles, int16_t color, int8_t delay, int16_t count,
                                    const uint8_t *sequence)
{
    W2DPaletteCycles c;
    load_cycles(&c, cycles);
    w2d_xAddSingleColorCycle(&c, color, delay, count, sequence);
    memcpy(cycles, &c, CYCLE_BYTES);
}

/* 2.2.4 253f:0b3e (2.2.6 23e2:0b3c). */
void w2d_xStopAllColorCycleBlocks(uint8_t *cycles)
{
    W2DPaletteCycles c;
    load_cycles(&c, cycles);
    w2d_xStopAllColorCycle(&c);
    memcpy(cycles, &c, CYCLE_BYTES);
}

/* 2.2.4 91a2:1fa3 (2.2.6 91cd:1fa3): rows is the three-word table at ds:0x8d78 (nine words), tracked the three words at ds:0x22d6
   that keep each registered row's first word. */
void w2d_startMapColorCyclesBlocks(uint8_t *cycles, const uint8_t *rows, uint8_t *tracked)
{
    W2DPaletteCycles c;
    int16_t table[3][3];
    load_cycles(&c, cycles);
    for (int i = 0; i < 3; ++i) {
        c.map_first[i] = rw(tracked + 2 * i);
        for (int j = 0; j < 3; ++j)
            table[i][j] = rw(rows + 2 * (3 * i + j));
    }
    w2d_startMapColorCycles(&c, table);
    memcpy(cycles, &c, CYCLE_BYTES);
    for (int i = 0; i < 3; ++i)
        put_word(tracked + 2 * i, c.map_first[i]);
}

/* 2.2.4 bb3d:1e94 (2.2.6 bb69:1e94): fog is the 81-byte cache at ds:0x9cd5. */
void w2d_clearFogTilesBlocks(uint8_t *fog)
{
    W2DMapViewport view;
    memset(&view, 0, sizeof view);
    memcpy(view.fog, fog, sizeof view.fog);
    w2d_clearFogTiles(&view);
    memcpy(fog, view.fog, sizeof view.fog);
}

/* 2.2.4 bb3d:22ac (2.2.6 bb69:22ac): the original works on the display buffers at ds:0x9d26 (current) and ds:0x9fc3
   (the remembered one; its layers byte, +0x295, is the flag ds:0xa258); W2DMapDisplay is the same 669 bytes. */
void w2d_skipUnchangedMapSquaresBlocks(uint8_t *current, const uint8_t *previous)
{
    W2DMapDisplay now, before;
    memcpy(&now, current, DISPLAY_BYTES);
    memcpy(&before, previous, DISPLAY_BYTES);
    w2d_skipUnchangedMapSquares(&now, &before);
    memcpy(current, &now, DISPLAY_BYTES);
}

static void load_bounds(W2DMapViewport *view, const uint8_t *bounds)
{
    /* Game state 4a4b: low y at 0x175, low x at 0x177, high y at 0x179, high x at 0x17b. */
    view->bounds.low.y = rw(bounds);
    view->bounds.low.x = rw(bounds + 2);
    view->bounds.high.y = rw(bounds + 4);
    view->bounds.high.x = rw(bounds + 6);
}

/* 2.2.4 bb3d:2ec2 (2.2.6 bb69:2ec2): hidden is the word at 3ba8:0x124, bounds the four words from 3ba8:0x175,
   roads (segment 297d, 112 bytes a row) and tiles (2dc1, 224 a row) the map segments, fog the hidden count and
   9 by 9 cache at ds:0x9cd4 (2.2.6 ds:0x9d62), flag_a and flag_b the bytes ds:0x2f6e and ds:0xae (2.2.6
   ds:0x2ffe, ds:0xaf) that choose the fog's visibility bit. */
void w2d_constructTerrainDataBlocks(uint8_t *display, const uint8_t *hidden, const uint8_t *bounds,
                                    const uint8_t *roads, const uint8_t *tiles, uint8_t *fog,
                                    const uint8_t *flag_a, const uint8_t *flag_b)
{
    W2DMapViewport view;
    W2DMapDisplay shown;
    memset(&view, 0, sizeof view);
    load_bounds(&view, bounds);
    view.tiles = tiles;
    view.roads = roads;
    view.hidden_map = rw(hidden) != 0;
    view.visibility_bit = (*flag_a || *flag_b) ? 0x80 : 0x20;
    view.hidden_count = fog[0];
    memcpy(view.fog, fog + 1, sizeof view.fog);
    memcpy(&shown, display, DISPLAY_BYTES);
    w2d_constructTerrainData(&view, &shown);
    memcpy(display, &shown, DISPLAY_BYTES);
    fog[0] = view.hidden_count;
    memcpy(fog + 1, view.fog, sizeof view.fog);
}

/* 2.2.4 bb3d:3632 (2.2.6 bb69:3632): flag is the route-display byte ds:0x783f, leader the far pointer ds:0x804c
   to the selected army's 22-byte record, steps the words ds:0x3335 (route length), 0x3337 (first step) and
   0x3339 (steps already affordable), route the words from ds:0xa260 (the end, then x and y of each step) and
   pictures the hero-picture words at 3ba8:0x593. (2.2.6 ds addresses are these plus 0x90.) */
void w2d_constructRouteDisplayDataBlocks(uint8_t *display, const uint8_t *bounds, const uint8_t *flag,
                                         const uint8_t *leader, const uint8_t *steps, const uint8_t *route,
                                         const uint8_t *pictures)
{
    static uint8_t state[0x800];
    static W2DArmyMap map;
    W2DMapViewport view;
    W2DMapContents world;
    W2DMapDisplay shown;
    W2DArmy selected;
    memset(&view, 0, sizeof view);
    memset(&map, 0, sizeof map);
    load_bounds(&view, bounds);
    memcpy(state + 0x593, pictures, 2 * 80);
    memcpy(&selected, leader, ARMY_BYTES);
    map.selected = &selected;
    map.route.length = rw(steps);
    map.route.index = rw(steps + 2);
    map.route.end.x = rw(route);
    map.route.end.y = rw(route + 2);
    for (int i = 0; i < 40 && i < W2D_PATH_LENGTH; ++i) {
        map.route.points[i].x = rw(route + 4 + 4 * i);
        map.route.points[i].y = rw(route + 6 + 4 * i);
    }
    world.state = state;
    world.map = &map;
    world.affordable = rw(steps + 4);
    world.show_route = *flag != 0;
    memcpy(&shown, display, DISPLAY_BYTES);
    w2d_constructRouteDisplayData(&view, &world, &shown);
    memcpy(display, &shown, DISPLAY_BYTES);
}

/* 2.2.4 98d6:2354 (2.2.6 9901:2354): fills the 16-byte move record from the selected army's record (leader, ds:0x804c: position
   words at +0 and +2, order words at +0x12 and +0x14) and the two mode words at ds:0x7fe4; path is the far
   pointer at +0xc. */
void w2d_setMoveDataBlocks(uint8_t *move, uint32_t path, const uint8_t *leader, const uint8_t *modes)
{
    W2DMoveData data;
    W2DPoint position = {rw(leader), rw(leader + 2)}, order = {rw(leader + 0x12), rw(leader + 0x14)};
    w2d_setMoveData(&data, position, order, rw(modes), rw(modes + 2), NULL);
    put_word(move, data.from.x);
    put_word(move + 2, data.from.y);
    put_word(move + 4, data.to.x);
    put_word(move + 6, data.to.y);
    put_word(move + 8, data.bonus);
    put_word(move + 10, data.status);
    put_word(move + 12, (int16_t)path);
    put_word(move + 14, (int16_t)(path >> 16));
}

/* 2.2.4 76ab:0518 (2.2.6 76d4:0518): armies is the army table (3c64:0x8880, 1,000 22-byte records, owner at +5), side the word
   4a4b:0x110. The original returns the far pointer to army; its offset is what the caller passes as offset. */
int16_t w2d_prepareNewArmyBlocks(uint8_t *armies, const uint8_t *side, uint8_t *army, int16_t *index,
                                 uint16_t offset)
{
    static W2DProduction production;
    static W2DVictory world;
    static W2DArmyMap map;
    W2DArmy record;
    map.armies = (W2DArmy *)armies; /* the statics stay zero but for the fields set on each call */
    world.map = &map;
    world.side = rw(side);
    production.world = &world;
    production.capacity = 1000;
    memcpy(&record, army, ARMY_BYTES);
    int16_t found = w2d_prepareNewArmy(&production, &record, index);
    memcpy(army, &record, ARMY_BYTES);
    return found ? (int16_t)offset : 0;
}

/* 2.2.4 82d9:067c (2.2.6 8304:067c): cities is the city table (4ba8:0x157d, 65 bytes a record), side the word 4ba8:0x110,
   advantages the eight words from 4ba8:0xf0 and traits the six-byte unit records at ds:0x8160 (2.2.6 0x81f0). */
uint8_t w2d_chooseGarrisonProductionBlocks(uint8_t *cities, int16_t city, int16_t mode, const uint8_t *side,
                                           const uint8_t *advantages, const uint8_t *traits)
{
    W2DCityRecord *record = (W2DCityRecord *)(cities + CITY_RECORD * city);
    int advantage = rw(advantages + 2 * rw(side));
    return (uint8_t)w2d_chooseGarrisonProduction(record, mode, (const uint8_t (*)[6])traits, advantage);
}

/* 2.2.4 7582:0e22 (2.2.6 75ab:0e22): plan is the 1,068-byte record the far pointer at ds:0xb22 holds. */
void w2d_setComputerDifficultyBlocks(uint8_t *plan, int16_t level, uint32_t *seed)
{
    w2d_setComputerDifficulty((W2DComputerPlan *)plan, level, seed);
}

/* 2.2.4 7582:0919 (2.2.6 75ab:0919): state is the game-state segment 4ba8. */
void w2d_resetComputerPlanBlocks(uint8_t *plan, const uint8_t *state, int16_t side, uint32_t *seed)
{
    w2d_resetComputerPlan((W2DComputerPlan *)plan, state, side, seed);
}

/* 2.2.4 71cd:0709 (2.2.6 71f6:0709): the plan's city indices are taken as they are, so the checker keeps them below 100. */
void w2d_cancelAssaultPlanBlocks(uint8_t *plan, int16_t slot)
{
    cancel_assault_plan((W2DComputerPlan *)plan, slot, 100);
}
