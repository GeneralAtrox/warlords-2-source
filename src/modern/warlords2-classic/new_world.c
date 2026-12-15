#include "new_world.h"
#include <string.h>

enum { CELLS = W2C_MAP_WIDTH * W2C_MAP_HEIGHT };

void w2c_resetScenarioCities(uint8_t scenario[12001])
{
    for (int i = 0; i < 100; ++i) {
        uint8_t *city = scenario + 0x157d + 65 * i;
        memset(city + 44, 0, 21);
        city[47] = city[21];
    }
}

void w2c_markUnusedSides(uint8_t scenario[12001])
{
    for (int i = 0; i < 8; ++i) {
        if (scenario[0x137 + 2 * i] || scenario[0x138 + 2 * i])
            continue;
        memcpy(scenario + 20 * i, "Not used", 9);
        scenario[0xc0 + 2 * i] = 3;
        scenario[0xc1 + 2 * i] = 0;
    }
}

void w2c_prepareScenarioData(uint8_t scenario[12001])
{
    w2c_resetScenarioCities(scenario);
    w2c_markUnusedSides(scenario);
}

void w2c_initSeen(W2cStartup *start, W2cNewWorld *world)
{
    W2cSearch *rules = start->turn->world->selection->movement->search;
    memset(world->explored, rules->hidden_map ? 0 : 255, CELLS);
    memset(world->viewport_dirty, 255, 81);
    for (int i = 0; i < CELLS; ++i)
        world->overlay[i] = (world->overlay[i] | 32) & 127;
    for (int i = 0; i < rules->city_count; ++i) {
        const W2cCity *city = &start->cities[i];
        if (city->owner >= 8)
            continue;
        uint8_t mask = (uint8_t)(1u << city->owner);
        for (int y = city->position.y - 2; y <= city->position.y + 3; ++y)
            for (int x = city->position.x - 2; x <= city->position.x + 3; ++x) {
                /* DOS uses a linear offset; a spill across a row still reveals a tile. */
                int tile = y * W2C_MAP_WIDTH + x;
                if (tile >= 0 && tile < CELLS)
                    world->explored[tile] |= mask;
            }
    }
}

void w2c_loadSideExploration(W2cTurn *turn)
{
    W2cNewWorld *w = turn->world_map;
    uint8_t mask = (uint8_t)(1u << turn->world->selection->movement->search->current_side);
    for (int i = 0; i < CELLS; ++i)
        w->overlay[i] = (w->overlay[i] & 0xdfu) | ((w->explored[i] & mask) ? 32 : 0);
}

void w2c_saveSideExploration(W2cTurn *turn)
{
    W2cNewWorld *w = turn->world_map;
    int side = turn->world->selection->movement->search->current_side;
    int humans = 0;
    for (int i = 0; i < 8; ++i)
        humans += turn->active[i] && !turn->levels[i];
    uint8_t mask = (uint8_t)(1u << side);
    for (int i = 0; i < CELLS; ++i) {
        uint8_t seen = w->overlay[i] & 32;
        if (humans == 1 && !turn->levels[side])
            w->overlay[i] = (w->overlay[i] & 127u) | (seen << 2);
        if (seen)
            w->explored[i] |= mask;
    }
}

void w2c_revealWorldWhenCitiesSeen(W2cTurn *turn)
{
    W2cMovement *m = turn->world->selection->movement;
    if (!m->search->hidden_map)
        return;
    uint8_t inactive = 0;
    for (int side = 0; side < 8; ++side)
        if (!turn->active[side])
            inactive |= (uint8_t)(1u << side);
    const uint8_t *seen = turn->world_map->explored;
    for (int i = 0; i < m->search->city_count; ++i) {
        W2cPoint city = m->search->cities[i].position;
        unsigned index = (unsigned)city.y * W2C_MAP_WIDTH + city.x;
        if (m->map.classes[(uint8_t)m->map.tiles[index]] != 10)
            continue;
        if ((seen[index] | seen[index + 1] | seen[index + W2C_MAP_WIDTH] | seen[index + W2C_MAP_WIDTH + 1] |
             inactive) != 255)
            return;
    }
    m->search->hidden_map = 0;
    memset(turn->world_map->viewport_dirty, 255, sizeof(turn->world_map->viewport_dirty));
}

int16_t w2c_hiddenNeighbourMask(const uint8_t *overlay, W2cPoint pos, int16_t previous_view)
{
    int16_t mask = 0;
    uint8_t flag = previous_view ? 128 : 32;
    for (int d = 0; d < 8; ++d) {
        W2cPoint p = pos;
        if (!w2c_lordsCurmv0(&p, (uint8_t)d) || !(overlay[(unsigned)p.y * W2C_MAP_WIDTH + p.x] & flag))
            mask |= (int16_t)(1u << d);
    }
    return mask;
}

/* The original human map uses a cached fog sprite inside the viewport. Only
   mask 255 produces sprite 14 (completely hidden) in each edition. Outside
   that viewport, the world-coordinate query reads only the tile's own bit. */
int w2c_humanRouteTileVisible(const W2cTurn *turn, W2cPoint tile)
{
    const W2cSelection *selection = turn->world->selection;
    if (!selection->movement->search->hidden_map)
        return 1;
    const uint8_t *overlay = turn->world_map->overlay;
    if (overlay[(unsigned)tile.y * W2C_MAP_WIDTH + tile.x] & 32)
        return 1;
    int dx = tile.x - selection->viewport.x, dy = tile.y - selection->viewport.y;
    return dx >= 0 && dx < 9 && dy >= 0 && dy < 9 &&
           w2c_hiddenNeighbourMask(overlay, tile, 0) != 255;
}

/* The original makes two passes, but a tile left hidden by the first pass sits in a block of hidden tiles (the map
   edge counts as hidden) that nothing in the second pass can reveal, so one pass gives the same result. */
void w2c_fillVisibilityGaps(uint8_t *overlay)
{
    for (int x = 0; x < W2C_MAP_WIDTH; ++x)
        for (int y = 0; y < W2C_MAP_HEIGHT; ++y) {
            unsigned i = (unsigned)y * W2C_MAP_WIDTH + x;
            if (overlay[i] & 32)
                continue;
            W2cPoint p;
            p.x = (int16_t)x;
            p.y = (int16_t)y;
            int mask = w2c_hiddenNeighbourMask(overlay, p, 0);
            /* All 256 original lookup entries reveal the tile unless a corner's
               three adjoining neighbours (e.g. N, NE, E) are all hidden. */
            if ((mask & 7) != 7 && (mask & 28) != 28 && (mask & 112) != 112 && (mask & 193) != 193)
                overlay[i] |= 32;
        }
}

int16_t w2c_cityApproachCost(const W2cMovement *movement, int16_t city, W2cPoint *best, int16_t long_range)
{
    static const uint8_t walk[12] = {0, 2, 2, 4, 4, 4, 6, 6, 6, 0, 0, 0};
    W2cPoint pos = movement->search->cities[city].position;
    int16_t cheapest = long_range ? 1000 : 100;
    best->x = best->y = -1;
    for (int i = 0; i < 12 && w2c_lordsCurmv0(&pos, walk[i]); ++i) {
        int16_t w = movement->weights[(unsigned)pos.x * W2C_MAP_HEIGHT + pos.y];
        if (w < 0)
            w = (int16_t)(0u - (uint16_t)w);
        if (w < cheapest) {
            *best = pos;
            cheapest = w;
        }
    }
    return cheapest;
}

int16_t w2c_selectCityNeighbours(const W2cMovement *movement, int16_t city, uint8_t neighbours[6],
                                 uint8_t costs[6])
{
    const W2cCity *cities = movement->search->cities;
    uint8_t candidates[50], distances[50] = {0};
    int reachable = 0, west = 0, east = 0, north = 0, south = 0;
    memset(candidates, 255, sizeof(candidates));
    for (int i = movement->search->city_count; i-- > 0;) {
        if (i == city)
            continue;
        W2cPoint approach;
        int distance = w2c_cityApproachCost(movement, (int16_t)i, &approach, 0);
        if (approach.x < 0)
            continue;
        ++reachable;
        int slot = -1, worst = distance;
        for (int j = 0; j < 50; ++j) {
            if (candidates[j] == 255) {
                slot = j;
                break;
            }
            if (distances[j] > worst) {
                worst = distances[j];
                slot = j;
            }
        }
        if (slot >= 0) {
            candidates[slot] = (uint8_t)i;
            distances[slot] = (uint8_t)distance;
        }
    }
    W2cPoint origin = cities[city].position;
    for (int k = 0; k < 6; ++k) {
        int best = 10000, slot = -1;
        for (int j = 50; j-- > 0;) {
            if (candidates[j] == 255)
                continue;
            W2cPoint p = cities[candidates[j]].position;
            int cost = distances[j];
            if ((p.x < origin.x && west >= 3) || (p.x > origin.x && east >= 3) ||
                (p.y < origin.y && north >= 3) || (p.y > origin.y && south >= 3))
                cost += 50;
            if (cost < best) {
                best = cost;
                slot = j;
            }
        }
        if (slot < 0)
            break;
        neighbours[k] = candidates[slot];
        costs[k] = distances[slot];
        W2cPoint p = cities[candidates[slot]].position;
        west += p.x < origin.x;
        east += p.x > origin.x;
        north += p.y < origin.y;
        south += p.y > origin.y;
        candidates[slot] = 255;
    }
    return (int16_t)reachable;
}

static void mark_owner(W2cArmyWorld *world, W2cCity *city, uint8_t owner)
{
    city->owner = owner;
    for (int dy = 0; dy < 2; ++dy)
        for (int dx = 0; dx < 2; ++dx) {
            unsigned i = (unsigned)(city->position.y + dy) * W2C_MAP_WIDTH + city->position.x + dx;
            world->tiles[i] = (world->tiles[i] & 0xf0ffu) | ((uint16_t)owner << 8);
        }
}

void w2c_buildCityNeighbours(W2cStartup *start, W2cNewWorld *world)
{
    W2cMovement *movement = start->turn->world->selection->movement;
    W2cSearch *rules = movement->search;
    memset(world->neighbour, 255, sizeof(world->neighbour));
    memset(world->cost, 0, sizeof(world->cost));
    int16_t side = rules->current_side;
    rules->current_side = 0;
    w2c_setTerrain(movement, 0, 1);
    for (int i = 0; i < rules->city_count; ++i) {
        W2cCity *city = &start->cities[i];
        uint8_t owner = city->owner;
        mark_owner(start->turn->world, city, 0);
        w2c_scanThisArmyLoc(movement, 45, city->position, 1, 0);
        if (!w2c_selectCityNeighbours(movement, (int16_t)i, world->neighbour[i], world->cost[i])) {
            w2c_scanThisArmyLoc(movement, 60, city->position, 1, 0);
            w2c_selectCityNeighbours(movement, (int16_t)i, world->neighbour[i], world->cost[i]);
        }
        mark_owner(start->turn->world, city, owner);
    }
    rules->current_side = side;
}

int16_t w2c_nearestRegionCity(const W2cStartup *start, const W2cNewWorld *world, W2cPoint point,
                              int16_t region)
{
    const W2cMovement *movement = start->turn->world->selection->movement;
    int16_t best = -1, distance = 1000;
    for (int i = movement->search->city_count; i-- > 0;) {
        W2cPoint p = start->cities[i].position;
        uint16_t tile = movement->map.tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
        if (movement->map.classes[(uint8_t)tile] != 10 || world->region[i] != region)
            continue;
        int16_t d = w2c_lordsDistance(point.x, point.y, p.x, p.y);
        if (d < distance) {
            best = (int16_t)i;
            distance = d;
        }
    }
    return best;
}

void w2c_allocateCityRegions(W2cStartup *start, W2cNewWorld *world)
{
    W2cTurn *turn = start->turn;
    W2cPoint origin[8];
    uint8_t participates[8] = {0};
    int humans = 0, computers = 0;
    w2c_buildCityNeighbours(start, world);
    for (int i = 8; i-- > 0;) {
        if (!turn->active[i])
            continue;
        participates[i] = (uint8_t)(turn->levels[i] != 0);
        humans += !participates[i];
        computers += participates[i];
        origin[i] = turn->home[i];
        int city = w2c_getCityAt(turn, origin[i]);
        if (city >= 0)
            world->region[city] = (uint8_t)i;
    }
    if (!computers && humans) {
        int excluded = -1, highest = 0;
        for (int i = 8; i-- > 0;) {
            if (!turn->active[i])
                continue;
            participates[i] = 1;
            int roll = start->die(start->context, 100, 0);
            if (excluded < 0 || roll > highest) {
                highest = roll;
                excluded = i;
            }
        }
        participates[excluded] = 0;
    }
    int side = 7;
    while (side >= 0 && !participates[side])
        --side;
    while (side >= 0) {
        int city = w2c_nearestRegionCity(start, world, origin[side], 15);
        if (city < 0)
            break;
        world->region[city] = (uint8_t)side;
        origin[side] =
            start->die(start->context, 10, -1) < 5 ? turn->home[side] : start->cities[city].position;
        do {
            side = (side + 1) % 8;
        } while (!participates[side]);
    }
}

void w2c_startAI(W2cStartup *start, W2cNewWorld *world)
{
    w2c_allocateCityRegions(start, world);
    for (int i = 0; i < 8; ++i) {
        start->turn->diplomacy_score[i] = 0;
        world->target[i] = -1;
    }
}

int w2c_startNewWorld(W2cStartup *start, W2cSiteSetup *sites, W2cNewWorld *world)
{
    W2cTurn *t = start->turn;
    W2cMovement *movement = t->world->selection->movement;
    W2cSearch *rules = movement->search;
    int humans = 0, first_human = -1;
    t->world_map = world;
    for (int i = 0; i < 8; ++i) {
        if (rules->edition != W2C_CLASSIC_102 && w2c_getCityAt(t, t->home[i]) < 0) {
            t->levels[i] = 1;
            t->active[i] = 0;
        }
        if (!t->levels[i]) {
            if (first_human < 0)
                first_human = i;
            ++humans;
        }
    }
    t->new_round = t->surrender_pending = t->stop_flag = 0;
    world->expose_on_human_turn = rules->hidden_map && humans == 1;
    t->round = 1;
    t->world->army_count = 10;
    for (int i = 0; i < 8; ++i) {
        world->exposed[i] = !(rules->hidden_map && humans);
        if (!t->active[i])
            t->gold[i] = 0;
    }
    if (!w2c_setupRandomSites(start, sites))
        return 0;
    for (int i = 0; i < t->world->army_capacity; ++i) {
        W2cSelectedArmy *army = &t->world->armies[i];
        army->owner = 255;
        army->position.x = army->position.y = -1;
    }
    w2c_buildArmyMoveFlags(start->unit_records, world->unit_traits);
    w2c_setupCapitals(start);
    w2c_initSeen(start, world);
    w2c_startAI(start, world);
    w2c_setupGarrisons(start);
    int side = rules->hidden_map && first_human >= 0 ? first_human : rules->current_side;
    world->viewport = t->home[side];
    if (world->viewport.x < 4)
        world->viewport.x = 4;
    if (world->viewport.y < 4)
        world->viewport.y = 4;
    if (world->viewport.x > 107)
        world->viewport.x = 107;
    if (world->viewport.y > 151)
        world->viewport.y = 151;
    t->world->selection->viewport.x = world->viewport.x - 4;
    t->world->selection->viewport.y = world->viewport.y - 4;
    for (int i = 0; i < CELLS; ++i) {
        t->world->tiles[i] &= 0xdfffu;
        world->overlay[i] &= 0xbfu;
    }
    for (int i = 0; i < 8; ++i) {
        int16_t bonus = world->human_advantage && !t->levels[i] ? 400 : 0;
        t->diplomacy_score[i] = start->die(start->context, 8, 0) + bonus;
    }
    w2c_diplomacyInit(t, world->diplomacy_enabled);
    return 1;
}
