#ifndef WARLORDS2_DELUXE_COMPUTER_HERO_INTERNAL_H
#define WARLORDS2_DELUXE_COMPUTER_HERO_INTERNAL_H
#include "computer_hero.h"
#include "saved_player.h"

static inline int cell(W2DPoint p) { return (p.y*W2D_MAP_WIDTH+p.x); }

static inline int terrain(const W2DSavedCitySession *s,W2DPoint p)
{
    return s->map.finder->table.tile_classes[s->map.tiles[2u*cell(p)]];
}

#endif
