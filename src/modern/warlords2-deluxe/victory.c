#include "victory.h"
#include <stddef.h>

enum {
    DEFENCE = 0x14,
    OWNER = 0x15,
    PRODUCTION = 0x16,
    BUILDING = 0x2c,
    BUILDING_ON = 0x2d,
    PREVIOUS_OWNER = 0x2f,
    VECTOR = 0x31,
    VECTOR_X = 0x33,
    VECTOR_Y = 0x35
};

static int16_t signed_word(int32_t value)
{
    uint16_t bits = (uint16_t)value;
    return (int16_t)(bits <= INT16_MAX ? (int32_t)bits : (int32_t)bits - 65536);
}

static int16_t read_word(const uint8_t *b) { return signed_word((int32_t)b[0] + 256 * (int32_t)b[1]); }

static void event(W2DVictory *v, W2DVictoryEvent kind, int16_t a, int16_t b)
{
    if (v->event)
        v->event(v->context, kind, a, b);
}

int16_t w2d_countCityProduction(const W2DCityRecord *city)
{
    int16_t n = 0;
    for (int i = 0; i < 4; ++i)
        if (city->bytes[PRODUCTION + i] < 128)
            ++n;
    return n;
}

int16_t w2d_cityProductionLevel(const W2DCityRecord *city)
{
    return w2d_countCityProduction(city) < 3 ? 1 : 2;
}

/* Retail scenarios keep active slots contiguous. As in the DOS unit-definition
 * reader, a missing ID leaves the previous lookup buffer intact. */
static int16_t production_gold(const W2DVictory *v, int16_t type, int16_t *last)
{
    if (type >= 0 && type < 29)
        *last = v->unit_costs[type];
    int16_t magnitude = *last < 0 ? signed_word(-(int32_t)*last) : *last;
    return magnitude / 2;
}

int16_t w2d_findPillageAmount(const W2DVictory *v, int16_t index)
{
    const W2DCityRecord *city = &v->game->cities[index];
    int count = w2d_countCityProduction(city);
    int16_t last = v->initial_lookup_cost;
    return count ? production_gold(v, (int8_t)city->bytes[PRODUCTION + count - 1], &last) : 0;
}

int16_t w2d_findSackAmount(const W2DVictory *v, int16_t index)
{
    const W2DCityRecord *city = &v->game->cities[index];
    int count = w2d_countCityProduction(city);
    int16_t total = 0, last = v->initial_lookup_cost;
    for (int i = 1; i < count; ++i)
        total = signed_word((int32_t)total +
                            production_gold(v, (int8_t)city->bytes[PRODUCTION + i], &last));
    return total;
}

static void lose_slot(W2DVictory *v, W2DCityRecord *city, int slot, int16_t *last)
{
    int n = v->loss.count;
    v->loss.types[n] = (int8_t)city->bytes[PRODUCTION + slot];
    v->loss.gold[n] = production_gold(v, v->loss.types[n], last);
    v->loss.total = signed_word((int32_t)v->loss.total + v->loss.gold[n]);
    ++v->loss.count;
    city->bytes[PRODUCTION + slot] = 255;
}

void w2d_pillageProduction(W2DVictory *v, int16_t index)
{
    W2DCityRecord *city = &v->game->cities[index];
    int count = w2d_countCityProduction(city);
    v->loss.count = v->loss.total = 0;
    if (count) {
        int16_t last = v->initial_lookup_cost;
        v->loss.remaining = (int16_t)(count - 1);
        lose_slot(v, city, count - 1, &last);
        city->bytes[DEFENCE] = (uint8_t)w2d_cityProductionLevel(city);
    }
}

void w2d_sackProduction(W2DVictory *v, int16_t index)
{
    W2DCityRecord *city = &v->game->cities[index];
    int count = w2d_countCityProduction(city);
    v->loss.count = v->loss.total = 0;
    v->loss.remaining = 1;
    if (count > 1) {
        int16_t last = v->initial_lookup_cost;
        for (int i = 1; i < count; ++i)
            lose_slot(v, city, i, &last);
        city->bytes[DEFENCE] = (uint8_t)w2d_cityProductionLevel(city);
    }
}

int16_t w2d_razeCityMap(W2DVictory *v, int16_t x, int16_t y)
{
    int16_t index = w2d_getCityAt(v->game->movement_cities, v->game->city_count, x, y);
    if (index < 0)
        return -1;
    uint8_t *city = v->game->cities[index].bytes;
    int16_t cx = read_word(city), cy = read_word(city + 2);
    uint8_t sprite = (uint8_t)(0xa0 + 2 * city[OWNER]);
    city[OWNER] = city[PREVIOUS_OWNER] = 15;
    v->game->movement_cities[index].owner = 15;
    for (int i = 0; i < 4; ++i) {
        unsigned at = 2u * ((unsigned)(cy + (i >> 1)) * W2D_MAP_WIDTH + cx + (i & 1));
        v->map->tiles[at] = (uint8_t)(sprite + (i & 1) + 16 * (i >> 1));
    }
    city[VECTOR] = city[VECTOR + 1] = 0;
    for (int i = 0; i < v->game->city_count; ++i) {
        uint8_t *other = v->game->cities[i].bytes;
        if (read_word(other + VECTOR) && read_word(other + VECTOR_X) == cx &&
            read_word(other + VECTOR_Y) == cy) {
            other[BUILDING_ON] = 0;
            other[BUILDING] = 255;
            for (int j = VECTOR; j < VECTOR_Y + 2; ++j)
                other[j] = 0;
        }
    }
    return index;
}

static void update_penalty(W2DVictory *v, int16_t side, int16_t penalty)
{
    v->penalties[side] = signed_word((int32_t)v->penalties[side] + penalty);
}

void w2d_msgRaze(W2DVictory *v, int16_t side, int16_t index, int16_t penalty)
{
    uint8_t *city = v->game->cities[index].bytes;
    w2d_razeCityMap(v, read_word(city), read_word(city + 2));
    update_penalty(v, side, penalty);
    event(v, W2D_VICTORY_NOTICE, index, 1);
    if (v->raze_visible)
        event(v, W2D_VICTORY_RAZE_DRAW, read_word(city), read_word(city + 2));
    if (v->show_ui)
        event(v, W2D_VICTORY_NEWS, 2, 0);
}

static void deposit(W2DVictory *v, int16_t side, int16_t amount)
{
    int32_t total = (int32_t)v->game->gold[side] + amount;
    v->game->gold[side] = signed_word(total > 30000 ? 30000 : total);
}

static void report_loot(W2DVictory *v, int16_t side, int16_t index, int16_t penalty, int16_t amount,
                        int sack)
{
    update_penalty(v, side, penalty);
    event(v, W2D_VICTORY_NOTICE, index, sack ? 3 : 2);
    if (v->show_ui) {
        if (v->player_levels[side] == 0)
            event(v, W2D_VICTORY_PRODUCTION_LOSSES, (int16_t)sack, 0);
        else
            event(v, W2D_VICTORY_NEWS, 1, amount);
    }
    event(v, W2D_VICTORY_TREASURY, 0, 0);
}

void w2d_msgSack(W2DVictory *v, int16_t side, int16_t city, int16_t penalty)
{
    int16_t amount = w2d_findSackAmount(v, city);
    w2d_sackProduction(v, city);
    deposit(v, side, amount);
    report_loot(v, side, city, penalty, amount, 1);
}

void w2d_msgPillage(W2DVictory *v, int16_t side, int16_t city, int16_t penalty)
{
    int16_t amount = w2d_findPillageAmount(v, city);
    deposit(v, side, amount);
    w2d_pillageProduction(v, city);
    report_loot(v, side, city, penalty, amount, 0);
}

static void finish_command(W2DVictory *v)
{
    if ((!v->network || v->show_ui) && v->player_levels[v->side] == 1)
        event(v, W2D_VICTORY_COMMIT, 0, 0);
}

void w2d_sendRazeOrder(W2DVictory *v, int16_t side, int16_t city, int16_t newly_captured)
{
    int16_t penalty =
        (uint8_t)newly_captured ? w2d_xDice(v->seed, 1, 15, 0) + 10 : w2d_xDice(v->seed, 1, 25, 0) + 25;
    event(v, W2D_VICTORY_COMMAND, 0x53, penalty);
    w2d_msgRaze(v, side, city, penalty);
    finish_command(v);
}

void w2d_sendPillageOrder(W2DVictory *v, int16_t side, int16_t city)
{
    int16_t penalty = w2d_xDice(v->seed, 1, 5, 0);
    event(v, W2D_VICTORY_COMMAND, 0x52, penalty);
    w2d_msgPillage(v, side, city, penalty);
    finish_command(v);
}

void w2d_sendSackOrder(W2DVictory *v, int16_t side, int16_t city)
{
    int16_t penalty = w2d_xDice(v->seed, 1, 10, 0) + 5;
    event(v, W2D_VICTORY_COMMAND, 0x51, penalty);
    w2d_msgSack(v, side, city, penalty);
    finish_command(v);
}

uint8_t w2d_victoryLegal(W2DVictory *v)
{
    uint8_t mask = 1;
    event(v, W2D_VICTORY_CONTROL, 1, 0);
    int16_t enabled = w2d_findPillageAmount(v, v->city) != 0;
    if (enabled)
        mask |= 2;
    event(v, W2D_VICTORY_CONTROL, 2, enabled ? 0 : 2);
    enabled = w2d_findSackAmount(v, v->city) != 0;
    if (enabled)
        mask |= 4;
    event(v, W2D_VICTORY_CONTROL, 3, enabled ? 0 : 2);
    if (v->razing_allowed)
        mask |= 8;
    event(v, W2D_VICTORY_CONTROL, 4, v->razing_allowed ? 0 : 2);
    event(v, W2D_VICTORY_DRAW_CONTROLS, 0, 0);
    return mask;
}

static int default_choice(W2DVictory *v)
{
    if (v->quest_hero) {
        if (v->quest_type == 5 && v->quest_city == v->city)
            return W2D_RAZE;
        if (v->quest_type == 6) {
            if (w2d_findSackAmount(v, v->city))
                return W2D_SACK;
            if (w2d_findPillageAmount(v, v->city))
                return W2D_PILLAGE;
        }
    }
    return W2D_OCCUPY;
}

int16_t w2d_beginConquest(W2DVictory *v, int16_t side, int16_t previous_owner, int16_t city)
{
    v->active = 1;
    v->side = side;
    v->previous_owner = previous_owner == 15 ? side : previous_owner;
    v->city = city;
    return (int16_t)default_choice(v);
}

static void close_menu(W2DVictory *v, int razing)
{
    event(v, W2D_VICTORY_CLOSE, 0, 0);
    if (razing)
        event(v, W2D_VICTORY_RAZE_MESSAGE, v->city, 0);
    event(v, W2D_VICTORY_MAP_PANEL, razing ? 1 : 0, razing ? 0 : 1);
    v->active = 0;
}

void w2d_openOccupiedProduction(W2DVictory *v)
{
    W2DProductionPanel *panel = &v->panel;
    panel->action = 0;
    if (panel->mode != 2 || panel->city != v->city || panel->open_windows <= 0) {
        const uint8_t *city = v->game->cities[v->city].bytes;
        panel->mode = 2;
        panel->city = v->city;
        panel->x = read_word(city);
        panel->y = read_word(city + 2);
        panel->selected_slot = (int8_t)city[BUILDING_ON] < 1 ? -1 : (int8_t)city[BUILDING];
    }
    event(v, W2D_VICTORY_PRODUCTION_PANEL, v->city, 2);
}

void w2d_chooseOccupy(W2DVictory *v)
{
    close_menu(v, 0);
    event(v, W2D_VICTORY_NEWS, 4, 0);
    w2d_openOccupiedProduction(v);
}

void w2d_choosePillage(W2DVictory *v)
{
    if (v->show_ui && !v->player_levels[v->side])
        close_menu(v, 0);
    w2d_sendPillageOrder(v, v->side, v->city);
}

void w2d_chooseSack(W2DVictory *v)
{
    if (v->show_ui && !v->player_levels[v->side])
        close_menu(v, 0);
    w2d_sendSackOrder(v, v->side, v->city);
}

void w2d_chooseRaze(W2DVictory *v)
{
    if (v->show_ui && !v->player_levels[v->side])
        close_menu(v, 1);
    w2d_sendRazeOrder(v, v->side, v->city, 1);
}

int16_t w2d_victoryEvent(W2DVictory *v, int16_t type, int16_t value)
{
    int16_t choice = 0;
    if (type == 5) {
        switch (value) {
        case 13:
            choice = (int16_t)default_choice(v);
            break;
        case 'O':
        case 'o':
            choice = W2D_OCCUPY;
            break;
        case 'P':
        case 'p':
            choice = W2D_PILLAGE;
            break;
        case 'S':
        case 's':
            choice = W2D_SACK;
            break;
        case 'R':
        case 'r':
            choice = W2D_RAZE;
            break;
        case 241:
            event(v, W2D_VICTORY_HELP, 0, 0);
            break;
        }
        if (choice) {
            event(v, W2D_VICTORY_BUTTON, choice, 1);
            event(v, W2D_VICTORY_DELAY, 1, 0);
            event(v, W2D_VICTORY_BUTTON, choice, 0);
        }
    } else if (type == 9)
        choice = value;
    else if (type == 18)
        event(v, W2D_VICTORY_INPUT, 10, value);
    if (choice < 1 || choice > 4)
        return 0;

    switch (choice) {
    case W2D_OCCUPY:
        w2d_chooseOccupy(v);
        break;
    case W2D_PILLAGE:
        w2d_choosePillage(v);
        break;
    case W2D_SACK:
        w2d_chooseSack(v);
        break;
    case W2D_RAZE:
        w2d_chooseRaze(v);
        break;
    }
    return 1;
}
