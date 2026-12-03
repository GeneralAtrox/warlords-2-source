#include "computer_cities.h"
#include <stdlib.h>

static int terrain_at(const W2DSavedCitySession *s, W2DPoint point)
{
    unsigned cell=(unsigned)point.y*W2D_MAP_WIDTH+(unsigned)point.x;
    return s->map.finder->table.tile_classes[s->map.tiles[2u*cell]];
}

/* The original prioritizes a different square and retains the highest army
   index on equal distances. A successful search advances the shared cursor. */
int16_t w2d_findNextStandingArmy(const W2DArmyMap *map, int16_t side, W2DPoint *cursor)
{
    int16_t chosen=-1;
    int best_distance=10000;
    for (int i=map->army_count; i-- > 0;) {
        const W2DArmy *army=map->armies+i;
        if (army->owner!=side || army->position.x<0 || !(army->flags&1) || (army->flags&0x240)) continue;
        int distance=abs(army->position.x-cursor->x)+abs(army->position.y-cursor->y);
        if (distance==0) distance=9000;
        if (distance<best_distance) {
            chosen=(int16_t)i;
            best_distance=distance;
        }
    }
    if (chosen>=0) *cursor=map->armies[chosen].position;
    return chosen;
}

void w2d_markFlyerProduction(const W2DSavedCitySession *s, W2DComputerPlan *plan)
{
    for (int i=s->game.city_count; i-- > 0;) {
        if (terrain_at(s,s->game.movement_cities[i].position)!=10) continue;
        uint8_t *flags=plan->bytes+0x11e+i;
        *flags&=0xfd;
        for (int slot=4; slot-- > 0;) {
            int type=(int8_t)s->game.cities[i].bytes[22+slot];
            if (type>=0 && s->player->attributes[type][0]) {
                *flags|=2;
                break;
            }
        }
    }
}

int16_t w2d_findNearbyNeutralCities(const W2DSavedCitySession *s, int16_t origin, uint8_t nearby[6], uint8_t distances[6])
{
    const W2DSavedPlayer *player=s->player;
    const W2DComputerPlan *plan=player->plans+s->world.side;
    const uint8_t *routes=player->city_routes+6*origin;
    int16_t total=0;
    for (int i=0; i<6; ++i) {
        if (nearby) nearby[i]=255;
        if (distances) distances[i]=0;
        int city=routes[i];
        if (city==255 || city==w2d_savedWord(plan->bytes+0x46)) continue;
        if (terrain_at(s,s->game.movement_cities[city].position)!=10 || s->game.cities[city].bytes[21]!=15) continue;
        if (total && i>=2 && routes[600+i]>=20) continue;
        if (nearby) nearby[i]=(uint8_t)city;
        if (distances) distances[i]=routes[600+i];
        ++total;
    }
    return total;
}

int w2d_processStandingArmyOrders(W2DSavedCitySession *s)
{
    W2DSavedPlayer *player=s->player;
    if (!player || player->turn_dialog!=W2D_COMPUTER_HERO_ORDERED) return 0;
    int16_t side=s->world.side;
    const W2DComputerPlan *plan=player->plans+side;
    /* Fog searches, marked explorers, pending assault groups, standing
       destinations and an idle field unit each invoke additional handlers. */
    if (w2d_savedWord(player->state+0x124) || w2d_savedWord(plan->bytes)) return 0;
    for (int i=0; i<s->map.army_count; ++i) {
        const W2DArmy *army=s->map.armies+i;
        if (army->owner!=side || army->position.x==-1) continue;
        if (army->flags&0x100) return 0;
        if (army->position.x>=0 && (army->flags&1) && !(army->flags&0x40) &&
            army->order.x>=0 && army->movement>=2) return 0;
        if (army->movement>=(int8_t)army->byte6 && terrain_at(s,army->position)!=10) {
            int task=army->bytes14to17[0]&15;
            if (task==1 || (!(army->flags&0x20) && task==0)) return 0;
        }
    }
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *army=s->map.armies+i;
        if (army->owner!=side || army->position.x==-1) continue;
        army->flags&=0xfdff;
        if (army->movement<2) army->flags|=0x200;
    }
    int16_t army;
    while ((army=w2d_findNextStandingArmy(&s->map,side,&player->standing_cursor))>=0)
        s->map.armies[army].flags|=0x200;
    player->turn_dialog=W2D_COMPUTER_STANDING_ORDERS;
    return 1;
}

static void write_word(uint8_t *p, unsigned n)
{
    p[0]=(uint8_t)n;
    p[1]=(uint8_t)(n>>8);
}

int w2d_evaluateComputerCities(W2DSavedCitySession *s)
{
    W2DSavedPlayer *player=s->player;
    if (!player || player->turn_dialog!=W2D_COMPUTER_STANDING_ORDERS || w2d_savedWord(player->state+0x124)) return 0;
    int side=s->world.side;
    W2DComputerPlan *plan=player->plans+side;
    uint8_t *p=plan->bytes;
    for (int i=0; i<s->game.city_count; ++i) {
        if (s->game.cities[i].bytes[21]==side && !(p[0x11e+i]&4)) return 0;
        for (int j=0; j<4; ++j) {
            int type=(int8_t)s->game.cities[i].bytes[22+j];
            if (type < -1 || type>=29) return 0;
        }
        for (int j=0; j<6; ++j) {
            unsigned index=player->city_routes[6*i+j];
            if (index!=255 && index>=(unsigned)s->game.city_count) return 0;
        }
    }
    w2d_markFlyerProduction(s,plan);
    int counts[4]={0,0,0,0};
    for (int i=s->game.city_count; i-- > 0;) {
        int owner=s->game.cities[i].bytes[21];
        if (terrain_at(s,s->game.movement_cities[i].position)==10) {
            if (owner==side) {
                ++counts[0];
                ++p[0xba+i];
                if (!p[0x56+i]) p[0x56+i]=1;
                continue;
            }
            ++counts[owner==15 ? 2 : 1];
            if (p[0x11e+i]&1) ++counts[3];
        }
        p[0x56+i]=p[0xba+i]=0;
    }
    for (int i=0; i<4; ++i) write_word(p+2*(i+1),(unsigned)counts[i]);
    if (counts[0]) {
        for (int i=s->game.city_count; i-- > 0;) {
            uint8_t *posture=p+0x56+i;
            if (*posture==8 && counts[3] && w2d_savedWord(p+0x24)<5 && (p[0x11e+i]&2)) *posture=11;
            if (*posture==1) *posture=w2d_findNearbyNeutralCities(s,(int16_t)i,NULL,NULL) ? 3 : 5;
        }
        write_word(p,(unsigned)w2d_savedWord(p)+1u);
    }
    player->turn_dialog=W2D_COMPUTER_NEUTRAL_ORDERS;
    return 1;
}
