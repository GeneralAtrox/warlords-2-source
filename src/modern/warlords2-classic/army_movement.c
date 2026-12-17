#include "army_movement.h"
#include "search.h"

#include <string.h>

static int same_tile(W2cPoint a, W2cPoint b)
{
    return a.x == b.x && a.y == b.y;
}
static unsigned tile_index(W2cPoint p)
{
    return (unsigned)p.y * W2C_MAP_WIDTH + p.x;
}
static int terrain_class(const W2cArmyWorld *world, W2cPoint p)
{
    return world->selection->movement->map.classes[(uint8_t)world->tiles[tile_index(p)]];
}

W2cSelectedArmy *w2c_armiesAtTile(W2cArmyWorld *world, W2cPoint tile, int16_t *count)
{
    W2cSelectedArmy *chosen = 0;
    int best = 0;
    *count = 0;
    memset(world->tile_armies, 0, sizeof(world->tile_armies));
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *army = &world->armies[i];
        if (!same_tile(army->position, tile) || *count >= 8)
            continue;
        world->tile_armies[(*count)++] = army;
        int owner = army->owner == 15 ? 8 : army->owner;
        /* A missing standard queries (-1,-1), which can include released slots.
         * The caller uses the count and slot list only for this off-map lookup. */
        if (owner > 14 || army->type >= 29)
            continue;
        const int8_t *strength = world->strength + owner * 29;
        /* DOS tests the old unit type in the new unit's owner row. */
        if (!chosen || best < strength[chosen->type]) {
            chosen = army;
            best = strength[army->type];
        }
    }
    return chosen;
}

W2cSelectedArmy *w2c_updateVacatedTile(W2cArmyWorld *world, W2cPoint tile)
{
    W2cSelectedArmy *remaining = 0;
    for (int i = world->army_count; i-- > 0;)
        if (same_tile(world->armies[i].position, tile))
            remaining = &world->armies[i];
    if (!remaining)
        world->tiles[tile_index(tile)] &= (uint16_t)0xcfffU;
    return remaining;
}

static uint32_t event(W2cArmyWorld *world, W2cMoveEvent action, W2cPoint tile)
{
    if (world->event)
        return world->event(world, action, tile);
    return action == W2C_CLOCK ? UINT32_MAX : 0;
}

static void update_ships(W2cArmyWorld *world, const W2cMove *move)
{
    W2cSelection *s = world->selection;
    int kind = terrain_class(world, s->leader->position);
    if (move->status != 1)
        return;
    if (move->bonus & 8) {
        if (kind == 1 || kind == 2 || kind == 3)
            return;
        for (int i = 8; i-- > 0;)
            if (s->armies[i]) {
                s->armies[i]->flags &= (uint16_t)0xefffU;
                world->sea_change = 2;
            }
    } else if (kind == 2 || kind == 3) {
        int flying = 0, ground = 0;
        for (int i = 8; i-- > 0;) {
            W2cSelectedArmy *army = s->armies[i];
            if (!army)
                continue;
            if (world->can_fly[army->type])
                flying = 1;
            else if (army->type != 28)
                ground = 1;
        }
        for (int i = 8; i-- > 0;) {
            W2cSelectedArmy *army = s->armies[i];
            if (army && !world->can_fly[army->type] && (army->type != 28 || !flying || ground)) {
                army->flags |= 0x1000;
                world->sea_change = 1;
            }
        }
    }
}

/* 1.02 1b62:0e9b. A stub: the original returns at once. 1a8b:04c8 calls it while placing the stack (1a8b:05b4). */
void w2c_noopPlaceStackHook(void)
{
}

void w2c_placeStackAtStep(W2cArmyWorld *world, const W2cMove *move, int16_t steps)
{
    w2c_noopPlaceStackHook();
    W2cSelection *s = world->selection;
    W2cPoint position = move->from;
    event(world, W2C_HIDE_POINTER, position);
    for (int i = 0; i < steps; ++i) {
        W2cPoint previous = position;
        uint32_t start =
            event(world, W2C_FAST_ANIMATION, position) ? 0 : event(world, W2C_BIOS_TICKS, position);
        w2c_lordsCurmv0(&position, move->path[i]);
        if (s->multiple)
            for (int j = 8; j-- > 0;)
                if (s->armies[j])
                    s->armies[j]->position = position;
        s->leader->position = position;
        if (s->movement->search->computer_turn)
            event(world, W2C_AI_STEP, position);
        w2c_updateVacatedTile(world, previous);
        ++s->preview.cursor;
        if (event(world, W2C_REVEAL_TILE, position))
            event(world, W2C_REDRAW_TILE, position);
        event(world, W2C_ANIMATE_STEP, position);
        if (event(world, W2C_CLOCK, position) != UINT32_MAX) {
            for (unsigned waits = 0;; ++waits) {
                event(world, W2C_POLL, position);
                uint32_t now = event(world, W2C_FAST_ANIMATION, position)
                                   ? 1000
                                   : event(world, W2C_BIOS_TICKS, position);
                if (now < start || now - start > 2 || waits > 10000)
                    break;
            }
        }
    }
    update_ships(world, move);
    unsigned index = tile_index(s->leader->position);
    world->tiles[index] =
        (world->tiles[index] & 0xf0ff) | 0x1000 | ((s->movement->search->current_side & 15) << 8);
    event(world, W2C_SHOW_POINTER, s->leader->position);
}

void w2c_spendSeaChangeMoves(W2cArmyWorld *world)
{
    for (int i = 8; i-- > 0;) {
        W2cSelectedArmy *army = world->selection->armies[i];
        if (army && ((world->sea_change == 1 && (army->flags & 0x1000)) ||
                     (world->sea_change == 2 && !(army->flags & 0x1000))))
            army->movement_points = 0;
    }
}

int16_t w2c_siteAt(const W2cArmyWorld *world, W2cPoint tile)
{
    for (int16_t i = 0; i < world->site_count; ++i)
        if (same_tile(tile, world->sites[i].position))
            return i;
    return -1;
}

int16_t w2c_canUseLastMovePoint(const W2cArmyWorld *world, int16_t remaining)
{
    W2cSelection *s = world->selection;
    if (!s->leader || remaining != 1)
        return 0;
    W2cPoint pos = s->leader->position;
    if (terrain_class(world, pos) == 11) {
        int16_t site = w2c_siteAt(world, pos);
        if (site >= 0 && (world->sites[site].type == 1 || !(world->tiles[tile_index(pos)] & 0x4000)))
            return 1;
    }
    for (int x = pos.x - 1; x <= pos.x + 1; ++x)
        for (int y = pos.y - 1; y <= pos.y + 1; ++y) {
            if (x < 0 || y < 0 || x >= W2C_MAP_WIDTH || y >= W2C_MAP_HEIGHT)
                continue;
            unsigned i = (unsigned)y * W2C_MAP_WIDTH + x;
            uint16_t tile = world->tiles[i];
            if (s->movement->map.classes[(uint8_t)tile] == 10 ||
                ((tile & 0x1000) && ((tile >> 8) & 15) != s->movement->search->current_side) ||
                (s->movement->search->visibility[i] & 31))
                return 1;
        }
    return 0;
}

static int16_t deduct(int16_t points, int cost)
{
    return points < cost ? 0 : (int16_t)(points - cost);
}

int16_t w2c_walkPath(W2cArmyWorld *world, const W2cMove *move)
{
    W2cSelection *s = world->selection;
    W2cSearch *rules = s->movement->search;
    W2cPoint pos = move->from;
    int16_t budget = s->multiple ? s->group_movement_points : s->leader->movement_points;
    int group = s->multiple ? world->group_count : 1;
    int status = 0, travelled = 0;
    uint8_t costs[W2C_MAX_COST];
    world->sea_change = 0;
    s->preview.affordable = w2c_generateCosting(move, s->movement->terrain, budget, costs);
    for (int i = 0; i < s->preview.affordable; ++i) {
        if (move->path[i] == W2C_END_OF_PATH || !w2c_lordsCurmv0(&pos, move->path[i])) {
            status = 4;
            break;
        }
        uint16_t tile = world->tiles[tile_index(pos)];
        int owner = (tile >> 8) & 15;
        if (owner != rules->current_side) {
            if (s->movement->map.classes[(uint8_t)tile] == 10)
                status = 5;
            else if ((tile & 0x1000) && (world->diplomacy[rules->current_side * 8 + owner] & 3))
                status = 3;
            if (status) {
                world->encounter = pos;
                break;
            }
        }
        int16_t count;
        w2c_armiesAtTile(world, pos, &count);
        if (group + count <= 8 && (!(tile & 0x1000) || owner == rules->current_side))
            travelled = i + 1;
    }
    if (travelled) {
        int spent = costs[travelled - 1];
        w2c_placeStackAtStep(world, move, (int16_t)travelled);
        if (s->multiple) {
            s->group_movement_points = deduct(s->group_movement_points, spent);
            for (int i = 8; i-- > 0;)
                if (s->armies[i])
                    s->armies[i]->movement_points = (int8_t)deduct(s->armies[i]->movement_points, spent);
        } else
            s->leader->movement_points = (int8_t)deduct(s->leader->movement_points, spent);
    }
    budget = s->multiple ? s->group_movement_points : s->leader->movement_points;
    int keep = rules->edition == W2C_CLASSIC_111 && w2c_canUseLastMovePoint(world, budget);
    /* At step 100 DOS reads the adjacent local: the byte of the amount just spent. */
    int next_cost = travelled == W2C_MAX_COST ? costs[travelled - 1] : costs[travelled];
    if ((!keep && budget < 2) ||
        (travelled && status != 5 && status != 3 && next_cost != 255 && next_cost > budget))
        return 2;
    return (int16_t)status;
}

int16_t w2c_moveStack(W2cArmyWorld *world, W2cPoint destination, int16_t silent)
{
    W2cSelection *s = world->selection;
    W2cMove move;
    s->leader->destination = destination;
    w2c_setMoveData(s, &move);
    if (!w2c_testMovement(s->movement, &move)) {
        if (world->player_level == 0)
            s->notify(s, W2C_ORDER_REJECTED);
        return 1;
    }
    if (silent)
        s->preview.count = s->preview.cursor = s->preview.affordable = 0;
    else
        w2c_projectRoute(&s->preview, s->leader->position, move.path);
    int16_t result = w2c_walkPath(world, &move);
    if (world->sea_change) {
        w2c_spendSeaChangeMoves(world);
        result = 2;
    }
    if (!silent) {
        event(world, W2C_REFRESH_ARMY, s->leader->position);
        event(world, W2C_REFRESH_STATUS, s->leader->position);
        event(world, W2C_REFRESH_PANEL, s->leader->position);
    }
    return result;
}
