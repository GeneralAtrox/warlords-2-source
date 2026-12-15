#include "computer.h"
#include <string.h>

static const W2cSearch *map_of(const W2cTurn *turn) { return turn->world->selection->movement->search; }

static int16_t card_word(const uint8_t *card, int offset)
{
    return (int16_t)((uint16_t)card[offset] | ((uint16_t)card[offset + 1] << 8));
}

int w2c_configureSetupSides(W2cTurn *turn, W2cCity *cities)
{
    W2cComputer *ai = turn->computer;
    int players = 0;
    for (int i = 0; i < 8; ++i)
        players += turn->active[i] && ai->personality[i] != 3;
    if (!players)
        return 0;
    for (int i = 0; i < 8; ++i) {
        if (!turn->active[i]) {
            turn->levels[i] = 1;
            ai->personality[i] = 0;
        }
        if (ai->personality[i] == 3) {
            turn->active[i] = 0;
            turn->levels[i] = 1;
            ai->personality[i] = 0;
            int city = w2c_getCityAt(turn, turn->home[i]);
            if (city >= 0)
                cities[city].owner = 15;
        }
        if (!turn->levels[i])
            ai->personality[i] = 2;
    }
    return 1;
}

void w2c_applyComputerCard(W2cTurn *turn, int side, int difficulty)
{
    static const int16_t policies[3][9] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0}, {5, 10, 20, 1, 5, 0, 0, 0, 0}, {5, 10, 20, 5, 50, 0, 0, 0, 50}};
    static const int16_t early_limits[3][2] = {{3, 3}, {6, 18}, {7, 0}};
    W2cComputer *ai = turn->computer;
    W2cAIPlayer *player = &ai->player[side];
    int16_t *settings = player->settings;
    int later = map_of(turn)->edition == W2C_CLASSIC_111;
    settings[0x0a / 2] = (int16_t)(30 - difficulty * 10);
    settings[0x48 / 2] = difficulty == 0;
    settings[0x18 / 2] = w2c_dice(ai->random, 1, difficulty == 2 ? 10 : 4, 0);
    if (difficulty == 2)
        settings[0x1a / 2] = w2c_dice(ai->random, 1, 8, 0);
    else
        settings[0x1e / 2] = w2c_dice(ai->random, 1, 4, 0);
    if (!difficulty)
        settings[0x1a / 2] = w2c_dice(ai->random, 1, 4, 0);
    else {
        settings[0x1c / 2] = w2c_dice(ai->random, 1, difficulty == 1 ? 8 : 6, 0);
        settings[0x0c / 2] |= 1;
    }
    player->plan_count = (int16_t)(1 << difficulty);
    settings[0x38 / 2] = difficulty == 2;
    settings[0x10 / 2] = later ? -1 : early_limits[difficulty][0];
    settings[0x12 / 2] = later ? -1 : early_limits[difficulty][1];
    memcpy(settings + 0x26 / 2, policies[difficulty], sizeof(policies[0]));
    settings[0x42 / 2] = difficulty == 2;
    settings[0x44 / 2] = difficulty ? 35 : 80;

    if (turn->levels[side] != 1 || !turn->active[side])
        return;
    const uint8_t *card = ai->card[side];
    static const uint8_t roll_at[4] = {85, 89, 87, 91};
    for (int i = 0; i < 4; ++i)
        settings[0x18 / 2 + i] = w2c_dice(ai->random, 1, card_word(card, roll_at[i]), 0);
    player->plan_count = card_word(card, 8);
    settings[0x38 / 2] = card_word(card, 101);
    if (later)
        settings[0x0c / 2] &= ~1;
    if (card_word(card, 10))
        settings[0x0c / 2] |= 1;
    settings[0x48 / 2] = card_word(card, 43);
    if (!later) {
        settings[0x10 / 2] = card_word(card, 45);
        settings[0x12 / 2] = card_word(card, 47);
        memcpy(ai->unit_grades + side * 29, card + 14, 29);
    }
    settings[0x0a / 2] = card_word(card, 49);
    static const uint8_t policy_at[9] = {69, 71, 73, 75, 77, 83, 81, 79, 95};
    for (int i = 0; i < 9; ++i)
        settings[0x26 / 2 + i] = card_word(card, policy_at[i]);
    settings[0x42 / 2] = card_word(card, 97);
    settings[0x44 / 2] = (int16_t)(card_word(card, 99) * 10 + w2c_dice(ai->random, 1, 10, 0));
}

void w2c_initComputerPlayer(W2cTurn *turn, int side)
{
    W2cComputer *ai = turn->computer;
    W2cAIPlayer *player = &ai->player[side];
    int16_t *s = player->settings;
    s[0] = s[0x0c / 2] = s[0x4a / 2] = s[0x4c / 2] = 0;
    memset(s + 0x16 / 2, 0, 0x38 - 0x16);
    s[0x20 / 2] = 10;
    int cities = map_of(turn)->city_count;
    memset(player->role, ai->distribute_cities ? 4 : 0, cities);
    memset(player->turns_held, 0, cities);
    memset(player->flags, map_of(turn)->hidden_map ? 1 : 0, cities);
    int difficulty = ai->personality[side];
    if (!turn->levels[side] || (difficulty != 0 && difficulty != 1))
        difficulty = 2;
    w2c_applyComputerCard(turn, side, difficulty);
    for (int i = 0; i < 4; ++i)
        player->plans[i].active = 0;
    memset(player->opponent, 0, sizeof(player->opponent));
}

void w2c_initComputerPlayers(W2cTurn *turn)
{
    turn->computer->last_neutral_origin = 0;
    turn->computer->last_neutral_target = -1;
    for (int side = 8; side-- > 0;)
        w2c_initComputerPlayer(turn, side);
}

void w2c_prepareComputerCities(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    int side = map->current_side;
    W2cAIPlayer *player = &turn->computer->player[side];
    turn->computer->side_policy[side] = player->settings[0x38 / 2];
    int round = w2c_gameTurn(turn);
    for (int i = map->city_count; i-- > 0;) {
        if (map->cities[i].owner != side)
            continue;
        if (player->role[i] == 13 || player->role[i] == 11)
            player->role[i] = round < 5 ? 4 : 8;
        if (turn->computer->distribute_cities && map->hidden_map && round < 3)
            player->role[i] = round == 1 ? 13 : 11;
        player->flags[i] &= (uint8_t)~4;
    }
}

void w2c_claimNearbyRegion(W2cTurn *turn)
{
    const W2cMovement *movement = turn->world->selection->movement;
    const W2cSearch *map = movement->search;
    int side = map->current_side;
    int capital = w2c_getCityAt(turn, turn->capitol[side]);
    if (capital < 0)
        return;
    W2cPoint from = map->cities[capital].position;
    int nearest = -1, best = 40;
    for (int i = map->city_count; i-- > 0;) {
        W2cPoint p = map->cities[i].position;
        uint8_t region = turn->world_map->region[i];
        if (movement->map.classes[(uint8_t)turn->world->tiles[p.y * W2C_MAP_WIDTH + p.x]] != 10 ||
            region == side || (region != 15 && turn->active[region]))
            continue;
        int distance = w2c_lordsDistance(from.x, from.y, p.x, p.y);
        if (distance < best) {
            nearest = i;
            best = distance;
        }
    }
    if (nearest >= 0)
        turn->world_map->region[nearest] = (uint8_t)side;
}

static int terrain_class(const W2cTurn *turn, W2cPoint p)
{
    const W2cMovement *m = turn->world->selection->movement;
    return m->map.classes[(uint8_t)turn->world->tiles[p.y * W2C_MAP_WIDTH + p.x]];
}

void w2c_collectComputerHeroes(W2cTurn *turn, W2cAIHeroes *heroes)
{
    int side = map_of(turn)->current_side;
    W2cAIPlayer *player = &turn->computer->player[side];
    player->settings[0x0e / 2] = 0;
    for (int i = 0; i < 6; ++i)
        heroes->index[i] = -1;
    for (int i = turn->world->army_count; i-- > 0;) {
        const W2cSelectedArmy *army = &turn->world->armies[i];
        int slot = player->settings[0x0e / 2];
        if (army->owner != side || army->type != 28 || slot == 6)
            continue;
        heroes->index[slot] = (int16_t)i;
        W2cPoint p = army->position;
        int terrain = p.x >= 0 && p.y >= 0 ? terrain_class(turn, p) : -1;
        heroes->city[slot] = terrain == 10 ? w2c_getCityAt(turn, p) : -1;
        heroes->site[slot] = terrain == 11 ? w2c_siteAt(turn->world, p) : -1;
        heroes->flight_item[slot] = !!w2c_heroFlightItems(turn, (int16_t)i);
        ++player->settings[0x0e / 2];
    }
}

void w2c_prepareComputerHeroes(W2cTurn *turn)
{
    int side = map_of(turn)->current_side;
    W2cComputer *ai = turn->computer;
    int target = -1;
    if (turn->hide_sites && ai->quest_active[side] &&
        (ai->quest_type[side] == 4 || ai->quest_type[side] == 5))
        target = ai->quest_target[side];
    ai->player[side].settings[0x46 / 2] = (int16_t)target;
    W2cAIHeroes heroes;
    w2c_collectComputerHeroes(turn, &heroes);
    if (turn->ruins && turn->world->site_count > 0 && map_of(turn)->visibility)
        w2c_runComputerRuinGoals(turn, &heroes);
}

void w2c_markFlyingCities(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlayer *p = &turn->computer->player[map->current_side];
    for (int city = map->city_count; city-- > 0;) {
        if (terrain_class(turn, map->cities[city].position) != 10)
            continue;
        p->flags[city] &= (uint8_t)~2;
        for (int slot = 4; slot-- > 0;) {
            int unit = turn->production[city].units[slot];
            if (unit >= 0 && turn->unit_traits[unit * 6]) {
                p->flags[city] |= 2;
                break;
            }
        }
    }
}

void w2c_checkCitySeen(W2cTurn *turn, int city)
{
    const W2cSearch *map = map_of(turn);
    W2cPoint p = map->cities[city].position;
    for (int x = p.x - 1; x <= p.x + 2; ++x)
        for (int y = p.y - 1; y <= p.y + 2; ++y)
            if (map->visibility[y * W2C_MAP_WIDTH + x] & 32) {
                turn->computer->player[map->current_side].flags[city] &= (uint8_t)~1;
                return;
            }
}

void w2c_clearSeenCityFlags(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    if (!map->hidden_map)
        return;
    /* The original skips a city whose hidden bit is clear; the check only clears that bit, so asking about every
       city gives the same result. */
    for (int i = map->city_count; i-- > 0;)
        w2c_checkCitySeen(turn, i);
}

void w2c_updateHiddenCityPlans(W2cTurn *turn)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlayer *strategy = &turn->computer->player[map->current_side];
    w2c_clearSeenCityFlags(turn);
    for (int city = map->city_count; city-- > 0;) {
        if (strategy->role[city] != 2)
            continue;
        uint8_t neighbours[6];
        w2c_neutralNeighbours(turn, city, neighbours, NULL);
        for (int i = 6; i-- > 0;) {
            int neighbour = neighbours[i];
            if (neighbour != 255 && !(strategy->flags[neighbour] & 1)) {
                strategy->role[city] = 3;
                break;
            }
        }
    }
}

void w2c_evaluateComputerCities(W2cTurn *turn, int side)
{
    const W2cSearch *map = map_of(turn);
    W2cAIPlayer *p = &turn->computer->player[map->current_side];
    w2c_markFlyingCities(turn);
    w2c_clearSeenCityFlags(turn);
    memset(p->settings + 1, 0, 4 * sizeof(int16_t));
    for (int i = map->city_count; i-- > 0;) {
        const W2cCity *city = &map->cities[i];
        if (terrain_class(turn, city->position) == 10) {
            if (city->owner == side) {
                ++p->settings[1];
                ++p->turns_held[i];
                if (!p->role[i])
                    p->role[i] = 1;
                continue;
            }
            p->settings[4] += p->flags[i] & 1;
            ++p->settings[city->owner == 15 ? 3 : 2];
        }
        p->role[i] = p->turns_held[i] = 0;
    }
    if (!p->settings[1])
        return;
    for (int i = map->city_count; i-- > 0;) {
        if (p->role[i] == 8 && p->settings[4] && p->settings[0x24 / 2] < 5 && (p->flags[i] & 2))
            p->role[i] = 11;
        if (p->role[i] == 1)
            p->role[i] = w2c_neutralNeighbours(turn, i, NULL, NULL) ? 3 : 5;
    }
    ++p->settings[0];
}
