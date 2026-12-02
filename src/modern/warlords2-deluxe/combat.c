#include "combat_internal.h"
#include <string.h>

static int16_t word(int32_t value)
{
    uint16_t bits = (uint16_t)value;
    return (int16_t)(bits <= INT16_MAX ? (int32_t)bits : (int32_t)bits - 65536);
}

void w2d_srand(uint32_t *seed, uint16_t value)
{
    *seed = value;
}

int16_t w2d_rand(uint32_t *seed)
{
    *seed = *seed * UINT32_C(0x015a4e35) + 1;
    return (int16_t)((*seed >> 16) & 0x7fff);
}

static int binary_exponent(uint16_t value)
{
    int exponent = 0;
    while (value >>= 1) ++exponent;
    return exponent;
}

/* DOS divides in 80-bit extended precision, multiplies by the number of faces,
 * adds one and truncates. Only an exactly integral product can cross an integer
 * boundary during those intermediate roundings. Reproduce that case using the
 * quotient remainder at the 64th significant bit, also on double-only hosts. */
static int32_t scale_roll(uint16_t roll, int16_t faces)
{
    const int32_t divisor = 32767;
    int32_t product = (int32_t)roll * faces;
    int32_t result = (product + divisor) / divisor;
    if (!roll || roll == divisor || product % divisor) return result;

    uint16_t magnitude = (uint16_t)(product < 0 ? -product / divisor : product / divisor);
    int power_of_two = (magnitude & (magnitude - 1u)) == 0;
    if (magnitude <= 1 || (faces > 0 && power_of_two)) return result;
    int quotient_exponent = binary_exponent(roll) - 15;
    /* Since 2^15 = 1 modulo 32767, the remainder fits in 32 bits. */
    int shift = (63 - quotient_exponent) % 15;
    int32_t remainder = ((int32_t)roll << shift) % divisor;
    if (remainder > divisor / 2) return result;
    int distance = binary_exponent(magnitude) - quotient_exponent;
    if (faces < 0 && power_of_two) --distance;
    int32_t absolute_faces = faces < 0 ? -(int32_t)faces : faces;
    if (2 * remainder * absolute_faces > (divisor << distance))
        result += faces > 0 ? -1 : 1;
    return result;
}

int16_t w2d_xDice(uint32_t *seed, int16_t count, int16_t faces, int16_t modifier)
{
    if (!faces) return modifier;
    int16_t sum = 0;
    for (int16_t i = 0; i < count; ++i) {
        sum = word((int32_t)sum + scale_roll((uint16_t)w2d_rand(seed), faces));
    }
    sum = word((int32_t)sum + modifier);
    int16_t low = word((int32_t)count + modifier);
    int16_t high = word((int32_t)count * faces + modifier);
    if (sum < low) return low;
    return sum > high ? high : sum;
}

int16_t w2d_runFight(W2DBattle *b)
{
    int att = 0, def = 0;
    b->casualties = 0;
    b->unopposed = b->attackers.count == 0 || b->defenders.count == 0;
    if (b->unopposed) return 1;
    while (att < b->attackers.count && def < b->defenders.count) {
        int att_strength = b->attackers.strength[att] > 0 ? b->attackers.strength[att] : 1;
        int def_strength = b->defenders.strength[def] > 0 ? b->defenders.strength[def] : 1;
        int16_t round = 0;
        for (;;) {
            int16_t faces = b->large_dice ? 24 : 20;
            int def_roll = w2d_xDice(&b->seed, 1, faces, 0);
            int att_roll = w2d_xDice(&b->seed, 1, faces, 0);
            if (round > 10000) {
                def_roll = 0;
                att_roll = 100;
            }
            round = word((int32_t)round + 1);
            if (def_roll <= def_strength && att_roll > att_strength) {
                if (b->tutorial && b->attackers.types[att] == 28 && b->attacker_human && b->defender_side == 15)
                    continue;
                if (--b->attackers.hits[att] < 0) {
                    b->attackers.alive[att++] = 0;
                    b->losses[b->casualties++] = 1;
                    break;
                }
            } else if (att_roll <= att_strength && def_roll > def_strength && --b->defenders.hits[def] < 0) {
                b->defenders.alive[def++] = 0;
                b->losses[b->casualties++] = 0;
                break;
            }
        }
    }
    return def == b->defenders.count;
}

void w2d_clearArmyRecord(W2DArmy *army)
{
    memset(army, 0, sizeof(*army));
    army->position.x = army->position.y = -1;
    army->order.x = army->order.y = -1;
    army->type = army->owner = -1;
    army->bytes14to17[2] = 255;
}

int16_t w2d_getCityAt(const W2DCity *cities, int16_t count, int16_t x, int16_t y)
{
    for (int16_t i = 0; i < count; ++i) {
        W2DPoint origin = cities[i].position;
        if ((origin.x == x || origin.x == word((int32_t)x - 1)) &&
            (origin.y == y || origin.y == word((int32_t)y - 1))) return i;
    }
    return -1;
}

static void notify(W2DFieldRoster *roster, W2DBattleEvent event, W2DPoint point,
                   int16_t value, W2DArmy *army)
{
    if (roster->event) roster->event(roster->context, event, point, value, army);
}

static int ordinary_side(const W2DCombatSide *side, W2DArmy *const *records, int limit)
{
    if (side->count < 0 || side->count > limit) return 0;
    for (int i = 0; i < side->count; ++i)
        if (!records[i] || side->types[i] == 28 || records[i]->type == 28) return 0;
    return 1;
}

static void apply_field_losses(const W2DCombatSide *side, W2DArmy *const *records,
                               W2DFieldRoster *roster, W2DPoint point)
{
    for (int i = 0; i < side->count; ++i) {
        if (!side->alive[i]) {
            w2d_clearArmyRecord(records[i]);
            notify(roster, W2D_BATTLE_REMOVE, point, 0, records[i]);
        } else if (records[i]->owner != -1) {
            notify(roster, W2D_BATTLE_SYNC, point, 0, records[i]);
        }
    }
}

int16_t w2d_resolveFieldEncounter(W2DArmyOrders *orders, int16_t move_result,
                                  W2DBattle *battle, W2DFieldRoster *roster)
{
    W2DPoint point = orders->encounter;
    if (move_result != 3 || roster->tile_class == 10 ||
        point.x < 0 || point.y < 0 || point.x >= W2D_MAP_WIDTH || point.y >= W2D_MAP_HEIGHT ||
        !ordinary_side(&battle->attackers, roster->attackers, W2D_MAX_ATTACKERS) ||
        !ordinary_side(&battle->defenders, roster->defenders, W2D_MAX_DEFENDERS))
        return -1;

    int16_t won = w2d_runFight(battle);
    w2d_applyOrdinaryBattleResult(orders, battle, roster, point, won, -1);
    return won;
}

void w2d_applyOrdinaryBattleResult(W2DArmyOrders *orders, W2DBattle *battle,
                                   W2DFieldRoster *roster, W2DPoint owner_tile, int16_t won, int16_t capture_note)
{
    W2DArmyMap *map = orders->map;
    W2DPoint point = orders->encounter;
    notify(roster, W2D_BATTLE_STATISTICS, point, 0, NULL);
    notify(roster, W2D_BATTLE_HISTORY, point, 0, NULL);
    if (capture_note >= 0) notify(roster, W2D_BATTLE_CAPTURE_HISTORY, point, capture_note, NULL);
    map->selected = NULL;
    memset(map->group, 0, sizeof(map->group));
    orders->group_count = 0;
    for (int i = 0; i < battle->attackers.count; ++i) {
        if (battle->attackers.alive[i]) {
            map->selected = roster->attackers[i];
            map->group[orders->group_count++] = map->selected;
        }
    }
    apply_field_losses(&battle->attackers, roster->attackers, roster, point);
    apply_field_losses(&battle->defenders, roster->defenders, roster, point);
    notify(roster, W2D_BATTLE_COUNT_CITIES, point, 0, NULL);
    notify(roster, W2D_BATTLE_ARMY_TOTALS, point, 0, NULL);
    notify(roster, W2D_BATTLE_CITY_TOTALS, point, 0, NULL);
    uint8_t *flags = &map->tiles[2 * ((unsigned)owner_tile.y * W2D_MAP_WIDTH + owner_tile.x) + 1];
    int16_t owner = won ? roster->attacker_side : battle->defender_side;
    *flags = (uint8_t)((*flags & 0xf0) | (owner & 15));
    notify(roster, W2D_BATTLE_SET_OWNER, owner_tile, owner, NULL);
    if (!won) {
        notify(roster, W2D_BATTLE_REFRESH, point, 0, NULL);
    } else {
        notify(roster, W2D_BATTLE_DRAW, owner_tile, 0, NULL);
        notify(roster, W2D_BATTLE_DRAW_SECOND, owner_tile, 1, NULL);
        if (roster->original_flags & 0x20) {
            map->tiles[2 * ((unsigned)point.y * W2D_MAP_WIDTH + point.x) + 1] &= 0xdf;
            notify(roster, W2D_BATTLE_REQUEST_REFRESH, point, 0, NULL);
            notify(roster, W2D_BATTLE_REFRESH, point, 0, NULL);
        }
    }
}
