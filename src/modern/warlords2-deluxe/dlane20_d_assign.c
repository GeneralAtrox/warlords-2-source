#include "dlane20_d.h"

/* A temple gives the selected hero a quest (Deluxe 2.2.4, 9fbe:0d08). */

enum { QUEST_HERO = 0, QUEST_ITEM = 1, QUEST_UNIT = 2, QUEST_SIDE = 3, QUEST_CAPTURE = 4, QUEST_RAZE = 5,
       QUEST_GOLD = 6 };
enum { EVENT_QUEST_GIVEN = 3, QUEST_TYPES = 11, TRIES = 200, NEAR_TRIES = 100, UNIT_TRIES = 5, ITEM_LOST = 2,
       RAZE_RANGE = 60, BONUS = 50 };

typedef struct {
    uint8_t *state;
    const uint8_t *armies, *map, *selected;
    uint8_t *item_x, *item_y;
    int32_t quest;
    int16_t temple, side;
    int16_t target;
} Ask;

/* The selected army (ds:0x8048, a far pointer into the army records). */
static const uint8_t *selected_army(const Ask *a)
{
    return a->armies + (uint16_t)((uint16_t)l20d_rd16(a->selected, 0) - L20D_ARMY_BASE);
}

static uint32_t selected_far(const Ask *a)
{
    return (uint32_t)(uint16_t)l20d_rd16(a->selected, 0) | (uint32_t)(uint16_t)l20d_rd16(a->selected, 2) << 16;
}

static int16_t dice(int16_t count, int16_t sides, int16_t add)
{
    return W2D_CALL(w2d_l20_d_dice)(count, sides, add);
}

static int enemy_hero(const Ask *a, int16_t i)
{
    const uint8_t *army = l20d_army(a->armies, i);
    return army[L20D_ARMY_TYPE] == L20D_HERO_TYPE && (int8_t)army[L20D_ARMY_OWNER] != a->side &&
           W2D_CALL(w2d_l20_d_hostile)((int8_t)army[L20D_ARMY_OWNER]);
}

/* Type 0: a random enemy hero of a hostile side (the n-th counting down from the last army). */
static int kill_hero(Ask *a)
{
    int16_t i, n = 0, pick;
    for (i = l20d_rd16(a->state, L20D_ARMY_COUNT); i-- != 0;)
        if (enemy_hero(a, i))
            ++n;
    if (n <= 0)
        return 0;
    pick = dice(1, n, 0);
    n = 0;
    for (i = l20d_rd16(a->state, L20D_ARMY_COUNT); i-- != 0;)
        if (enemy_hero(a, i) && ++n == pick)
            break;
    a->target = i;
    return 1;
}

/* An item lying on the map (state 2) that fails the item test, within `range` squares of the selected army on
   both axes; 8f1a:0cee gives its square. */
static int item_near(const Ask *a, int16_t item, int16_t range)
{
    W2D_CALL(w2d_l20_d_itemPlace)(item, a->item_x, a->item_y);
    if (a->state[L20D_ITEMS + L20D_ITEM_SIZE * item + L20D_ITEM_STATE] != ITEM_LOST)
        return 0;
    if (l20d_item_test(a->state, item))
        return 0;
    if (l20d_abs16((int16_t)(l20d_rd16(selected_army(a), 0) - l20d_rd16(a->item_x, 0))) >= range)
        return 0;
    return l20d_abs16((int16_t)(l20d_rd16(selected_army(a), 2) - l20d_rd16(a->item_y, 0))) < range;
}

/* Type 1: a random lost item near the hero (30 squares from a temple, else 50). Its square is shown, a ruin
   there becomes explored for the side and sent, and the side's view is redrawn. */
static int find_item(Ask *a)
{
    int16_t range = a->temple ? 30 : 50, i, n = 0, pick, ruin;
    for (i = 0; i < L20D_ITEM_COUNT; ++i)
        if (item_near(a, i, range))
            ++n;
    if (n <= 0)
        return 0;
    pick = dice(1, n, 0);
    n = 0;
    for (i = 0; i < L20D_ITEM_COUNT; ++i)
        if (item_near(a, i, range) && ++n == pick)
            break;
    l20d_wr16(a->state, a->quest + L20D_Q_TARGET, i);
    W2D_CALL(w2d_l20_d_itemPlace)(i, a->item_x, a->item_y);
    int16_t x = l20d_rd16(a->item_x, 0), y = l20d_rd16(a->item_y, 0);
    W2D_CALL(w2d_l20_d_showSite)(x, y);
    ruin = W2D_CALL(w2d_l20_d_ruinAt)(x, y);
    if (ruin >= 0) {
        int32_t seen = L20D_RUINS + L20D_RUIN_SIZE * ruin + L20D_RUIN_SEEN;
        l20d_wr16(a->state, seen, (int16_t)((uint16_t)l20d_rd16(a->state, seen) | l20d_side_bit(a->state)));
        W2D_CALL(w2d_l20_d_sendRuin)(ruin);
        W2D_CALL(w2d_l20_d_markSite)(1, x, y);
    }
    W2D_CALL(w2d_l20_d_viewSide)(l20d_rd16(a->state, L20D_SIDE));
    return -1;
}

/* An army on the map (x and y not negative) of side `owner`, or any hostile side's army of unit type `type`. */
static int on_map(const uint8_t *army)
{
    return l20d_rd16(army, 0) >= 0 && l20d_rd16(army, 2) >= 0;
}

/* Type 2: a unit type (89e7:11f6, five tries) that some hostile side has on the map. */
static int kill_unit(Ask *a)
{
    int16_t found = 0, type = 0;
    for (int16_t k = 0; k < UNIT_TRIES && !found; ++k) {
        type = W2D_CALL(w2d_l20_d_heroAllyType)(0);
        for (int16_t i = l20d_rd16(a->state, L20D_ARMY_COUNT); i-- != 0;) {
            const uint8_t *army = l20d_army(a->armies, i);
            int8_t owner = (int8_t)army[L20D_ARMY_OWNER];
            if ((int8_t)army[L20D_ARMY_TYPE] == type && owner != a->side && W2D_CALL(w2d_l20_d_hostile)(owner) &&
                on_map(army)) {
                found = 1;
                break;
            }
        }
    }
    a->target = type;
    return found;
}

/* Type 3: 11..22 armies (1d12+10) of a random living hostile side that has at least that many on the map. */
static int kill_side(Ask *a)
{
    int16_t k, enemy = 0, amount, n = 0;
    if (l20d_rd16(a->state, L20D_NO_CITY_QUESTS))
        return 0;
    for (k = 0; k < TRIES; ++k) {
        enemy = dice(1, 8, -1);
        if (l20d_rd16(a->state, L20D_SIDE) == enemy || l20d_rd16(a->state, L20D_ALIVE + 2 * enemy) == 0)
            continue;
        if (W2D_CALL(w2d_l20_d_hostile)(enemy))
            break;
    }
    if (k >= TRIES)
        return 0;
    amount = dice(1, 12, 10);
    for (int16_t i = l20d_rd16(a->state, L20D_ARMY_COUNT); i-- != 0;) {
        const uint8_t *army = l20d_army(a->armies, i);
        if ((int8_t)army[L20D_ARMY_OWNER] == enemy && on_map(army))
            ++n;
    }
    if (amount > n)
        return 0;
    l20d_wr16(a->state, a->quest + L20D_Q_TARGET, enemy);
    l20d_wr16(a->state, a->quest + L20D_Q_AMOUNT, amount);
    l20d_wr16(a->state, a->quest + L20D_Q_PROGRESS, 0);
    return -1;
}

/* A city of a hostile side (not the side's own, still a city). */
static int hostile_city(const Ask *a, int16_t city)
{
    int32_t c = l20d_city(city);
    int8_t owner = (int8_t)a->state[c + L20D_CITY_OWNER];
    if (owner == a->side)
        return 0;
    if (l20d_class_at(a->state, a->map, l20d_rd16(a->state, c), l20d_rd16(a->state, c + 2)) != L20D_CITY_CLASS)
        return 0;
    return W2D_CALL(w2d_l20_d_hostile)(owner);
}

static int16_t distance_to(const Ask *a, int16_t city)
{
    int32_t c = l20d_city(city);
    const uint8_t *army = selected_army(a);
    return W2D_CALL(w2d_l20_d_distance)(l20d_rd16(army, 0), l20d_rd16(army, 2), l20d_rd16(a->state, c),
                                        l20d_rd16(a->state, c + 2));
}

/* Type 4: the best-scoring hostile city: 1d50, +50 within 40 squares of a temple (else 60), +1d50 more when
   its owner is not neutral and is hostile. */
static int capture_city(Ask *a)
{
    int16_t best = -1, top = 0;
    if (l20d_rd16(a->state, L20D_NO_CITY_QUESTS))
        return 0;
    for (int16_t c = l20d_rd16(a->state, L20D_CITY_COUNT); c-- != 0;) {
        int16_t range = a->temple ? 40 : 60, score;
        if (!hostile_city(a, c))
            continue;
        score = dice(1, 50, 0);
        if (distance_to(a, c) < range)
            score = (int16_t)(score + BONUS);
        uint8_t owner = a->state[l20d_city(c) + L20D_CITY_OWNER];
        if (owner != L20D_NEUTRAL && W2D_CALL(w2d_l20_d_hostile)((int8_t)owner))
            score = (int16_t)(score + dice(1, 50, 0));
        if (score > top) {
            top = score;
            best = c;
        }
    }
    a->target = best;
    return best != -1;
}

/* Type 5 (razing allowed): a random hostile city within 60 squares, any after 100 tries. */
static int raze_city(Ask *a)
{
    int16_t k, city = 0;
    if (l20d_rd16(a->state, L20D_NO_CITY_QUESTS) || l20d_rd16(a->state, L20D_RAZING) == 0)
        return 0;
    for (k = 0; k < TRIES; ++k) {
        city = dice(1, l20d_rd16(a->state, L20D_CITY_COUNT), -1);
        if (!hostile_city(a, city))
            continue;
        if (distance_to(a, city) <= RAZE_RANGE || k >= NEAR_TRIES)
            break;
    }
    if (k >= TRIES)
        return 0;
    a->target = city;
    return 1;
}

/* The quest type for this try: from a temple 4 or 5 (one in five when razing is allowed), then 3, then 6;
   otherwise a random entry of the table ds:0x2482. */
static int16_t quest_type(const Ask *a, int16_t tries, int16_t type, const uint8_t *types)
{
    if (!a->temple)
        return l20d_rd16(types, 2 * dice(1, QUEST_TYPES, -1));
    if (tries == 1)
        return dice(1, 5, -1) == 0 && l20d_rd16(a->state, L20D_RAZING) != 0 ? QUEST_RAZE : QUEST_CAPTURE;
    if (tries == 2)
        return QUEST_SIDE;
    if (tries == 3)
        return QUEST_GOLD;
    return type;
}

/* 2.2.4 9fbe:0d08: records the quest event (kind 3) at the selected army's square, then tries quest types until
   one has a target (table 9fbe:1650): the quest record gets active, the hero (76ab:004c), the type, the target
   and, for types 3 and 6, the amount and progress. The record is sent in the end. */
void w2d_assignHeroQuest(int16_t temple, uint8_t *state, const uint8_t *armies, const uint8_t *map,
                         const uint8_t *selected, const uint8_t *types, uint8_t *item_x, uint8_t *item_y)
{
    Ask a = {state, armies, map, selected, item_x, item_y, l20d_quest(state), temple, l20d_rd16(state, L20D_SIDE), 0};
    int16_t tries = 0, type = 0;
    int got = 0;
    const uint8_t *army = selected_army(&a);
    W2D_CALL(w2d_l20_d_addEvent)(l20d_rd16(state, L20D_SIDE), EVENT_QUEST_GIVEN, l20d_rd16(army, 0),
                                 l20d_rd16(army, 2), l20d_name_far(army));
    while (!got) {
        ++tries;
        int16_t hero = W2D_CALL(w2d_l20_d_armyNumber)(selected_far(&a));
        type = quest_type(&a, tries, type, types);
        l20d_wr16(state, a.quest, 1);
        l20d_wr16(state, a.quest + L20D_Q_HERO, hero);
        l20d_wr16(state, a.quest + L20D_Q_TYPE, type);
        switch (type) {
        case QUEST_HERO: got = kill_hero(&a); break;
        case QUEST_ITEM: got = find_item(&a); break;
        case QUEST_UNIT: got = kill_unit(&a); break;
        case QUEST_SIDE: got = kill_side(&a); break;
        case QUEST_CAPTURE: got = capture_city(&a); break;
        case QUEST_RAZE: got = raze_city(&a); break;
        case QUEST_GOLD:
            l20d_wr16(state, a.quest + L20D_Q_TARGET, 0);
            l20d_wr16(state, a.quest + L20D_Q_PROGRESS, 0);
            l20d_wr16(state, a.quest + L20D_Q_AMOUNT, dice(3, 300, 500));
            got = -1;
            break;
        default: got = -1; break;
        }
        if (got > 0)
            l20d_wr16(state, a.quest + L20D_Q_TARGET, a.target);
    }
    W2D_CALL(w2d_l20_d_setQuest)(l20d_rd16(state, L20D_SIDE));
}
