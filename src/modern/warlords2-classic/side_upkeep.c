#include "turn.h"
#include "search.h"

int16_t w2c_getCityAt(const W2cTurn *turn, W2cPoint tile)
{
    const W2cSearch *map = turn->world->selection->movement->search;
    for (int16_t i = 0; i < map->city_count; ++i) {
        W2cPoint p = map->cities[i].position;
        if ((tile.x == p.x || tile.x == p.x + 1) && (tile.y == p.y || tile.y == p.y + 1))
            return i;
    }
    return -1;
}

int16_t w2c_getNearestCityAt(const W2cTurn *turn, W2cPoint origin, int16_t owner, int16_t visible_only)
{
    W2cSelection *selection = turn->world->selection;
    W2cMovement *movement = selection->movement;
    const W2cSearch *map = movement->search;
    W2cMapDistance metric = movement->distance ? movement->distance : w2c_lordsDistance;
    int16_t best = -1, best_distance = 1000;
    for (int16_t i = 0; i < map->city_count; ++i) {
        W2cPoint p = map->cities[i].position;
        if (map->hidden_map && visible_only) {
            int seen = 0;
            for (int dy = 0; dy < 2 && !seen; ++dy)
                for (int dx = 0; dx < 2 && !seen; ++dx) {
                    W2cPoint corner;
                    corner.x = (int16_t)(p.x + dx);
                    corner.y = (int16_t)(p.y + dy);
                    seen = selection->tile_visible(selection, corner);
                }
            if (!seen)
                continue;
        }
        int16_t distance = metric(origin.x, origin.y, p.x, p.y);
        if (distance < best_distance && (owner == 14 || map->cities[i].owner == owner)) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}

void w2c_countCitiesOwned(W2cTurn *turn)
{
    const W2cSearch *map = turn->world->selection->movement->search;
    for (int i = 0; i < 8; ++i)
        turn->cities_owned[i] = 0;
    for (int i = 0; i < map->city_count; ++i) {
        uint8_t owner = map->cities[i].owner;
        if (owner < 8)
            ++turn->cities_owned[owner];
    }
}

void w2c_repositionCapitol(W2cTurn *turn, int16_t side)
{
    if (side > 7)
        return;
    int active = 0;
    for (int i = 0; i < 8; ++i)
        if (turn->active[i])
            ++active;
    if (active != 1) {
        const W2cMovement *movement = turn->world->selection->movement;
        const W2cCity *cities = movement->search->cities;
        w2c_countCitiesOwned(turn);
        int16_t index = w2c_getCityAt(turn, turn->capitol[side]);
        if (index >= 0) {
            W2cPoint p = cities[index].position;
            uint8_t terrain_id = (uint8_t)movement->map.tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
            if (movement->map.classes[terrain_id] != 10)
                index = -1;
        }
        if (turn->cities_owned[side] && (index < 0 || cities[index].owner != side)) {
            index = w2c_getNearestCityAt(turn, turn->home[side], side, 0);
            if (index >= 0)
                turn->home[side] = cities[index].position;
            return;
        }
    }
    turn->home[side] = turn->capitol[side];
}

void w2c_disembarkCityArmies(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    int side = world->selection->movement->search->current_side;
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *army = &world->armies[i];
        if (army->owner == side && army->flags && w2c_getCityAt(turn, army->position) >= 0)
            army->flags &= (UINT16_MAX ^ 0x1000u);
    }
}

void w2c_updateSiteTiles(W2cTurn *turn, int16_t side)
{
    W2cArmyWorld *world = turn->world;
    if (turn->hide_sites)
        turn->service(turn, W2C_BEGIN_SITE_REDRAW, 0);
    for (int16_t i = 0; i < world->site_count; ++i) {
        const W2cSite *site = &world->sites[i];
        uint8_t tile;
        if (site->type == 1)
            tile = 11;
        else if (!site->rich)
            tile = 12;
        else if (turn->hide_sites && !(site->revealed_to & (1U << side)))
            tile = 9;
        else
            tile = 10;
        unsigned index = (unsigned)site->position.y * W2C_MAP_WIDTH + site->position.x;
        world->tiles[index] = (world->tiles[index] & 0xff00U) | tile;
        if (turn->hide_sites)
            turn->service(turn, W2C_REDRAW_SITE, i);
    }
    if (turn->hide_sites)
        turn->service(turn, W2C_END_SITE_REDRAW, 0);
}
