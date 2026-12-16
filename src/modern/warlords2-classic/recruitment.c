#include "recruitment.h"
#include "search.h"

int16_t w2c_standardPlantedAt(const W2cTurn *turn, int16_t side, W2cPoint *tile)
{
    tile->x = tile->y = -1;
    if (!turn->economy.items)
        return 0;
    const W2cItem *standard = &turn->economy.items[side];
    const W2cSearch *map = turn->world->selection->movement->search;
    if (standard->location != 1 ||
        !(map->visibility[(unsigned)standard->y * W2C_MAP_WIDTH + standard->x] & 0x40))
        return 0;
    tile->x = standard->x;
    tile->y = standard->y;
    return 1;
}

void w2c_stopMissingStandardVectors(W2cTurn *turn)
{
    const W2cSearch *map = turn->world->selection->movement->search;
    W2cPoint p;
    if (!turn->production || w2c_standardPlantedAt(turn, map->current_side, &p))
        return;
    for (int i = 0; i < map->city_count; ++i)
        if (map->cities[i].owner == map->current_side && turn->production[i].vectoring &&
            turn->production[i].vector_target.x == -2)
            turn->production[i].vectoring = 0;
}

int16_t w2c_cityFreeTile(W2cTurn *turn, int16_t index, int16_t nearby, W2cPoint *tile)
{
    W2cPoint origin = turn->world->selection->movement->search->cities[index].position;
    for (int i = 0; i < 4; ++i) {
        W2cPoint p = origin;
        p.x += i & 1;
        p.y = (int16_t)(p.y + (i >> 1));
        int16_t count;
        w2c_armiesAtTile(turn->world, p, &count);
        if (count < 8) {
            *tile = p;
            return 1;
        }
    }
    for (int i = 0; nearby && i < 20; ++i) {
        tile->x = origin.x + turn->service(turn, W2C_ROLL_RECRUIT_OFFSET, 3);
        tile->y = origin.y + turn->service(turn, W2C_ROLL_RECRUIT_OFFSET, 3);
        if (!(turn->world->tiles[(unsigned)tile->y * W2C_MAP_WIDTH + tile->x] & 0x1000))
            return 1;
    }
    return 0;
}

int16_t w2c_armyCanArrive(const W2cTurn *turn, int16_t unit, W2cPoint tile)
{
    const W2cMovement *movement = turn->world->selection->movement;
    const W2cSearch *map = movement->search;
    int city = w2c_getCityAt(turn, tile);
    if (city >= 0 && map->cities[city].owner != map->current_side)
        return 0;
    if (turn->unit_traits[6 * unit])
        return 1;
    uint8_t id = (uint8_t)turn->world->tiles[(unsigned)tile.y * W2C_MAP_WIDTH + tile.x];
    return movement->map.move_cost[movement->map.classes[id]] > 0;
}

void w2c_releaseArmy(W2cSelectedArmy *army)
{
    army->type = army->owner = 255;
    army->position.x = army->position.y = -1;
    army->orders &= 0x80;
    army->vector &= 1;
    army->arrival = 255;
    army->movement_points = 0;
}

static void record_recruit(W2cTurn *turn, uint8_t kind, W2cSelectedArmy *army, uint8_t source, uint8_t target)
{
    if (turn->recruit_count < turn->recruit_capacity) {
        W2cRecruit *record = &turn->recruits[turn->recruit_count];
        record->kind = kind;
        record->unit = army ? army->type : 255;
        record->source = source;
        record->destination = target;
        record->army = army;
    }
    ++turn->recruit_count;
}

static void advance_transfer(W2cTurn *turn, W2cSelectedArmy *army)
{
    if (army->position.y != -1 || (army->position.x != -1 && army->position.x != -2))
        return;
    if (army->arrival == 101) {
        army->arrival = 102;
        return;
    }
    if (army->arrival != 102)
        return;
    int target = army->vector >> 1;
    W2cPoint tile;
    int room;
    if (army->position.x == -1) {
        room = w2c_cityFreeTile(turn, (int16_t)target, 0, &tile);
    } else {
        const W2cSearch *map = turn->world->selection->movement->search;
        int16_t count;
        room = w2c_standardPlantedAt(turn, map->current_side, &tile);
        w2c_armiesAtTile(turn->world, tile, &count);
        room = room && count < 8;
    }
    if (room && w2c_armyCanArrive(turn, army->type, tile)) {
        record_recruit(turn, 0, army, (uint8_t)army->home_city, (uint8_t)target);
        army->position = tile;
        army->vector &= 1;
        army->orders &= 0xf0;
        army->arrival = 255;
    } else if (army->position.x == -1 && army->home_city == target) {
        w2c_releaseArmy(army);
    } else {
        army->position.x = -1;
        army->vector = (army->vector & 1U) | ((uint8_t)army->home_city << 1);
        army->arrival = 101;
    }
}

int16_t w2c_doSideProduction(W2cTurn *turn)
{
    const W2cSearch *map = turn->world->selection->movement->search;
    int side = map->current_side;
    w2c_stopMissingStandardVectors(turn);
    turn->recruit_count = 0;
    for (int i = turn->world->army_count; i-- > 0;)
        if (turn->world->armies[i].owner == side)
            advance_transfer(turn, &turn->world->armies[i]);
    for (int i = 0; turn->production && i < map->city_count; ++i) {
        W2cCityProduction *city = &turn->production[i];
        if (map->cities[i].owner != side || city->remaining <= 0 || --city->remaining > 0 ||
            turn->gold[side] <= 0)
            continue;
        W2cPoint tile = map->cities[i].position;
        if (!w2c_cityFreeTile(turn, (int16_t)i, 0, &tile) && !city->vectoring)
            continue;
        int16_t target = -1;
        if (city->vectoring) {
            target = w2c_getCityAt(turn, city->vector_target);
            if (target < 0)
                target = (int16_t)(100 + side);
        }
        W2cSelectedArmy *army = w2c_cityProduceArmy(turn, (int16_t)i, tile, target);
        record_recruit(turn, city->vectoring ? 1 : 2, army, (uint8_t)i, (uint8_t)target);
    }
    return turn->recruit_count;
}

void w2c_humanProductionPhase(W2cTurn *turn, int16_t stage)
{
    int16_t round = w2c_gameTurn(turn);
    if (turn->game_over && !turn->stop_flag) {
        turn->service(turn, W2C_SHOW_FINAL_RESULT, 0);
        return;
    }
    if (turn->surrender_pending && !turn->surrender_shown) {
        turn->service(turn, W2C_SHOW_SURRENDER, 0);
        return;
    }
    if (stage < 1) {
        turn->service(turn, W2C_HERO_PROMOTIONS, 0);
        int16_t offer = turn->service(turn, W2C_HERO_OFFER, 0);
        if (!turn->game_over)
            turn->service(turn, W2C_HERO_MUSIC, offer ? 4 : 1);
        if (offer) {
            turn->service(turn, W2C_SHOW_HERO_OFFER, 0);
            return;
        }
    }
    if (stage < 2 && round == 1) {
        turn->service(turn, W2C_OPEN_HOME_PRODUCTION, 2);
        return;
    }
    if (stage < 3 && w2c_doSideProduction(turn))
        turn->service(turn, W2C_SHOW_PRODUCTION_REPORT, 0);
    turn->service(turn, W2C_REFRESH_PRODUCTION_DISPLAY, 0);
    if (turn->tutorial && round == 2 && !(turn->tutorial_flags & 0x40)) {
        turn->tutorial_flags |= 0x40;
        turn->service(turn, W2C_TUTORIAL_PRODUCTION_MESSAGE, 0);
    }
}
