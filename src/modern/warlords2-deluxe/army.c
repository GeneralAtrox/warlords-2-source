#include "army.h"
#include <stddef.h>

static unsigned tile_offset(int x, int y)
{
    return 2u * ((unsigned)y * W2D_MAP_WIDTH + x);
}

static int16_t add_word(int16_t value, int delta)
{
    uint16_t bits = (uint16_t)((int32_t)value + delta);
    return (int16_t)(bits <= INT16_MAX ? (int32_t)bits : (int32_t)bits - 65536);
}

void w2d_buildArmyRoutePreview(W2DArmyRoute *route, W2DPoint from, const uint8_t *directions)
{
    static const int8_t dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    route->length = 0;
    while (route->length < W2D_PATH_LENGTH && directions[route->length] != W2D_PATH_END) {
        unsigned direction = directions[route->length];
        from.x = add_word(from.x, dx[direction]);
        from.y = add_word(from.y, dy[direction]);
        route->points[route->length++] = from;
    }
    route->index = 0;
    route->end = from;
}

W2DArmy *w2d_clearVacatedArmyTile(W2DArmyMap *map, int16_t x, int16_t y)
{
    /* DOS scans down, retaining the last match. Ascending order can stop at the first. */
    for (int i = 0; i < map->army_count; ++i) {
        W2DArmy *army = &map->armies[i];
        if (army->position.x == x && army->position.y == y) return army;
    }
    map->tiles[tile_offset(x, y) + 1] &= 0xcf;
    return NULL;
}

void w2d_relocateSelectedArmies(W2DArmyMap *map, int16_t x, int16_t y)
{
    if (!map->selected) return;
    W2DPoint old = map->selected->position;
    if (map->map_update) map->visit_view(map->context, W2D_BEGIN_MAP_UPDATE, 0, 0, 2);
    if (map->group_mode) {
        for (int i = 7; i >= 0; --i) {
            if (map->group[i]) {
                map->group[i]->position.x = x;
                map->group[i]->position.y = y;
            }
        }
    }
    map->selected->position.x = x;
    map->selected->position.y = y;
    if (map->finder->world.computer_controlled)
        map->visit_view(map->context, W2D_COMPUTER_MOVE, x, y, 0);
    w2d_clearVacatedArmyTile(map, old.x, old.y);
    map->route.index = add_word(map->route.index, 1);
    if (map->visit_view(map->context, W2D_QUERY_MAP_SQUARE, map->selected->position.x, map->selected->position.y, 0))
        map->visit_view(map->context, W2D_DRAW_MAP_SQUARE, map->selected->position.x, map->selected->position.y, 1);
    if (map->visit_view(map->context, W2D_QUERY_SECOND_VIEW, x, y, 0))
        map->visit_view(map->context, W2D_DRAW_SECOND_VIEW, x, y, 1);
    if (map->map_update) map->visit_view(map->context, W2D_END_MAP_UPDATE, 0, 0, 0);
}

void w2d_finishArmyMoveTile(W2DArmyMap *map, int16_t status, int16_t bonus)
{
    W2DPoint at = map->selected->position;
    if (status == 1) {
        int16_t sea, land;
        w2d_terrainInfo(map->finder->frame->terrain[at.x][at.y], &sea, &land);
        if ((bonus & 8) && land && !sea) {
            for (int i = 7; i >= 0; --i) {
                W2DArmy *army = map->group[i];
                if (army && (army->flags & 0x1000)) {
                    army->flags &= 0xefff;
                    army->movement = 0;
                    map->water_change = 2;
                }
            }
        } else if ((bonus & 32) && sea && !land) {
            int has_transport = 0;
            for (int i = 7; i >= 0; --i) {
                W2DArmy *army = map->group[i];
                if (army && map->type_transport[army->type]) has_transport = 1;
            }
            for (int i = 7; i >= 0; --i) {
                W2DArmy *army = map->group[i];
                if (army && !(army->flags & 0x1000) && !map->type_transport[army->type] &&
                    !(has_transport && army->type == 28)) {
                    army->flags |= 0x1000;
                    army->movement = 0;
                    map->water_change = 1;
                }
            }
        }
    }
    uint8_t *owner = &map->tiles[tile_offset(at.x, at.y) + 1];
    *owner = (*owner & 0xf0) | 0x10 | (map->finder->world.side & 15);
}

int16_t w2d_getRuinAt(const W2DRuin *ruins, int16_t count, int16_t x, int16_t y)
{
    for (int16_t i = 0; i < count; ++i)
        if (ruins[i].position.x == x && ruins[i].position.y == y) return i;
    return -1;
}

int16_t w2d_canUseLastArmyMove(const W2DArmyMap *map, int16_t points)
{
    if (!map->selected || points != 1) return 0;
    W2DPoint at = map->selected->position;
    const W2DTerrainTable *table = &map->finder->table;
    unsigned cell = tile_offset(at.x, at.y);
    if (table->tile_classes[map->tiles[cell]] == 11) {
        int16_t ruin = w2d_getRuinAt(map->ruins, map->ruin_count, at.x, at.y);
        if (ruin >= 0 && (map->ruins[ruin].kind == 1 || !(map->tiles[cell + 1] & 64))) return 1;
    }
    for (int x = at.x-1; x <= at.x+1; ++x) {
        for (int y = at.y-1; y <= at.y+1; ++y) {
            if (x < 0 || x >= W2D_MAP_WIDTH || y < 0 || y >= W2D_MAP_HEIGHT) continue;
            unsigned i = tile_offset(x, y);
            int flags = map->tiles[i + 1];
            if (table->tile_classes[map->tiles[i]] == 10 ||
                ((flags & 16) && (flags & 15) != map->finder->world.side) ||
                (map->finder->world.map_flags[i/2] & 31)) return 1;
        }
    }
    return 0;
}

void w2d_finishLocalArmyOrder(W2DArmyMap *map)
{
    if (!map->selected)
        return;
    if (map->group_mode) {
        for (int i = 0; i < 8; ++i) {
            W2DArmy *army = map->group[i];
            if (army && army->position.x != -1)
                army->flags |= 0x40;
        }
    } else if (map->selected->position.x != -1) {
        map->selected->flags |= 0x40;
    }
    map->route.length = 0;
    map->selected = NULL;
}
