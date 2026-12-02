#include "search.h"

#include <stddef.h>

enum { UNTOUCHED = 30000, ILLEGAL = 30001, SEA = 8, LAND = 16, CITY = 128, AI_SCAN = 16 };
static const int8_t dx[8] = {0,1,1,1,0,-1,-1,-1};
static const int8_t dy[8] = {-1,-1,0,1,1,1,0,-1};

static int min_int(int a, int b) { return a < b ? a : b; }
static int max_int(int a, int b) { return a > b ? a : b; }
static int abs_weight(int16_t a) { return a < 0 ? -a : a; }
static size_t at(int x, int y) { return (size_t)x * W2C_MAP_HEIGHT + y; }
static int crosses_water(int a, int b)
{
    return !(a & LAND) && !(b & LAND) && ((a ^ b) & SEA);
}
static int terrain_class(const W2cMovement *system, int x, int y)
{
    return system->map.classes[(uint8_t)system->map.tiles[(size_t)y * W2C_MAP_WIDTH + x]];
}

void w2c_setTerrain(W2cMovement *system, int16_t player, int16_t forced)
{
    W2cSearch *rules = system->search;
    if (!system->memory_ready)
        w2c_setMoveMemory(system);
    if (!forced && rules->terrain_side == player)
        return;
    rules->terrain_side = player;
    rules->random_map = player == 14;
    const int16_t *costs = rules->random_map ? rules->random_move_cost : system->map.move_cost;
    for (int x = W2C_MAP_WIDTH; x-- > 0;) {
        for (int y = W2C_MAP_HEIGHT; y-- > 0;) {
            size_t row = (size_t)y * W2C_MAP_WIDTH + x;
            uint16_t tile = system->map.tiles[row];
            int kind = system->map.classes[(uint8_t)tile];
            uint8_t terrain = (rules->visibility[row] & 31) ? 1 : (uint8_t)costs[kind];
            switch (kind) {
            case 1: terrain |= LAND | SEA; break;
            case 2: case 3: terrain |= SEA; break;
            case 4: terrain |= 64; break;
            case 5: terrain |= 32; break;
            case 10: {
                W2cPoint pos;
                pos.x = (int16_t)x;
                pos.y = (int16_t)y;
                if (((tile >> 8) & 15) != player)
                    terrain = 0;
                else if (w2c_inPortCity(&system->map, pos))
                    terrain |= LAND | SEA;
                terrain |= CITY;
                break;
            }
            }
            if (tile & 0x8000)
                terrain |= LAND;
            system->terrain[at(x, y)] = terrain;
        }
    }
    /* A razed coastal city can still serve as a port on all four tiles. */
    for (int i = rules->city_count; i-- > 0;) {
        W2cPoint pos = rules->cities[i].position;
        if (terrain_class(system, pos.x, pos.y) == 10 || !w2c_inPortCity(&system->map, pos))
            continue;
        for (int dx_city = 0; dx_city < 2; ++dx_city)
            for (int dy_city = 0; dy_city < 2; ++dy_city)
                system->terrain[at(pos.x + dx_city, pos.y + dy_city)] |= LAND | SEA;
    }
}

int16_t w2c_inPortCity(const W2cTerrainMap *map, W2cPoint tile)
{
    static const uint8_t perimeter[] = {0,2,2,4,4,4,6,6,6,0,0,0};
    if (tile.y == 0)
        return 0; /* The first move goes north. */
    size_t row = (size_t)tile.y * W2C_MAP_WIDTH;
    if (map->classes[(uint8_t)map->tiles[row + tile.x - 1]] == 10)
        --tile.x;
    if (tile.x < 0)
        return 0;
    if (map->classes[(uint8_t)map->tiles[row + tile.x - W2C_MAP_WIDTH]] == 10)
        --tile.y;
    for (unsigned i = 0; i < sizeof(perimeter); ++i) {
        if (!w2c_lordsCurmv0(&tile, perimeter[i]))
            return 0;
        int kind = map->classes[(uint8_t)map->tiles[(size_t)tile.y * W2C_MAP_WIDTH + tile.x]];
        if (kind >= 1 && kind <= 3)
            return 1;
    }
    return 0;
}

void w2c_resetCity(W2cMovement *system, int16_t index, int16_t entering)
{
    static const uint8_t city_x[4] = {1, 0, 0, 1}, city_y[4] = {0, 0, 1, 1};
    W2cSearch *rules = system->search;
    W2cPoint origin = rules->cities[index].position;
    for (int i = 3; i >= 0; --i) {
        W2cPoint p;
        p.x = origin.x + city_x[i];
        p.y = origin.y + city_y[i];
        uint16_t tile = system->map.tiles[(size_t)p.y * W2C_MAP_WIDTH + p.x];
        uint8_t terrain = CITY;
        if (entering || ((tile >> 8) & 15) == rules->current_side) {
            terrain |= (uint8_t)system->map.move_cost[10];
            if (w2c_inPortCity(&system->map, p))
                terrain |= SEA | LAND;
        }
        system->terrain[at(p.x, p.y)] = terrain;
    }
}

static int contains_tile(const W2cCity *city, W2cPoint tile)
{
    return city->position.x <= tile.x && tile.x <= city->position.x + 1 &&
           city->position.y <= tile.y && tile.y <= city->position.y + 1;
}

void w2c_resetLegal(W2cMovement *system, W2cMove *move, int16_t entering)
{
    W2cSearch *rules = system->search;
    if ((!rules->cities_marked && !entering) ||
        (rules->edition == W2C_CLASSIC_111 && rules->random_map))
        return;
    if (rules->edition == W2C_CLASSIC_102 && !entering) {
        if (rules->marked_city >= 0) {
            w2c_resetCity(system, rules->marked_city, 0);
            rules->cities_marked = 0;
        }
        return;
    }
    int target_is_city = terrain_class(system, move->to.x, move->to.y) == 10;
    if (rules->edition == W2C_CLASSIC_102)
        rules->marked_city = -1;
    for (int16_t i = rules->city_count; i-- > 0;) {
        if (target_is_city && contains_tile(&rules->cities[i], move->to)) {
            w2c_resetCity(system, i, entering);
            if (rules->edition == W2C_CLASSIC_102) {
                rules->marked_city = i;
                rules->cities_marked = entering;
                return;
            }
        }
        if (rules->edition == W2C_CLASSIC_111 && rules->computer_turn &&
            rules->cities[i].owner == 15 && move->status == 1)
            w2c_resetCity(system, i, entering);
    }
    if (rules->edition == W2C_CLASSIC_111)
        rules->cities_marked = entering;
}

void w2c_setLegal(W2cMovement *system, W2cMove *move, int16_t distance)
{
    W2cSearch *rules = system->search;
    uint8_t target = system->terrain[at(move->to.x, move->to.y)];
    rules->sea_penalty = 0;
    if (rules->edition == W2C_CLASSIC_111 || ((target & CITY) && !(target & 7)))
        w2c_resetLegal(system, move, 1);
    if (move->status == 1) {
        int kind = terrain_class(system, move->to.x, move->to.y);
        rules->sea_penalty = kind == 2 || kind == 3 ? 20 :
                             rules->edition == W2C_CLASSIC_111 && distance < 10 ? 30 : 10;
    }
    for (int x = 0; x < W2C_MAP_WIDTH; ++x) {
        for (int y = 0; y < W2C_MAP_HEIGHT; ++y) {
            size_t index = at(x, y);
            uint8_t terrain = system->terrain[index];
            int blocked;
            if (move->status == 1)
                blocked = !(terrain & 7);
            else if (move->status == 0)
                blocked = !(terrain & SEA);
            else
                blocked = (terrain & CITY) && !(terrain & 7);
            if (rules->hidden_map && !rules->computer_turn &&
                !(rules->visibility[(size_t)y * W2C_MAP_WIDTH + x] & 32)) {
                if (move->status == 1 ? x != move->to.x || y != move->to.y :
                                        x != move->to.x && y != move->to.y)
                    blocked = 1;
            }
            system->weights[index] = blocked ? ILLEGAL : UNTOUCHED;
        }
    }
}

static void relax_neighbors(W2cMovement *system, const W2cMove *move, int x, int y)
{
    size_t index = at(x, y);
    int base = -system->weights[index];
    system->weights[index] = (int16_t)base;
    unsigned char source_terrain = system->terrain[index];
    int cardinal = system->search->random_map && x && y &&
                   x != W2C_MAP_WIDTH - 1 && y != W2C_MAP_HEIGHT - 1;
    for (int n = 0; n < 8; ++n) {
        int direction = (n + 7) % 8;
        if (cardinal && (direction & 1))
            continue;
        int xx = x + dx[direction], yy = y + dy[direction];
        if (xx < 0 || xx >= W2C_MAP_WIDTH || yy < 0 || yy >= W2C_MAP_HEIGHT)
            continue;
        size_t next = at(xx, yy);
        int16_t before = system->weights[next];
        if (before == ILLEGAL)
            continue;
        uint8_t tile = system->terrain[next];
        int cost = tile & 7;
        system->search->last_neighbor_cost = (int16_t)cost;
        if (xx == move->from.x && yy == move->from.y) {
            if (move->status == 1 && crosses_water(source_terrain, tile))
                continue;
            cost = 1;
        } else if (move->status == 2) {
            if (((tile & SEA) && !(tile & LAND)) || cost != 1)
                cost = 2;
        } else if (move->status == 0) {
            if (!(tile & (SEA | CITY))) {
                system->weights[next] = ILLEGAL;
                continue;
            }
        } else {
            if (crosses_water(source_terrain, tile))
                continue;
            if (cost > 2 && (((move->bonus & 1) && (tile & 32)) ||
                             ((move->bonus & 2) && (tile & 64))))
                cost = 2;
            if ((!(source_terrain & SEA) || (source_terrain & LAND)) &&
                (tile & SEA) && !(tile & LAND))
                cost += system->search->sea_penalty;
        }
        system->search->last_neighbor_cost = (int16_t)cost;
        if (base + cost < abs_weight(before))
            system->weights[next] = (int16_t)(-base - cost);
    }
}

int16_t w2c_doScan(W2cMovement *system, W2cMove *move, int16_t pass)
{
    W2cSearch *rules = system->search;
    if (rules->random_map && pass)
        return 0;
    rules->last_neighbor_cost = move->to.y;
    int ai = move->bonus & AI_SCAN;
    int extend = ai ? system->ai_scan_distance : pass ? 50 : 6;
    if (ai || !pass)
        rules->radius = 0;
    int min_x = max_int(0, min_int(move->from.x, move->to.x) - extend);
    int min_y = max_int(0, min_int(move->from.y, move->to.y) - extend);
    int max_x = min_int(W2C_MAP_WIDTH - 1, max_int(move->from.x, move->to.x) + extend);
    int max_y = min_int(W2C_MAP_HEIGHT - 1, max_int(move->from.y, move->to.y) + extend);
    int remaining = rules->edition == W2C_CLASSIC_111 ? 3 : 1;
    int reached = 0;
    while (remaining && (!ai || rules->radius != extend)) {
        int touched = 0;
        int x0 = max_int(min_x, move->to.x - rules->radius);
        int y0 = max_int(min_y, move->to.y - rules->radius);
        int x1 = min_int(max_x, move->to.x + rules->radius);
        int y1 = min_int(max_y, move->to.y + rules->radius);
        for (int x = x0; x <= x1; ++x) {
            for (int y = y0; y <= y1; ++y) {
                if (system->weights[at(x, y)] > 0)
                    continue;
                touched = 1;
                relax_neighbors(system, move, x, y);
                if (!ai && x == move->from.x && y == move->from.y)
                    reached = 1;
            }
        }
        ++rules->radius;
        if (reached)
            --remaining;
        if (!touched)
            return (int16_t)reached;
    }
    return 1;
}

void w2c_generatePath(W2cMovement *system, W2cMove *move)
{
    static const uint8_t preference[8] = {0, 7, 1, 6, 2, 5, 3, 4};
    W2cSearch *rules = system->search;
    W2cPoint pos = move->from, previous_candidate;
    /* The dispatcher left its success value in DI and the scan's last cost in CX. */
    previous_candidate.x = 1;
    previous_candidate.y = rules->last_neighbor_cost;
    int best = abs_weight(system->weights[at(pos.x, pos.y)]);
    int written = 0;
    while (pos.x != move->to.x || pos.y != move->to.y) {
        W2cPoint heading = rules->edition == W2C_CLASSIC_111 ? pos : previous_candidate;
        int prefer = w2c_lordsDirection(heading.x, heading.y, move->to.x, move->to.y);
        uint8_t current = system->terrain[at(pos.x, pos.y)];
        int selected = -1;
        for (int n = 0; n < 8; ++n) {
            int direction = (prefer + preference[n]) % 8;
            int x = pos.x + dx[direction], y = pos.y + dy[direction];
            previous_candidate.x = (int16_t)x;
            previous_candidate.y = (int16_t)y;
            if (x < 0 || x >= W2C_MAP_WIDTH || y < 0 || y >= W2C_MAP_HEIGHT)
                continue;
            size_t i = at(x, y);
            uint8_t next = system->terrain[i];
            if (rules->random_map && (direction & 1) && (!(next & SEA) ||
                terrain_class(system, x, y) == 1))
                continue;
            int16_t w = system->weights[i];
            if (w == UNTOUCHED || w == ILLEGAL || (move->status == 1 && crosses_water(current, next)))
                continue;
            int cost = abs_weight(w);
            if (cost < best || (rules->random_map && selected < 0 && cost == best)) {
                selected = direction;
                best = cost;
            }
        }
        if (written >= W2C_PATH_LENGTH - 2 || selected < 0) {
            move->to = pos;
            return;
        }
        pos.x += dx[selected];
        pos.y += dy[selected];
        move->path[written++] = (uint8_t)selected;
    }
}
