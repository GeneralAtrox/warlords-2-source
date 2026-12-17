#include "dlane11b.h"
#include <string.h>

/* Deluxe 2.2.4 6e89:0a31: following the selected army's route as far as its movement allows. */

enum { L11B_BANK = 0x8880, L11B_RECORD = 22 };

/* Game-state segment 4ba8 (3ba8h at run time). */
enum {
    L11B_MODES = 0xc0, L11B_LEVELS = 0xd0, L11B_SIDE = 0x110, L11B_ARMY_COUNT = 0x181, L11B_PRIORITIES = 0x60b,
    L11B_CLASSES = 0x710, L11B_RUIN_COUNT = 0x80f, L11B_RUINS = 0x811, L11B_RUIN = 31, L11B_RELATIONS = 0x153b
};

/* ds:0x7fd0 onwards: the water-change word, the encounter (y, then x), the group size and the group's points. */
enum { L11B_WATER = 0, L11B_ENCOUNTER_Y = 2, L11B_ENCOUNTER_X = 4, L11B_GROUP_COUNT = 0x18, L11B_GROUP_POINTS = 0x1a };

static L11BRoute route;

static int16_t l11b_count(const uint8_t *state, unsigned at, int16_t most)
{
    int16_t n = (int16_t)l11b_rd16(state + at);
    return n < 0 || n > most ? 0 : n;
}

/* selected and group are the armies behind ds:0x804c and ds:0x8028 (NULL for a 0 entry), mode the group-mode byte
 * ds:0xebe, flags ds:0x783d/0x783e, vars the words from ds:0x7fd0, affordable ds:0x3339 and occupants the eight far
 * pointers at ds:0x8008 that 76ab:0087 fills (zero before the call), as far pointers into the army bank of the tile
 * segment (segment, its run-time value). tiles is that segment (tile rows, bank at +0x8880), state the game-state
 * segment and roads the one-byte-a-tile flags of segment 297d that 6e89:0ec3 reads. */
void w2d_l11b_routeLoad(L11BRoute *r, const L11BRouteBlocks *b)
{
    const uint8_t *state = b->state;
    int16_t ruins = l11b_count(state, L11B_RUIN_COUNT, L11B_RUIN_MAX);
    memset(r, 0, sizeof(*r));
    for (int i = 0; i < 16; ++i)
        r->levels[i] = (int16_t)l11b_rd16(state + L11B_LEVELS + 2 * i);
    for (int i = 0; i < 8; ++i) {
        r->modes[i] = (int16_t)l11b_rd16(state + L11B_MODES + 2 * i);
        r->map.group[i] = (W2DArmy *)b->group[i];
    }
    for (int i = 0; i < ruins; ++i) {
        const uint8_t *record = state + L11B_RUINS + L11B_RUIN * i;
        r->ruins[i].position.x = (int16_t)l11b_rd16(record);
        r->ruins[i].position.y = (int16_t)l11b_rd16(record + 2);
        r->ruins[i].kind = (int8_t)record[24];
    }
    r->finder.table.tile_classes = (const int8_t *)(state + L11B_CLASSES);
    r->finder.world.map_flags = b->roads;
    r->finder.world.side = (int16_t)l11b_rd16(state + L11B_SIDE);
    r->map.finder = &r->finder;
    r->map.tiles = b->tiles;
    r->map.armies = (W2DArmy *)(b->tiles + L11B_BANK);
    r->map.army_count = l11b_count(state, L11B_ARMY_COUNT, L11B_ARMY_MAX);
    r->map.selected = (W2DArmy *)b->selected;
    r->map.ruins = r->ruins;
    r->map.ruin_count = ruins;
    r->map.group_mode = b->mode[0];
    r->map.water_change = (int16_t)l11b_rd16(b->vars + L11B_WATER);
    r->orders.map = &r->map;
    r->orders.player_levels = r->levels;
    r->orders.player_modes = r->modes;
    r->orders.army_priorities = (const int8_t *)(state + L11B_PRIORITIES);
    r->orders.relations = b->state + L11B_RELATIONS;
    r->orders.group_count = (int16_t)l11b_rd16(b->vars + L11B_GROUP_COUNT);
    r->orders.group_points = (int16_t)l11b_rd16(b->vars + L11B_GROUP_POINTS);
    r->orders.affordable = (int16_t)l11b_rd16(b->affordable);
    r->orders.encounter.x = (int16_t)l11b_rd16(b->vars + L11B_ENCOUNTER_X);
    r->orders.encounter.y = (int16_t)l11b_rd16(b->vars + L11B_ENCOUNTER_Y);
    r->orders.announce_all = b->flags[0];
    r->orders.announce_computer = b->flags[1];
    r->orders.missing_ruin_kind = (int8_t)state[L11B_RUINS - L11B_RUIN + 24];
    r->orders.event = w2d_l11b_orderEvent;
}

void w2d_l11b_routeStore(const L11BRoute *r, const L11BRouteBlocks *b)
{
    l11b_wr16(b->vars + L11B_WATER, (uint16_t)r->map.water_change);
    l11b_wr16(b->vars + L11B_ENCOUNTER_X, (uint16_t)r->orders.encounter.x);
    l11b_wr16(b->vars + L11B_ENCOUNTER_Y, (uint16_t)r->orders.encounter.y);
    l11b_wr16(b->vars + L11B_GROUP_POINTS, (uint16_t)r->orders.group_points);
    l11b_wr16(b->affordable, (uint16_t)r->orders.affordable);
    for (int i = 0; i < 8; ++i) {
        const W2DArmy *army = r->orders.occupants[i];
        uint16_t off = army ? (uint16_t)(L11B_BANK + L11B_RECORD * (army - r->map.armies)) : 0;
        l11b_wr16(b->occupants + 4 * i, off);
        l11b_wr16(b->occupants + 4 * i + 2, army ? b->segment : 0);
    }
}

/* (move, path) as 6e89:0679 takes them; the other blocks as w2d_l11b_routeLoad reads them, and frame the EMS
 * movement frame (terrain). */
int16_t w2d_executeArmyRouteBlocks(const uint8_t *move, const uint8_t *path, uint8_t *selected, uint8_t *g0,
                                   uint8_t *g1, uint8_t *g2, uint8_t *g3, uint8_t *g4, uint8_t *g5, uint8_t *g6,
                                   uint8_t *g7, const uint8_t *mode, const uint8_t *flags, uint8_t *vars,
                                   uint8_t *affordable, uint8_t *occupants, uint8_t *tiles, uint8_t *state,
                                   const uint8_t *roads, const uint8_t *frame, uint16_t segment)
{
    const L11BRouteBlocks b = {selected, {g0, g1, g2, g3, g4, g5, g6, g7}, vars, affordable, occupants, tiles, state,
                               mode, flags, roads, segment};
    L11BRoute *r = &route;
    w2d_l11b_routeLoad(r, &b);
    memcpy(&r->move, move, 12);
    memcpy(r->move.path, path, sizeof(r->move.path));
    r->finder.frame = (W2DMovementFrame *)(uintptr_t)frame;
    int16_t result = w2d_executeArmyRoute(&r->orders, &r->move);
    w2d_l11b_routeStore(r, &b);
    return result;
}
