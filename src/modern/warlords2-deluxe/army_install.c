#include "production.h"
#include <string.h>

int16_t w2d_prepareNewArmy(W2DProduction *p, W2DArmy *army, int16_t *index)
{
    W2DArmyMap *map = p->world->map;
    for (*index = 0; *index < p->capacity; ++*index)
        if (map->armies[*index].owner == -1) {
            army->owner = (int8_t)p->world->side;
            army->flags = 1;
            army->bytes14to17[0] &= 0xf0;
            army->bytes14to17[1] &= 1;
            army->bytes14to17[2] = 255;
            army->bytes14to17[3] = 0;
            army->order.x = army->order.y = -1;
            return 1;
        }
    return 0;
}

void w2d_installNewArmy(W2DProduction *p, int16_t index, const W2DArmy *record)
{
    W2DArmyMap *map = p->world->map;
    if (map->army_count <= index)
        map->army_count = (int16_t)(index + 1);
    map->armies[index] = *record;
    if (record->position.x >= 0) {
        unsigned at = 2u * ((unsigned)record->position.y * W2D_MAP_WIDTH + record->position.x) + 1;
        map->tiles[at] |= 0x10;
        const int16_t *camera = p->world->game->camera;
        if (p->current_view == 1 && camera[1] <= record->position.x &&
            record->position.x <= camera[3] && camera[0] <= record->position.y &&
            record->position.y <= camera[2] && !p->world->panel.open_windows && p->draw_square)
            p->draw_square(p->context, record->position);
    }
}

int w2d_installAllyArmy(W2DProduction *p, W2DPoint at, int type, uint8_t strength, uint8_t movement)
{
    W2DArmyMap *map=p->world->map;
    int16_t id=0;
    while (id<p->capacity && map->armies[id].owner!=-1) ++id;
    if (id==p->capacity) return 0;
    W2DArmy *army=map->armies+id;
    if (!w2d_prepareNewArmy(p,army,&id)) return 0;
    army->position=at;
    army->type=(int8_t)type;
    army->byte6=movement;
    army->movement=(int8_t)movement;
    army->bytes8to11[0]=strength;
    memset(army->bytes8to11+1,0,3);
    w2d_installNewArmy(p,id,army);
    return 1;
}

int w2d_isArmyInTransit(const W2DArmy *army)
{
    return (army->position.x==-1 || army->position.x==-2) && army->position.y==-1 &&
           (army->bytes14to17[2]==101 || army->bytes14to17[2]==102);
}

int w2d_isCityVector(const W2DArmy *army)
{
    return army->position.x == -1 && w2d_isArmyInTransit(army);
}
