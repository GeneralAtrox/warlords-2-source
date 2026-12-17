#include "saved_player.h"
#include "tutorial.h"
#include <stdlib.h>
#include <string.h>

/* Original initialized terrain costs in all six executables. */
static const int16_t terrain_costs[12] = {1, 1, 1, 2, 4, 6, 0, 2, 5, 2, 1, 2};

void w2d_freeSavedPlayer(W2DSavedPlayer *p)
{
    if (p) {
        free(p->finder.frame);
        free(p->roads);
        free(p->visibility);
        free(p->plans);
        free(p->state);
        free(p);
    }
}

static int16_t text_map_view(void *ctx, W2DArmyMapEvent event, int16_t x, int16_t y, int16_t value)
{
    (void)ctx;
    (void)event;
    (void)x;
    (void)y;
    (void)value;
    return 0;
}

static int usable_map(const W2DSavedCitySession *s)
{
    const uint8_t *g = s->player->state;
    int ruins = w2d_savedWord(g + 0x80f);
    if (ruins < 0 || ruins > 40 || s->levels[s->world.side])
        return 0;
    for (unsigned i = 0; i < 17472u; ++i) {
        unsigned kind = g[0x710 + s->map.tiles[i * 2]];
        /* The original probes before the map segment for cities on its northern edge. */
        if (kind >= 12 || (kind == 10 && i <= 112))
            return 0;
    }
    for (int i = 0; i < s->game.city_count; ++i)
        if (s->game.movement_cities[i].position.y == 0)
            return 0;
    for (int i = 0; i < s->map.army_count; ++i) {
        const W2DArmy *a = &s->map.armies[i];
        if (a->position.x >= 0 && a->position.y < 0)
            return 0;
        if (a->position.y >= 0 &&
            (a->type < 0 || a->type > 28 || (a->owner != 15 && (a->owner < 0 || a->owner > 7))))
            return 0;
    }
    return 1;
}

int w2d_buildArmyMovementAttributes(const uint8_t records[29][62], uint8_t attributes[29][6])
{
    uint8_t seen[29] = {0};
    static const uint8_t offsets[] = {54, 56, 58, 60, 48, 52};
    for (int i = 0; i < 29; ++i) {
        int id = w2d_savedWord(records[i]);
        if (id < 0 || id >= 29 || seen[id])
            return 0;
        seen[id] = 1;
        for (int j = 0; j < 6; ++j)
            attributes[id][j] = records[i][offsets[j]];
    }
    return 1;
}

int w2d_bindArmySet(W2DSavedCitySession *s, const uint8_t records[29][62])
{
    W2DSavedPlayer *p = s->player;
    uint8_t submitted[29][6];
    if (!p || !p->roads || !usable_map(s) || !w2d_buildArmyMovementAttributes(records, submitted))
        return 0;
    W2DPathfinder *f = &p->finder;
    if (!f->frame)
        f->frame = (W2DMovementFrame *)calloc(1, sizeof(*f->frame));
    if (!f->frame)
        return 0;
    memcpy(p->attributes, submitted, sizeof(submitted));
    for (int i = 0; i < 29; ++i) {
        const uint8_t *record = records[i];
        int id = w2d_savedWord(record);
        W2DUnitBonuses *unit = &p->battle_units[id];
        for (int terrain = 0; terrain < 4; ++terrain) {
            unit->personal[terrain] = w2d_savedWord(record + 32 + 2*terrain);
            unit->army[terrain] = w2d_savedWord(record + 40 + 2*terrain);
        }
        unit->enemy_penalty = w2d_savedWord(record + 50);
        unit->ability = w2d_savedWord(record + 52);
        p->production_costs[id] = w2d_savedWord(record + 30);
        p->unit_training_turns[id] = w2d_savedWord(record + 24);
        p->unit_production_upkeep[id] = w2d_savedWord(record + 26);
        s->game.medal_excluded[id] = submitted[id][4];
        p->unit_movement[id] = record[28];
        p->unit_strength[id] = record[22];
        if (id == 28) {
            p->hero_movement = records[i][28];
            p->hero_strength = records[i][22];
        }
    }
    s->game.units = p->battle_units;
    s->world.unit_costs = p->production_costs;
    s->world.seed = &p->seed;
    for (int i = 0; i < 29; ++i)
        p->transport[i] = submitted[i][0];
    for (int i = 0; i < 8; ++i)
        p->modes[i] = w2d_savedWord(p->state + 0xc0 + 2 * i);
    s->map.ruin_count = w2d_savedWord(p->state + 0x80f);
    for (int i = 0; i < s->map.ruin_count; ++i) {
        const uint8_t *ruin = p->state + 0x811 + 31 * i;
        p->ruins[i].position.x = w2d_savedWord(ruin);
        p->ruins[i].position.y = w2d_savedWord(ruin + 2);
        p->ruins[i].kind = (int8_t)ruin[24];
    }
    s->map.ruins = p->ruins;
    s->map.finder = f;
    s->map.type_transport = p->transport;
    s->map.visit_view = text_map_view;
    f->ready = 1;
    f->search.port_penalty = 20;
    f->table.tile_bytes = s->map.tiles;
    f->table.tile_classes = (const int8_t *)(p->state + 0x710);
    f->table.class_costs = terrain_costs;
    f->world.map_flags = p->roads;
    f->world.cities = s->game.movement_cities;
    f->world.city_count = s->game.city_count;
    f->world.hidden_map = w2d_savedWord(p->state + 0x124);
    f->world.side = s->world.side;
    p->orders.map = &s->map;
    p->orders.player_levels = s->levels;
    p->orders.player_modes = p->modes;
    p->orders.army_priorities = (const int8_t *)(p->state + 0x60b);
    p->orders.relations = p->state + 0x153b;
    w2d_clearStorePaths(&f->frame->cache, 1);
    w2d_setTerrain(f, s->world.side, 1);
    p->ready = 1;
    return 1;
}

int w2d_loadArmySet(W2DSavedCitySession *s, const char *path)
{
    if (s->player && w2d_savedWord(s->player->state + 0x12e)) return 0;
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    uint8_t (*records)[62] = malloc(29u * 62u);
    int loaded = records && fread(records, 62, 29, file) == 29 && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    int ready = loaded && w2d_bindArmySet(s, (const uint8_t (*)[62])records);
    free(records);
    return ready;
}

int w2d_dropHeroItems(W2DSavedCitySession *s, int army_index)
{
    W2DSavedPlayer *p=s->player;
    const W2DArmy *hero=s->map.armies+army_index;
    unsigned cell=112u*hero->position.y+hero->position.x;
    int terrain=p->finder.table.tile_classes[s->map.tiles[2u*cell]];
    int tracked=0;
    for (int i=0; i<22; ++i) {
        uint8_t *item=p->state+0xce9+29*i;
        if (item[22]!=3 || w2d_savedWord(item+23)!=army_index) continue;
        tracked+=i<8;
        item[22]=(uint8_t)(terrain!=2);
        item[23]=item[24]=0;
        item[25]=(uint8_t)hero->position.x;
        item[26]=(uint8_t)((uint16_t)hero->position.x>>8);
        item[27]=(uint8_t)hero->position.y;
        item[28]=(uint8_t)((uint16_t)hero->position.y>>8);
    }
    uint8_t *used=p->state+0x543+2*hero->bytes8to11[2];
    used[0]=used[1]=0;
    return tracked;
}

int16_t w2d_countHeroFlightItems(const uint8_t *g, int16_t army)
{
    /* Item-list operation 2 selects all 22 slots carried by this army. */
    int16_t count = 0;
    for (int i = 0; i < 22; ++i) {
        const uint8_t *item = g + 0xce9 + 29 * i;
        if (item[22] == 3 && w2d_savedWord(item + 23) == army && item[20] == 5)
            ++count;
    }
    return count;
}

void w2d_prepareGroupMovement(W2DSavedCitySession *s, int n)
{
    W2DSavedPlayer *p = s->player;
    W2DArmyOrders *o = &p->orders;
    int carried_hero = 0, has_wings = 0, all_fly = 1, hero_or_wings = 1, free_wings = 0;
    int flying_item = 0, unmounted = 0, ship = 0, special = 0, terrain1 = 0, terrain2 = 0;
    o->group_points = 100;
    for (int i = 0; i < n; ++i) {
        const W2DArmy *a = s->map.group[i];
        const uint8_t *t = p->attributes[a->type];
        if (t[0])
            has_wings = 1;
        else if (a->type == 28 && !(a->flags & 0x1000))
            carried_hero = 1;
    }
    for (int i = 0; i < n; ++i) {
        const W2DArmy *a = s->map.group[i];
        const uint8_t *t = p->attributes[a->type];
        int embarked = (a->flags & 0x1000) != 0;
        if (a->movement < (int8_t)o->group_points)
            o->group_points = a->movement;
        if (a->type == 28 && !embarked &&
            w2d_countHeroFlightItems(p->state, (int16_t)(a - s->map.armies)))
            flying_item = 1;
        if (!t[0] || embarked)
            all_fly = 0;
        if ((!t[0] && a->type != 28) || embarked)
            hero_or_wings = 0;
        if (t[0] && !embarked)
            free_wings = 1;
        if (!t[0] && !embarked && (a->type != 28 || !(has_wings && carried_hero)))
            unmounted = 1;
        if (embarked)
            ship = 1;
        if (t[3])
            special = 1;
        if (t[2])
            terrain1 = 1;
        if (t[1])
            terrain2 = 1;
    }
    o->group_count = (int16_t)n;
    s->map.group_mode = n > 1;
    o->status = special ? 0 : (flying_item || all_fly || (hero_or_wings && free_wings) ? 2 : 1);
    o->bonus = (int16_t)(ship ? (8 | (unmounted ? 32 : 0))
                         : o->status == 1 ? ((unmounted ? 32 : 0) | terrain1 | (terrain2 << 1))
                                          : 0);
}

int w2d_selectArmyGroup(W2DSavedCitySession *s, int16_t index)
{
    if (!s->player || !s->player->ready || index < 0 ||
        index >= s->map.army_count)
        return 0;
    W2DArmyMap *m = &s->map;
    W2DArmy *target = &m->armies[index], *group[8];
    if (target->owner != s->world.side || target->position.y < 0)
        return 0;
    const int8_t *priority = s->player->orders.army_priorities + 29 * s->world.side;
    int n = 0, best = -1;
    W2DArmy *leader = NULL;
    for (int i = m->army_count - 1; i >= 0; --i) {
        W2DArmy *a = &m->armies[i];
        if (a->position.x != target->position.x || a->position.y != target->position.y ||
            a->owner != s->world.side ||
            (a != target && (!target->bytes14to17[3] || target->bytes14to17[3] != a->bytes14to17[3])))
            continue;
        if (n == 8)
            return 0;
        group[n++] = a;
        if (priority[a->type] > best) {
            best = priority[a->type];
            leader = a;
        }
    }
    if (!leader)
        return 0;
    m->selected = leader;
    memset(m->group, 0, sizeof(m->group));
    memcpy(m->group, group, n * sizeof(*group));
    w2d_prepareGroupMovement(s, n);
    for (int i = 0; i < n; ++i) {
        group[i]->order = leader->order;
        group[i]->flags |= 0x201;
    }
    W2DArmyOrders *o = &s->player->orders;
    if (leader->order.x >= 0 && leader->order.x < 112 && leader->order.y >= 0 && leader->order.y < 156) {
        W2DMove move;
        move.from = leader->position;
        move.to = leader->order;
        move.bonus = o->bonus;
        move.status = o->status;
        w2d_testMovement(m->finder, &move);
        o->affordable = w2d_generateCosting(&move, (const uint8_t *)m->finder->frame->terrain,
                                            o->group_points, NULL);
        w2d_buildArmyRoutePreview(&m->route, move.from, move.path);
    } else {
        o->affordable = m->route.length = m->route.index = 0;
    }
    /* All selected records share their group ID. Original insertion sort is stable. */
    for (int i = 1; i < n; ++i) {
        int j = i;
        while (j && priority[m->group[j - 1]->type] < priority[group[i]->type]) {
            m->group[j] = m->group[j - 1];
            --j;
        }
        m->group[j] = group[i];
    }
    return 1;
}

int w2d_selectSavedArmy(W2DSavedCitySession *s, int16_t index)
{
    if (!s->player || s->player->turn_dialog || !w2d_selectArmyGroup(s,index)) return 0;
    w2d_tutorialPage(s,W2D_TUTORIAL_MOVE,8);
    w2d_tutorialArmyPosition(s);
    return 1;
}

int16_t w2d_moveSavedArmy(W2DSavedCitySession *s, int16_t x, int16_t y)
{
    W2DArmyMap *m = &s->map;
    if (!s->player || !s->player->ready || !m->selected || x < 0 || x >= 112 || y < 0 || y >= 156)
        return -1;
    for (int i = 0; i < 8; ++i) {
        if (!m->group[i])
            continue;
        m->group[i]->flags |= 0x200;
        m->group[i]->order.x = x;
        m->group[i]->order.y = y;
    }
    int16_t result = w2d_orderSelectedArmy(&s->player->orders, x, y, 0);
    W2DArmy *a = m->selected;
    if (a->order.x == a->position.x && a->order.y == a->position.y)
        a->order.x = a->order.y = -1;
    if (result == 2) {
        w2d_finishLocalArmyOrder(m);
        if (s->turn == 1) w2d_tutorialPage(s,W2D_TUTORIAL_END_TURN,0);
    } else {
        w2d_tutorialArmyPosition(s);
    }
    return result;
}
