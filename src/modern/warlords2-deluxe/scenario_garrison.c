#include "scenario_garrison.h"
#include "saved_player.h"
#include "deluxe.h"
#include <stdlib.h>
#include <string.h>

static void put16(uint8_t *p, int value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((uint16_t)value >> 8);
}

static W2DPoint point(const uint8_t *p)
{
    W2DPoint at;
    at.x = w2d_savedWord(p);
    at.y = w2d_savedWord(p + 2);
    return at;
}

static int standing_city(const W2DScenario *s, const uint8_t *city)
{
    W2DPoint at = point(city);
    return s->state[0x710 + s->tiles[2u * (112u * at.y + at.x)]] == 10;
}

int w2d_findNearestCityInRegion(const W2DScenario *s, W2DPoint origin, unsigned region)
{
    int best = -1, nearest = 1000;
    for (int i = w2d_savedWord(s->state + 0x157b); i-- > 0;) {
        const uint8_t *city = s->state + 0x157d + 65*i;
        if (city[47] != region || !standing_city(s,city)) continue;
        W2DPoint at = point(city);
        int d = w2d_lordsDistance(origin.x,origin.y,at.x,at.y);
        if (d < nearest) {
            nearest = d;
            best = i;
        }
    }
    return best;
}

static void initial_visibility(W2DScenario *s, W2DScenarioPosition *pos)
{
    int hidden = w2d_savedWord(s->state + 0x124);
    memset(pos->visibility, hidden ? 0 : 255, sizeof(pos->visibility));
    memset(pos->dirty,255,sizeof(pos->dirty));
    for (unsigned i = 0; i < 17472; ++i) s->roads[i] = (s->roads[i] | 32) & 127;
    /* Every side already sees every square on a revealed map. */
    if (!hidden) return;
    for (int i = 0; i < w2d_savedWord(s->state + 0x157b); ++i) {
        uint8_t *c = s->state + 0x157d + 65*i;
        if (c[21] > 7) continue;
        W2DPoint at = point(c);
        for (int y = at.y - 2; y <= at.y + 3; ++y)
            for (int x = at.x - 2; x <= at.x + 3; ++x)
                if (x >= 0 && x < 112 && y >= 0 && y < 156)
                    pos->visibility[112u*y + x] |= (uint8_t)(1u << c[21]);
    }
}

static void assign_regions(W2DScenario *s, uint32_t *seed)
{
    uint8_t *g = s->state;
    int n = w2d_savedWord(g + 0x157b), humans = 0, computers = 0;
    W2DPoint origin[8];
    uint8_t active[8] = {0};
    W2DCity cities[100];
    for (int i = 0; i < n; ++i) cities[i].position = point(g + 0x157d + 65*i);
    for (int i = 8; i-- > 0;) {
        if (!w2d_savedWord(g + 0x137 + 2*i)) continue;
        active[i] = w2d_savedWord(g + 0xd0 + 2*i) != 0;
        humans += !active[i];
        computers += active[i];
        origin[i] = point(g + 0x189 + 20*i);
        int city = w2d_getCityAt(cities,(int16_t)n,origin[i].x,origin[i].y);
        if (city >= 0) g[0x157d + 65*city + 47] = (uint8_t)i;
    }
    if (!computers && humans) {
        int excluded = -1, highest = 0;
        for (int i = 8; i-- > 0;) {
            if (!w2d_savedWord(g + 0x137 + 2*i)) continue;
            active[i] = 1;
            int roll = w2d_scenarioDice(seed,1,100,0);
            if (excluded < 0 || roll > highest) {
                excluded = i;
                highest = roll;
            }
        }
        active[excluded] = 0;
    }
    int side = 7;
    while (side >= 0 && !active[side]) --side;
    while (side >= 0) {
        int best = w2d_findNearestCityInRegion(s,origin[side],15);
        if (best < 0) break;
        g[0x157d + 65*best + 47] = (uint8_t)side;
        origin[side] = w2d_scenarioDice(seed,1,10,-1) < 5 ? point(g + 0x189 + 20*side) : cities[best].position;
        do side = (side + 1) % 8; while (!active[side]);
    }
    for (int i = 0; i < 8; ++i) {
        put16(g + 0x10e3 + 2*i,0);
        put16(g + 0x10f3 + 2*i,-1);
    }
}

int w2d_bestCityProductionType(const W2DCityRecord *city, int mode, const uint8_t traits[29][6], int advantage)
{
    static const int time_weight[] = {0,10,10,5,5,5,10};
    static const int strength_weight[] = {0,4,10,10,10,10,1};
    static const int move_weight[] = {0,1,1,1,1,1,10};
    const uint8_t *c = city->bytes;
    int best = -1, best_score = 0;
    if (mode < 0 || mode > 6) return -1;
    for (int slot = 4; slot-- > 0;) {
        int type = (int8_t)c[22+slot];
        if (type < 0 || type >= 29 || (mode == 4 && !traits[type][0])) continue;
        int time = (int8_t)c[26+slot], strength = (int8_t)c[30+slot] + (advantage ? 2 : 0);
        if (strength > 9) strength = 9;
        if (traits[type][5] == 1) strength += 2;
        if (mode != 6 && strength < 3) ++time;
        if (time > 10) time = 10;
        int score = (10-time)*time_weight[mode] + strength*strength_weight[mode] +
                    (int8_t)c[34+slot]*move_weight[mode]/2;
        if (score > best_score) {
            best_score = score;
            best = type;
        }
    }
    return best;
}

int w2d_chooseGarrisonProduction(W2DCityRecord *city, int mode, const uint8_t traits[29][6], int advantage)
{
    uint8_t *c=city->bytes;
    int best=w2d_bestCityProductionType(city,mode,traits,advantage);
    if (best >= 0) {
        int slot = w2d_findCityProductionSlot(city,(int16_t)best);
        c[44] = (uint8_t)best;
        c[45] = c[26+slot];
        put16(c + 49,0);
    }
    return best >= 0;
}

static void garrisons(W2DScenario *s, W2DProduction *p, W2DScenarioPosition *pos, uint32_t *seed)
{
    static const int table[] = {1,6,2,3};
    uint8_t traits[29][6];
    w2d_buildArmyMovementAttributes(s->units,traits);
    W2DAssaultState *game = p->world->game;
    int neutral_mode = w2d_savedWord(s->state + 0x11a);
    int advantage = w2d_savedWord(s->state + 0xf0 + 2*p->world->side);
    for (int i = game->city_count; i-- > 0;) {
        W2DCityRecord *city = game->cities+i;
        uint8_t *c = city->bytes;
        if (!standing_city(s,c)) continue;
        int fallback = c[21] == 15 && !neutral_mode;
        if (!fallback) {
            int mode = c[21] == 15 ? w2d_scenarioDice(seed,1,4,(int16_t)(neutral_mode-2)) : 3;
            if (mode > 3) mode = 3;
            int units = w2d_savedWord(s->state + 0x128) ? w2d_scenarioDice(seed,1,4,0) : 1;
            while (units-- > 0) {
                if (!w2d_chooseGarrisonProduction(city,table[mode],traits,advantage)) {
                    fallback = 1;
                    break;
                }
                p->strength_bonus = c[21] == 15 ? 0 : w2d_savedWord(s->state + 0xf0 + 2*c[21]);
                memset(&p->scratch,0,sizeof(p->scratch));
                if (pos->army_input) pos->army_input(pos->context,&p->scratch,0);
                if (w2d_recruitCityArmy(p,(int16_t)i,point(c),-1) >= 0) {
                    c[44] = 255;
                    c[45] = 0;
                }
            }
        }
        if (fallback) {
            int16_t index;
            W2DArmy army = {0};
            if (pos->army_input) pos->army_input(pos->context,&army,1);
            if (w2d_prepareNewArmy(p,&army,&index)) {
                army.owner = 15;
                army.type = 11;
                army.position = point(c);
                army.bytes8to11[0] = 1;
                w2d_installNewArmy(p,index,&army);
            }
        }
    }
}

void w2d_setInitialDiplomacy(uint8_t *g)
{
    for (int i = 0; i < 64; ++i)
        g[0x153b+i] = (g[0x153b+i] & 0xc0) | (w2d_savedWord(g + 0x11c) ? 0 : 10);
}

void w2d_setScenarioTurnOrder(uint8_t *g, uint32_t *seed)
{
    uint8_t *order = g + 0x163;
    for (int i = 0; i < 8; ++i) put16(order + 2*i,i);
    if (w2d_savedWord(g + 0x122)) {
        for (int i = 0; i < 20; ++i) {
            int a = w2d_scenarioDice(seed,1,8,-1);
            int b = w2d_scenarioDice(seed,1,8,-1);
            int side = w2d_savedWord(order + 2*b);
            put16(order + 2*b,w2d_savedWord(order + 2*a));
            put16(order + 2*a,side);
        }
    }
    put16(g + 0x173,0);
}

static int first_side(uint8_t *g, int n, uint32_t *seed)
{
    uint8_t owners[8] = {0};
    for (int i = 0; i < n; ++i) {
        unsigned owner = g[0x157d + 65*i + 21];
        if (owner < 8) owners[owner] = 1;
    }
    for (int side = 0; side < 8; ++side)
        if (w2d_savedWord(g + 0x137 + 2*side) && !owners[side]) return 0;
    w2d_setScenarioTurnOrder(g,seed);
    for (int i = 0; i < 8; ++i) {
        int side = w2d_savedWord(g + 0x163 + 2*i);
        if (w2d_savedWord(g + 0x137 + 2*side)) {
            put16(g + 0x110,side);
            put16(g + 0x173,i+1);
            if (i == 7) put16(g + 0x118,1);
            return 1;
        }
    }
    return 0;
}

int w2d_completeScenarioWorld(W2DScenario *s, W2DArmy *armies, W2DScenarioPosition *pos, uint32_t *seed)
{
    uint8_t *g = s->state;
    int n = w2d_savedWord(g + 0x157b), side = w2d_savedWord(g + 0x110);
    int neutral = w2d_savedWord(g + 0x11a);
    if (side < 0 || side >= 8 || n < 1 || n > 100 || neutral < 0 || neutral > 3) return 0;
    W2DProduction *p = (W2DProduction *)calloc(1,sizeof(*p));
    W2DAssaultState game = {0};
    W2DArmyMap map = {0};
    W2DVictory world = {0};
    if (!p) return 0;
    p->world = &world;
    p->capacity = 1000;
    world.game = &game;
    world.map = &map;
    world.side = (int16_t)side;
    game.cities = (W2DCityRecord *)(g + 0x157d);
    game.city_count = (int16_t)n;
    map.armies = armies;
    map.army_count = w2d_savedWord(g + 0x181);
    map.tiles = s->tiles;
    initial_visibility(s,pos);
    assign_regions(s,seed);
    garrisons(s,p,pos,seed);
    put16(g + 0x181,map.army_count);
    free(p);
    if (w2d_savedWord(g + 0x124)) {
        for (int i = 0; i < 8; ++i)
            if (!w2d_savedWord(g + 0xd0 + 2*i)) { side = i; break; }
    }
    W2DPoint centre = point(g + 0x189 + 20*side);
    if (centre.x < 5) centre.x = 4;
    if (centre.y < 5) centre.y = 4;
    if (centre.x > 106) centre.x = 107;
    if (centre.y > 150) centre.y = 151;
    put16(g + 0x175,centre.y - 4);
    put16(g + 0x177,centre.x - 4);
    put16(g + 0x179,centre.y + 4);
    put16(g + 0x17b,centre.x + 4);
    put16(g + 0x17d,centre.x);
    put16(g + 0x17f,centre.y);
    for (unsigned i = 0; i < 17472; ++i) {
        s->tiles[2u*i + 1] &= 0xdf;
        s->roads[i] &= 0xbf;
    }
    for (int i = 0; i < 8; ++i) put16(g + 0x10e3 + 2*i,w2d_scenarioDice(seed,1,8,0));
    w2d_setInitialDiplomacy(g);
    return first_side(g,n,seed);
}
