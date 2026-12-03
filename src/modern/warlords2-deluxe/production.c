#include "production.h"
#include <string.h>

enum {
    OWNER = 21,
    OPTIONS = 22,
    TURNS = 26,
    STRENGTH = 30,
    MOVES = 34,
    UPKEEP = 38,
    BUILD = 44,
    LEFT = 45,
    VECTOR = 49
};

static int16_t read16(const uint8_t *src)
{
    uint16_t value = src[0] | ((uint16_t)src[1] << 8);
    return value <= 32767 ? (int16_t)value : (int16_t)((int32_t)value - 65536);
}

static void send(W2DProduction *p, int16_t code, int16_t index)
{
    if (p->send)
        p->send(p->context, code, index);
}

static void show_order(W2DProduction *p)
{
    send(p, 0x14, p->world->panel.city);
    if (p->refresh_panel)
        p->refresh_panel(p->context);
}

int16_t w2d_findCityProductionSlot(const W2DCityRecord *city, int16_t type)
{
    for (int16_t i = 0; i < 4; ++i)
        if ((int8_t)city->bytes[OPTIONS + i] == type)
            return i;
    return 0;
}

void w2d_applyCityProduction(W2DProduction *p)
{
    W2DVictory *v = p->world;
    W2DCityRecord *city = &v->game->cities[v->panel.city];
    int slot = w2d_findCityProductionSlot(city, v->panel.selected_slot);
    city->bytes[BUILD] = (uint8_t)v->panel.selected_slot;
    city->bytes[LEFT] = city->bytes[TURNS + slot];
    show_order(p);
}

void w2d_chooseCityProduction(W2DProduction *p, int16_t slot)
{
    W2DVictory *v = p->world;
    int16_t type = (int8_t)v->game->cities[v->panel.city].bytes[OPTIONS + slot];
    if (type >= 0 && type != v->panel.selected_slot) {
        v->panel.selected_slot = type;
        w2d_applyCityProduction(p);
    }
}

void w2d_stopCityProduction(W2DProduction *p)
{
    W2DVictory *v = p->world;
    uint8_t *city = v->game->cities[v->panel.city].bytes;
    city[LEFT] = 0;
    city[VECTOR] = city[VECTOR + 1] = 0;
    memset(city + VECTOR + 2, 255, 4);
    city[BUILD] = 255;
    v->panel.selected_slot = -1;
    show_order(p);
}

int16_t w2d_cityProductionInput(W2DProduction *p, int16_t type, int16_t control, uint32_t buttons)
{
    if (p->world->panel.mode != 2)
        return 0;
    if (type == 11 && buttons != 2 && control >= 6 && control <= 9) {
        w2d_chooseCityProduction(p, (int16_t)(control - 6));
        return 1;
    }
    if (type == 9 && control == 9) {
        w2d_stopCityProduction(p);
        return 1;
    }
    return 0;
}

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

int16_t w2d_recruitCityArmy(W2DProduction *p, int16_t index, W2DPoint at, int16_t dest)
{
    W2DCityRecord *city = &p->world->game->cities[index];
    int16_t type = (int8_t)city->bytes[BUILD];
    int slot = w2d_findCityProductionSlot(city, type);
    W2DArmy army = p->scratch;
    int16_t id;
    if (!w2d_prepareNewArmy(p, &army, &id))
        return -1;
    army.position = at;
    army.type = (int8_t)type;
    army.owner = (int8_t)city->bytes[OWNER];
    army.byte6 = army.owner == 15 ? 0 : city->bytes[MOVES + slot];
    army.movement = (int8_t)army.byte6;
    int strength = (int8_t)city->bytes[STRENGTH + slot];
    if (army.owner != 15 && p->strength_bonus) {
        strength += 2;
        if (strength > 9)
            strength = 9;
    }
    army.bytes8to11[0] = (uint8_t)strength;
    army.bytes8to11[1] = (uint8_t)index;
    army.bytes8to11[2] = 0;
    army.bytes8to11[3] = (uint8_t)((int8_t)city->bytes[UPKEEP + slot] / 2);
    city->bytes[LEFT] = 0;
    if (dest != -1) {
        army.position.x = dest < 100 ? -1 : -2;
        army.position.y = -1;
        army.bytes14to17[1] |= (uint8_t)((uint16_t)dest << 1);
        army.bytes14to17[2] = 101;
    }
    send(p, 0x11, id);
    w2d_installNewArmy(p, id, &army);
    return id;
}

int w2d_findOpenCitySquare(const W2DArmyMap *map, const uint8_t *city, W2DPoint *at)
{
    for (int i = 0; i < 4; ++i) {
        W2DPoint square;
        square.x = (int16_t)(read16(city) + (i & 1));
        square.y = (int16_t)(read16(city + 2) + (i >> 1));
        int count = 0;
        for (int j = 0; j < map->army_count; ++j) {
            if (map->armies[j].position.x == square.x && map->armies[j].position.y == square.y) {
                if (++count == 8)
                    break;
            }
        }
        if (count < 8) {
            *at = square;
            return 1;
        }
    }
    return 0;
}

void w2d_rebuildOccupancy(W2DProduction *p)
{
    W2DArmyMap *map = p->world->map;
    W2DAssaultState *game = p->world->game;
    for (unsigned i = 1; i < 2u * W2D_MAP_WIDTH * W2D_MAP_HEIGHT; i += 2)
        map->tiles[i] = (map->tiles[i] & 0xe0) | 15;
    for (int i = map->army_count - 1; i >= 0; --i) {
        const W2DArmy *army = &map->armies[i];
        if (army->position.y < 0)
            continue;
        unsigned at = 2u * ((unsigned)army->position.y * W2D_MAP_WIDTH + army->position.x) + 1;
        map->tiles[at] = (map->tiles[at] & 0xf0) | 0x10 | (army->owner & 15);
    }
    for (int i = game->city_count - 1; i >= 0; --i) {
        const uint8_t *city = game->cities[i].bytes;
        if (city[OWNER] == 15)
            continue;
        for (int j = 0; j < 4; ++j) {
            unsigned at = 2u * ((unsigned)(read16(city + 2) + (j >> 1)) * W2D_MAP_WIDTH + read16(city) +
                                (j & 1)) +
                          1;
            map->tiles[at] = (map->tiles[at] & 0xf0) | (city[OWNER] & 15);
        }
    }
    for (unsigned i = 1; i < 2u * W2D_MAP_WIDTH * W2D_MAP_HEIGHT; i += 2)
        if (!(map->tiles[i] & 0x10))
            map->tiles[i] &= 0xdf;
}

static void advance_city_timer(W2DProduction *p, int16_t index)
{
    --p->world->game->cities[index].bytes[LEFT];
    send(p, 0x14, index);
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

static int vector_destination(const W2DProduction *p, const uint8_t *city)
{
    if (!read16(city + VECTOR)) return -1;
    const W2DAssaultState *game = p->world->game;
    int destination = w2d_getCityAt(game->movement_cities, game->city_count,
                                    read16(city + VECTOR + 2), read16(city + VECTOR + 4));
    return destination < 0 ? 100 + p->world->side : destination;
}

int w2d_standardPlantedAt(const W2DProduction *p, int side, W2DPoint *at)
{
    at->x = at->y = -1;
    if (!p->items || !p->roads || side < 0 || side >= 8) return 0;
    const uint8_t *item = p->items + 29 * side;
    at->x = read16(item + 25);
    at->y = read16(item + 27);
    if (item[22] == 1 && at->x >= 0 && at->x < W2D_MAP_WIDTH &&
        at->y >= 0 && at->y < W2D_MAP_HEIGHT &&
        (p->roads[(unsigned)at->y * W2D_MAP_WIDTH + at->x] & 0x40))
        return 1;
    at->x = at->y = -1;
    return 0;
}

static void cancel_unplanted_standard_orders(W2DProduction *p)
{
    W2DPoint at;
    if (!p->items || !p->roads || w2d_standardPlantedAt(p, p->world->side, &at)) return;
    W2DAssaultState *game = p->world->game;
    for (int i = 0; i < game->city_count; ++i) {
        uint8_t *city = game->cities[i].bytes;
        if (city[OWNER] == p->world->side && read16(city + VECTOR + 2) == -2) {
            city[VECTOR] = 0;
            city[VECTOR + 1] = 0;
        }
    }
}

static int can_vector_army_land(const W2DArmyMap *map, const W2DArmy *army, W2DPoint at)
{
    if (army->type<0 || army->type>=29) return 0;
    if (map->type_transport[army->type]) return 1;
    unsigned tile=2u*((unsigned)at.y*W2D_MAP_WIDTH+at.x);
    unsigned terrain=map->finder->table.tile_classes[map->tiles[tile]];
    return map->finder->table.class_costs[terrain]>=1;
}

static int standard_has_space(const W2DProduction *p, W2DPoint *at, int *blocked)
{
    if (!w2d_standardPlantedAt(p, p->world->side, at)) return 0;
    const W2DArmyMap *map = p->world->map;
    int count = 0;
    for (int i = map->army_count; i-- > 0;) {
        const W2DArmy *army = map->armies + i;
        if (army->position.x != at->x || army->position.y != at->y) continue;
        if (army->owner != p->world->side) *blocked = 1;
        if (++count == 8) return 0;
    }
    if (*blocked) return 0;
    const W2DAssaultState *game = p->world->game;
    int city = w2d_getCityAt(game->movement_cities, game->city_count, at->x, at->y);
    return city < 0 || game->cities[city].bytes[OWNER] == p->world->side;
}

static void arrive_vectored_army(W2DProduction *p, int16_t index, int *standard_blocked)
{
    const W2DVictory *world=p->world;
    W2DArmyMap *map=world->map;
    W2DArmy *army=map->armies+index;
    int destination=army->bytes14to17[1]>>1;
    int origin=(int8_t)army->bytes8to11[1];
    W2DPoint at;
    int standard = army->position.x == -2;
    int space = standard ? standard_has_space(p, &at, standard_blocked) :
        destination < world->game->city_count &&
        world->game->cities[destination].bytes[OWNER] == world->side &&
        w2d_findOpenCitySquare(map, world->game->cities[destination].bytes, &at);
    if (space && can_vector_army_land(map,army,at)) {
        army->position=at;
        army->bytes14to17[0]&=0xf0;
        army->bytes14to17[1]&=1;
        army->bytes14to17[2]=255;
        if (world->player_levels[world->side])
            w2d_installNewArmy(p,index,army);
    } else if (origin>=0 && origin<world->game->city_count && destination!=origin) {
        army->position.x=-1;
        army->bytes14to17[1]=(army->bytes14to17[1]&1)|(uint8_t)(origin<<1);
        army->bytes14to17[2]=101;
    } else {
        send(p,0x12,index);
        w2d_clearArmyRecord(army);
        return;
    }
    send(p,0x13,index);
}

void w2d_advanceComputerProductionTimers(W2DProduction *p)
{
    const W2DVictory *world = p->world;
    cancel_unplanted_standard_orders(p);
    int standard_blocked = p->initial_standard_block;
    for (int16_t i=world->map->army_count; i-- > 0;) {
        W2DArmy *army=world->map->armies+i;
        if (army->owner!=world->side || !w2d_isArmyInTransit(army)) continue;
        if (army->bytes14to17[2]==102) arrive_vectored_army(p,i,&standard_blocked);
        else {
            army->bytes14to17[2]=102;
            send(p,0x13,i);
        }
    }
    for (int16_t i = 0; i < world->game->city_count; ++i) {
        const uint8_t *city = world->game->cities[i].bytes;
        if (city[OWNER] != world->side || (int8_t)city[LEFT] <= 0)
            continue;
        advance_city_timer(p, i);
        if (!city[LEFT] && world->game->gold[world->side] > 0) {
            W2DPoint at={0,0};
            int destination=vector_destination(p,city);
            if (destination>=0 || w2d_findOpenCitySquare(world->map,city,&at))
                w2d_recruitCityArmy(p,i,at,(int16_t)destination);
        }
    }
}

int16_t w2d_runLocalCityProduction(W2DProduction *p, int16_t game_turn)
{
    W2DVictory *v = p->world;
    W2DAssaultState *g = v->game;
    W2DArmyMap *m = v->map;
    int16_t total = 0;
    if (v->side < 0 || v->side >= 8 || v->player_levels[v->side] != 0 || g->city_count < 0 ||
        g->city_count > 100 || p->capacity < 0 || p->capacity > 1000 || m->army_count < 0 ||
        m->army_count > p->capacity)
        return -1;
    if (!v->show_ui || game_turn <= 1)
        return 0;
    int free_records = 0, due = 0;
    int arrivals = 0;
    W2DPoint standard;
    int planted = w2d_standardPlantedAt(p,v->side,&standard);
    for (int j = 0; j < p->capacity; ++j) {
        W2DArmy *a = &m->armies[j];
        if (a->owner == -1)
            ++free_records;
        if (j < m->army_count && a->owner == v->side && a->position.x < 0 && a->position.y == -1 &&
            (a->bytes14to17[2] == 101 || a->bytes14to17[2] == 102)) {
            if (!w2d_isArmyInTransit(a)) return -1;
            if (a->position.x == -2 && (!p->items || !p->roads || !g->movement_cities)) return -1;
            if (a->bytes14to17[2] == 102 && (!m->finder || !m->type_transport)) return -1;
            arrivals += a->bytes14to17[2] == 102;
        }
    }
    for (int i = 0; i < g->city_count; ++i) {
        uint8_t *city = g->cities[i].bytes;
        if (city[OWNER] != v->side)
            continue;
        int vector=read16(city + VECTOR);
        if (vector && (!g->movement_cities ||
            (vector_destination(p,city) >= 100 && (!p->items || !p->roads)))) return -1;
        if (city[LEFT] == 1 && g->gold[v->side] > 0) {
            W2DPoint at;
            if ((vector && (read16(city+VECTOR+2)!=-2 || planted)) || w2d_findOpenCitySquare(m, city, &at))
                ++due;
        }
    }
    /* A full DOS roster makes the original report dereference a failed allocation. */
    if (due > free_records || arrivals+due>100)
        return -1;
    cancel_unplanted_standard_orders(p);
    int standard_blocked = p->initial_standard_block;
    for (int16_t i=m->army_count; i-- > 0;) {
        W2DArmy *army=m->armies+i;
        if (army->owner!=v->side || !w2d_isArmyInTransit(army)) continue;
        if (army->bytes14to17[2]==101) {
            army->bytes14to17[2]=102;
            send(p,0x13,i);
            continue;
        }
        int destination=army->bytes14to17[1]>>1;
        arrive_vectored_army(p,i,&standard_blocked);
        if (army->position.x>=0) {
            W2DProductionReport *report=&p->reports[total++];
            report->kind=0;
            report->army=i;
            report->city=(int8_t)army->bytes8to11[1];
            report->unit_type=army->type;
            report->destination=(int16_t)destination;
        }
    }
    for (int16_t i = 0; i < g->city_count; ++i) {
        W2DCityRecord *city = &g->cities[i];
        if (city->bytes[OWNER] != v->side || (int8_t)city->bytes[LEFT] <= 0)
            continue;
        advance_city_timer(p, i);
        if (city->bytes[LEFT] == 0 && g->gold[v->side] > 0) {
            W2DPoint at={0,0};
            int16_t destination=(int16_t)vector_destination(p,city->bytes);
            if (destination>=0 || w2d_findOpenCitySquare(m, city->bytes, &at)) {
                W2DProductionReport *report = &p->reports[total++];
                report->kind = destination>=0 ? 1 : 2;
                report->city = i;
                report->destination = destination;
                report->army = w2d_recruitCityArmy(p, i, at, destination);
                report->unit_type = m->armies[report->army].type;
            }
        }
    }
    p->report_count = total;
    for (int i = 0; i < total; ++i) {
        if (p->reports[i].kind==0) continue;
        int16_t index = p->reports[i].city;
        W2DCityRecord *city = &g->cities[index];
        int slot = w2d_findCityProductionSlot(city, (int8_t)city->bytes[BUILD]);
        city->bytes[LEFT] = city->bytes[TURNS + slot];
        send(p, 0x14, index);
    }
    if (total)
        w2d_rebuildOccupancy(p);
    return total;
}
