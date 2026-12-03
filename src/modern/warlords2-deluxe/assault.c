#include "assault.h"
#include "strategy.h"
#include "combat_internal.h"
#include <string.h>

enum {
    CITY_DEFENCE = 0x14, CITY_OWNER = 0x15, CITY_CAPTURE_RESET = 0x2d,
    CITY_PREVIOUS_OWNER = 0x2f, CITY_VISITED = 0x30, CITY_VECTOR_ACTIVE = 0x31,
    CITY_VECTOR_X = 0x33, CITY_VECTOR_Y = 0x35
};

static int16_t read_word(const uint8_t *bytes)
{
    uint16_t bits = (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
    return bits < 32768u ? (int16_t)bits : (int16_t)((int32_t)bits - 65536);
}

static void write_word(uint8_t *bytes, int16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)((uint16_t)value >> 8);
}

static W2DPoint city_origin(const W2DCityRecord *city)
{
    W2DPoint p;
    p.x = read_word(city->bytes);
    p.y = read_word(city->bytes + 2);
    return p;
}

static int in_city(W2DPoint p, W2DPoint origin)
{
    return (p.x == origin.x || p.x == (int32_t)origin.x + 1) &&
           (p.y == origin.y || p.y == (int32_t)origin.y + 1);
}

static unsigned cell(W2DPoint p)
{
    return 2u * ((unsigned)p.y * W2D_MAP_WIDTH + p.x);
}

int16_t w2d_battleTerrain(const W2DTerrainTable *terrain, int16_t x, int16_t y)
{
    W2DPoint p;
    p.x = x;
    p.y = y;
    const uint8_t *tile = terrain->tile_bytes + cell(p);
    if (tile[1] & 0x20) return 0;
    switch (terrain->tile_classes[tile[0]]) {
    case 10: case 11: return 0;
    case 4: return 2;
    case 5: case 6: return 3;
    default: return 1;
    }
}

void w2d_setCityTileOwner(uint8_t *tiles, const W2DCityRecord *city, int16_t side)
{
    W2DPoint origin = city_origin(city);
    int16_t art_side = side == 15 ? -1 : side;
    uint8_t first = (uint8_t)(art_side < 6 ? 98 + 2 * art_side : 128 + 2 * (art_side - 6));
    for (int i = 0; i < 4; ++i) {
        W2DPoint p = origin;
        p.x += i & 1;
        p.y += i >> 1;
        uint8_t *tile = tiles + cell(p);
        tile[0] = (uint8_t)(first + (i & 1) + 16 * (i >> 1));
        tile[1] = (uint8_t)((tile[1] & 0xf0) | (side & 15));
    }
}

static void event(W2DFieldRoster *r, W2DBattleEvent kind, W2DPoint p, int16_t value, W2DArmy *army)
{
    if (r->event) r->event(r->context, kind, p, value, army);
}

static void sort_roster(W2DArmy **records, int count, const int8_t *priorities)
{
    for (int i = 1; i < count; ++i) {
        W2DArmy *unit = records[i];
        int j = i;
        while (j > 0 && priorities[unit->type] < priorities[records[j-1]->type]) {
            records[j] = records[j-1];
            --j;
        }
        records[j] = unit;
    }
}

typedef struct {
    int16_t area, enemy;
    uint8_t ability[5];
} GroupBonuses;

static GroupBonuses group_bonuses(W2DArmy *const *armies, int count, const W2DUnitBonuses *types, int ground)
{
    GroupBonuses bonus = {0};
    for (int i = 0; i < count; ++i) {
        const W2DUnitBonuses *unit = &types[armies[i]->type];
        if (unit->army[ground] > bonus.area) bonus.area = unit->army[ground];
        if (unit->enemy_penalty < bonus.enemy) bonus.enemy = unit->enemy_penalty;
        if (unit->ability >= 1 && unit->ability <= 4) bonus.ability[unit->ability] = 1;
    }
    return bonus;
}

static void prepare_side(W2DCombatSide *side, W2DArmy *const *records, const W2DUnitBonuses *units,
                         int count, int ground, int16_t common)
{
    side->count = (int8_t)count;
    for (int i = 0; i < count; ++i) {
        W2DArmy *unit = records[i];
        side->alive[i] = side->hits[i] = 1;
        side->types[i] = unit->type;
        uint8_t byte = (uint8_t)(unit->bytes8to11[0] + (uint8_t)common + (uint8_t)units[unit->type].personal[ground]);
        int strength = byte < 128 ? byte : byte - 256;
        side->strength[i] = (int8_t)(strength < 15 ? strength : 15);
    }
}

static void take_city(W2DArmyOrders *orders, W2DBattle *battle, W2DFieldRoster *r,
                      W2DAssaultState *s, int16_t index)
{
    W2DCityRecord *city = &s->cities[index];
    W2DPoint p = city_origin(city);
    int16_t old = battle->defender_side, side = r->attacker_side;
    if (old < 8) {
        int16_t owned = 0;
        for (int i = 0; i < s->city_count; ++i)
            if (s->cities[i].bytes[CITY_OWNER] == old) ++owned;
        int16_t loot = s->gold[old];
        if (owned > 1) loot = (int16_t)(loot / owned);
        loot = loot < 0 ? 0 : (int16_t)(loot / 2);
        if (battle->attacker_human && loot) event(r, W2D_BATTLE_LOOT_MESSAGE, p, loot, NULL);
        int32_t total = (int32_t)s->gold[side] + loot;
        int16_t delta = (int16_t)((total > 30000 ? 30000 : total) - s->gold[side]);
        s->gold[side] += delta;
        event(r, W2D_BATTLE_GOLD, p, delta, NULL);
        s->gold[old] -= (int16_t)(2 * loot);
        event(r, W2D_BATTLE_GOLD, p, (int16_t)(-2 * loot), NULL);
    }
    if (city->bytes[CITY_OWNER] != 15)
        city->bytes[CITY_PREVIOUS_OWNER] = city->bytes[CITY_PREVIOUS_OWNER] == side ? 15 : city->bytes[CITY_OWNER];
    city->bytes[CITY_VISITED] = city->bytes[CITY_CAPTURE_RESET] = 0;
    city->bytes[CITY_OWNER] = (uint8_t)side;
    s->movement_cities[index].owner = (int8_t)side;
    w2d_setCityTileOwner(orders->map->tiles, city, side);
    event(r, W2D_BATTLE_CITY_OWNER, p, index, NULL);
    for (int i = 3; i >= 0; --i) {
        W2DPoint square = p;
        square.x += i & 1;
        square.y += i >> 1;
        orders->map->tiles[cell(square)+1] &= 0xef;
        event(r, W2D_BATTLE_DRAW, square, 0, NULL);
        event(r, W2D_BATTLE_DRAW_SECOND, square, 1, NULL);
    }
    event(r, W2D_BATTLE_REBUILD_MAP, p, side, NULL);
    write_word(city->bytes + CITY_VECTOR_ACTIVE, 0);
    for (int i = orders->map->army_count - 1; i >= 0; --i) {
        W2DArmy *a = &orders->map->armies[i];
        if (a->owner == old && a->position.x == -1 && (a->bytes14to17[0] & 15) == 1 &&
            (a->bytes14to17[1] >> 1) == index) {
            w2d_clearArmyRecord(a);
            event(r, W2D_BATTLE_REMOVE, p, 0, a);
        }
    }
    for (int i = 0; i < s->city_count; ++i) {
        uint8_t *c = s->cities[i].bytes;
        if (read_word(c + CITY_VECTOR_ACTIVE) && read_word(c + CITY_VECTOR_X) == p.x &&
            read_word(c + CITY_VECTOR_Y) == p.y) {
            write_word(c + CITY_VECTOR_ACTIVE, 0);
            write_word(c + CITY_VECTOR_Y, -1);
            write_word(c + CITY_VECTOR_X, -1);
            event(r, W2D_BATTLE_CITY_RECORD, p, (int16_t)i, NULL);
        }
    }
    event(r, W2D_BATTLE_COUNT_CITIES, p, 0, NULL);
    event(r, W2D_BATTLE_ARMY_TOTALS, p, 0, NULL);
    event(r, W2D_BATTLE_CITY_TOTALS, p, 0, NULL);
    event(r, W2D_BATTLE_CITY_RECORD, p, index, NULL);
    event(r, W2D_BATTLE_CITY_ACTION, p, index, NULL);
}

static void move_to_assault(W2DArmy *army, W2DPoint target, int16_t cost)
{
    army->movement = army->movement < cost ? 0 : (int8_t)(army->movement - cost);
    army->position = target;
    army->order.x = army->order.y = -1;
}

static void move_assault_camera(int16_t *low, int16_t *high, int16_t *centre,
                               int16_t old, int16_t target, int16_t limit)
{
    if (old < target && *centre + 1 < target && *high < limit - 1) {
        ++*centre; ++*low; ++*high;
    }
    if (target < old && target < *centre && *low > 0) {
        --*centre; --*low; --*high;
    }
}

static void approach_battle(W2DArmyOrders *orders, W2DPoint target, int tile_class, int16_t *camera)
{
    W2DArmyMap *map = orders->map;
    W2DPoint from = map->selected->position;
    int16_t cost = map->finder->table.class_costs[tile_class];
    if (cost < 2) cost = 2;
    if (map->group_mode) {
        orders->group_points = orders->group_points < cost ? 0 : orders->group_points - cost;
        for (int i = 7; i >= 0; --i)
            if (map->group[i]) move_to_assault(map->group[i],target,cost);
    } else move_to_assault(map->selected,target,cost);
    if (from.x == -1) return;
    if (camera[1] < from.x && from.x < camera[3] && camera[0] < from.y && from.y < camera[2]) {
        move_assault_camera(&camera[1],&camera[3],&camera[4],from.x,target.x,W2D_MAP_WIDTH);
        move_assault_camera(&camera[0],&camera[2],&camera[5],from.y,target.y,W2D_MAP_HEIGHT);
    } else {
        camera[4] = from.x; camera[5] = from.y;
        camera[0] = from.y < 4 ? 0 : from.y-4;
        camera[1] = from.x < 4 ? 0 : from.x-4;
        camera[2] = from.y+4 < W2D_MAP_HEIGHT ? from.y+4 : W2D_MAP_HEIGHT;
        camera[3] = from.x+4 < W2D_MAP_WIDTH ? from.x+4 : W2D_MAP_WIDTH;
    }
}

/* The retail medal check rolls before testing its hero pointer. A regular army
 * can therefore advance the game RNG even though no medal can be presented. */
static void no_hero_medal_roll(W2DArmyOrders *orders, W2DBattle *battle,
                               const W2DAssaultState *state, int16_t won)
{
    int qualifies = battle->attackers.count >= 2 && battle->defenders.count >= 2;
    if (state->game_turn < 20 && battle->defenders.count && battle->defenders.strength[0] > 3)
        qualifies = 1;
    if (!won || !qualifies) return;
    int eligible = 0;
    for (int i = 0; i < 8; ++i) {
        W2DArmy *army = orders->map->group[i];
        if (!army) continue;
        if (army->flags & 0x1000) return;
        if (army->type != 28 && !state->medal_excluded[army->type]) eligible = 1;
    }
    if (eligible) w2d_xDice(&battle->seed,1,100,0);
}

int16_t w2d_heroItemStrength(const uint8_t *state, int16_t army)
{
    int16_t bonus = 0;
    for (int i = 0; i < 22; ++i) {
        const uint8_t *item = state + 0xce9 + 29*i;
        if (item[22] == 3 && read_word(item + 23) == army && item[20] == 1)
            bonus += (int8_t)item[21];
    }
    return bonus;
}

int16_t w2d_heroItemCommand(const uint8_t *state, int16_t army)
{
    int16_t bonus = 0;
    for (int i = 0; i < 22; ++i) {
        const uint8_t *item = state + 0xce9 + 29*i;
        if (item[22] != 3 || read_word(item + 23) != army) continue;
        if (item[20] == 2) bonus += (int8_t)item[21];
        if (item[20] == 8) ++bonus;
    }
    return bonus;
}

void w2d_awardHeroExperience(uint8_t *state, const W2DArmy *army, int16_t amount)
{
    if (army->type != 28 || army->bytes8to11[2] >= 40) return;
    uint8_t *record = state + 0x5e3 + army->bytes8to11[2];
    uint16_t points = (uint16_t)((*record >> 2) + amount);
    *record = (uint8_t)((*record & 3) | ((points < 60u ? points : 60u) << 2));
}

static void count_loss(uint8_t *game, int side, int opponent, unsigned category)
{
    if (side == 15) return;
    uint8_t *own = game + 0x1163 + 80*side + 10*side + 2*category;
    write_word(own,(int16_t)((uint16_t)read_word(own) + 1u));
    if (opponent != 15) {
        uint8_t *other = game + 0x1163 + 80*opponent + 10*side + 2*category;
        write_word(other,(int16_t)((uint16_t)read_word(other) + 1u));
    }
}

void w2d_recordBattleCasualties(uint8_t *game, const W2DArmy *army_base,
                               const W2DBattle *battle, const W2DFieldRoster *r,
                               const uint8_t *unit_flags, W2DSendLossTable send, void *context)
{
    int defender_survived = 0;
    for (int team = 0; team < 2; ++team) {
        const W2DCombatSide *units = team ? &battle->defenders : &battle->attackers;
        W2DArmy *const *records = team ? r->defenders : r->attackers;
        int side = team ? battle->defender_side : r->attacker_side;
        int opponent = team ? r->attacker_side : battle->defender_side;
        for (int i = 0; i < units->count; ++i) {
            if (units->alive[i]) {
                if (team) defender_survived = 1;
                continue;
            }
            if ((r->tile_class == 2 || r->tile_class == 3) && (records[i]->flags & 0x1000))
                count_loss(game,side,opponent,3);
            int type = units->types[i];
            count_loss(game,side,opponent,type == 28 ? 2 : unit_flags[type] ? 1 : 0);
        }
    }
    const W2DCombatSide *losers = defender_survived ? &battle->attackers : &battle->defenders;
    W2DArmy *const *records = defender_survived ? r->attackers : r->defenders;
    int side = defender_survived ? r->attacker_side : battle->defender_side;
    int opponent = defender_survived ? battle->defender_side : r->attacker_side;
    for (int i = 0; i < losers->count; ++i) {
        if (losers->types[i] != 28) continue;
        int16_t id = (int16_t)(records[i] - army_base);
        for (int item = 0; item < 8; ++item) {
            const uint8_t *entry = game + 0xce9 + 29*item;
            if (entry[22] == 3 && read_word(entry+23) == id) count_loss(game,side,opponent,4);
        }
    }
    if (send) {
        send(context,battle->defender_side,game+0x1163+80*battle->defender_side);
        send(context,r->attacker_side,game+0x1163+80*r->attacker_side);
    }
}

enum { PLAYER_BATTLE, COMPUTER_BATTLE, COMPUTER_PREDICTION };

static int16_t resolve_battle(W2DArmyOrders *orders, int16_t result, W2DBattle *battle,
                           W2DFieldRoster *r, W2DAssaultState *s, uint8_t *game_state,
                           W2DComputerPlan *plans, W2DPoint target, int check_only, int computer_order)
{
    W2DArmyMap *map = orders->map;
    if ((result != 3 && result != 5) || !map->selected || !s->cities || !s->movement_cities || !s->units ||
        target.x < 0 || target.y < 0 || target.x >= W2D_MAP_WIDTH || target.y >= W2D_MAP_HEIGHT) return -1;
    const W2DTerrainTable *terrain = &map->finder->table;
    int tile_class = terrain->tile_classes[map->tiles[cell(target)]];
    int city_battle = tile_class == 10;
    if (city_battle != (result == 5) || tile_class >= 12) return -1;
    int index = -1;
    W2DPoint origin = target;
    if (city_battle) {
        index = w2d_getCityAt(s->movement_cities,s->city_count,target.x,target.y);
        if (index < 0) return -1;
        origin = city_origin(&s->cities[index]);
        if (origin.x < 0 || origin.x >= W2D_MAP_WIDTH-1 || origin.y < 0 || origin.y >= W2D_MAP_HEIGHT-1)
            return -1;
    } else if (!(map->tiles[cell(target)+1] & 0x10) || tile_class == 2 || tile_class == 3 || tile_class == 6)
        return -1;

    W2DArmy *att[8], *def[32];
    int na = 0, nd = 0;
    int side = map->finder->world.side;
    int other = map->tiles[cell(target)+1] & 15;
    if (side < 0 || side > 7 || (other > 7 && other != 15) || other == side) return -1;
    for (int i = 0; i < 8; ++i)
        if (map->group[i]) att[na++] = map->group[i];
    int opening_hero = game_state && city_battle && read_word(game_state+0x12e) && other == 15 && orders->player_levels[side] == 0 &&
                       na <= 1 && map->selected->type == 28 && map->selected->bytes8to11[2] < 40;
    int predict_hero=computer_order==COMPUTER_PREDICTION && game_state;
    if (na <= 1) {
        if (map->selected->type < 0 || map->selected->type>28 ||
            (map->selected->type==28 && !opening_hero && !predict_hero)) return -1;
    } else {
        for (int i = 0; i < na; ++i)
            if (att[i]->type<0 || att[i]->type>28 || (att[i]->type==28 && !predict_hero)) return -1;
    }
    for (int i = map->army_count - 1; i >= 0; --i) {
        W2DArmy *unit = &map->armies[i];
        int at_target = city_battle ? in_city(unit->position,origin) :
                        unit->position.x == target.x && unit->position.y == target.y;
        if (unit->owner != side && at_target) {
            if (nd == 32 || unit->type < 0 || unit->type >= 28) return -1;
            def[nd++] = unit;
        }
    }
    if (check_only) return 1;
    if (!computer_order) approach_battle(orders,target,tile_class,s->camera);
    if (computer_order!=COMPUTER_PREDICTION) {
        memset(map->group,0,sizeof(map->group));
        memcpy(map->group,att,(size_t)na*sizeof(*att));
        orders->group_count = (int16_t)na;
        map->group_mode = na > 1;
    }
    if (na <= 1) { na = 1; att[0] = map->selected; }
    sort_roster(att,na,orders->army_priorities + side*29);
    sort_roster(def,nd,orders->army_priorities + (other < 8 ? other : 8)*29);
    memcpy(r->attackers,att,(size_t)na*sizeof(*att)); memcpy(r->defenders,def,(size_t)nd*sizeof(*def));
    r->attacker_side = (int16_t)side; r->tile_class = (int16_t)tile_class; r->original_flags = map->tiles[cell(origin)+1];
    battle->defender_side = (int16_t)other;
    battle->attacker_human = orders->player_levels[side] == 0;
    int ground = w2d_battleTerrain(terrain,target.x,target.y);
    GroupBonuses a = group_bonuses(att,na,s->units,ground), d = group_bonuses(def,nd,s->units,ground);
    int defend = 0;
    if (!a.ability[1] && (ground == 0 || d.ability[4])) {
        if (r->original_flags & 0x20) defend = 1;
        else if (tile_class == 11) defend = 2;
        else if (city_battle) defend = (int8_t)s->cities[index].bytes[CITY_DEFENCE];
        else defend = d.ability[4];
        if (other == 15) defend /= 2;
    }
    int ab = (!d.ability[3] ? a.area : 0) + (a.ability[4] && !d.ability[1]);
    int db = (!a.ability[3] ? d.area : 0) + defend;
    int personal[8]={0};
    if (opening_hero || predict_hero) {
        static const uint8_t command_by_strength[10] = {0,0,0,0,1,1,1,2,2,3};
        int leadership=0;
        for (int i=0; i<na; ++i) {
            if (att[i]->type!=28) continue;
            int16_t id=(int16_t)(att[i]-map->armies);
            personal[i]=w2d_heroItemStrength(game_state,id);
            int strength=(int8_t)att[i]->bytes8to11[0]+personal[i];
            int command=command_by_strength[strength<0 ? 0 : strength>9 ? 9 : strength]+w2d_heroItemCommand(game_state,id);
            if (command>leadership) leadership=command;
        }
        if (!d.ability[2]) ab+=leadership;
    }
    prepare_side(&battle->attackers,att,s->units,na,ground,(int16_t)((ab < s->bonus_cap ? ab : s->bonus_cap) + d.enemy));
    for (int i=0; i<na; ++i)
        if (personal[i]) {
            int8_t strength=(int8_t)(att[i]->bytes8to11[0]+(ab<s->bonus_cap ? ab : s->bonus_cap)+
                                     d.enemy+s->units[28].personal[ground]+personal[i]);
            battle->attackers.strength[i]=strength<15 ? strength : 15;
        }
    prepare_side(&battle->defenders,def,s->units,nd,ground,(int16_t)((db < s->bonus_cap ? db : s->bonus_cap) + a.enemy));
    if (computer_order==COMPUTER_PREDICTION) return w2d_runFight(battle);
    if (city_battle) s->cities[index].bytes[CITY_VISITED] |= (uint8_t)(1u << side);
    int16_t won = w2d_runFight(battle);
    if (plans) w2d_recordStrategicBattle(plans,battle,r,NULL,NULL);
    if (game_state) w2d_recordBattleCasualties(game_state,map->armies,battle,r,s->medal_excluded,NULL,NULL);
    if (opening_hero && battle->attackers.alive[0])
        w2d_awardHeroExperience(game_state,att[0],2);
    int16_t note = won && na + nd >= 8 && nd >= 3 ? (int16_t)index : -1;
    w2d_applyOrdinaryBattleResult(orders,battle,r,origin,won,note);
    if (won) {
        if (city_battle) take_city(orders,battle,r,s,(int16_t)index);
        if (computer_order) {
            for (int i=0; i<orders->group_count; ++i) {
                map->group[i]->position=target;
                map->group[i]->order.x=map->group[i]->order.y=-1;
            }
        }
        map->tiles[cell(target)+1] |= 0x10;
        int16_t count;
        map->selected = w2d_collectArmiesAt(orders,target.x,target.y,&count);
    }
    else if (city_battle) event(r,W2D_BATTLE_CITY_RECORD,origin,(int16_t)index,NULL);
    no_hero_medal_roll(orders,battle,s,won);
    event(r, W2D_BATTLE_AFTER_REWARDS, target, won, NULL);
    if (won && city_battle && !computer_order) event(r, W2D_BATTLE_OCCUPATION_DIALOG, target, (int16_t)index, NULL);
    return won;
}

int16_t w2d_resolveCityAssault(W2DArmyOrders *orders, int16_t result, W2DBattle *battle,
                               W2DFieldRoster *roster, W2DAssaultState *state)
{
    if (result != 5) return -1;
    return resolve_battle(orders,result,battle,roster,state,NULL,NULL,orders->encounter,0,PLAYER_BATTLE);
}

int16_t w2d_resolveLocalBattle(W2DArmyOrders *orders, int16_t result, W2DBattle *battle,
                                    W2DFieldRoster *roster, W2DAssaultState *state, uint8_t *game_state,
                                    W2DComputerPlan *plans, W2DPoint target, int check_only)
{
    return resolve_battle(orders,result,battle,roster,state,game_state,plans,target,check_only,PLAYER_BATTLE);
}

int16_t w2d_resolveNeutralArmyBattle(W2DArmyOrders *orders, W2DBattle *battle, W2DFieldRoster *roster,
                                     W2DAssaultState *state, uint8_t *game_state, W2DComputerPlan *plans)
{
    return resolve_battle(orders,5,battle,roster,state,game_state,plans,orders->encounter,0,COMPUTER_BATTLE);
}

int w2d_predictCityVictory(W2DArmyOrders *orders, W2DAssaultState *state, W2DPoint city,
                           int repetitions, int large_dice, uint8_t *game_state, uint32_t *seed)
{
    W2DBattle battle={0};
    W2DFieldRoster roster={0};
    int wins=0;
    if (repetitions<1) repetitions=1;
    battle.seed=*seed;
    battle.large_dice=(int16_t)large_dice;
    for (int i=0; i<repetitions; ++i) {
        int result=resolve_battle(orders,5,&battle,&roster,state,game_state,NULL,city,0,COMPUTER_PREDICTION);
        if (result<0) return -1;
        wins+=result;
    }
    *seed=battle.seed;
    return (int)(100L*wins/repetitions);
}
