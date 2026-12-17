#include "dlane20_d.h"

/* A game event's effect on the side's hero quest (Deluxe 2.2.4, 9fbe:20be). */

enum { KIND_CHECK = -1, KIND_BATTLE = 0, KIND_LOOTED = 1, KIND_RAZED = 2, KIND_ITEM = 3, KIND_CAPTURED = 4 };
enum { QUEST_HERO = 0, QUEST_ITEM = 1, QUEST_UNIT = 2, QUEST_SIDE = 3, QUEST_CAPTURE = 4, QUEST_RAZE = 5,
       QUEST_GOLD = 6 };
enum { MSG_HERO_LOST = 0x21, MSG_CITY_GONE = 0x22, MSG_NOT_SEEN = 0x23, MSG_RAZE_OWN = 0x24, MSG_LOOT_OWN = 0x25,
       MSG_RAZED_AWAY = 0x26, MSG_CAPTURE_RAZED = 0x27, MSG_SIDE_GONE = 0x28, MSG_ITEM_GONE = 0x29,
       MSG_HERO_GONE = 0x2a, MSG_CITY_OWN = 0x2b, CLOSE_VIEWS = 3, ITEM_HELD = 3 };
/* The battle block from ds:0x8353: the losing side, then the casualty flags and unit types of the second list,
   the two list counts and the two far-pointer lists (army records). */
enum { B_LOSER = 0, B_ALIVE = 0x31, B_TYPES = 0x81, B_COUNT1 = 0xf1, B_COUNT2 = 0xf2, B_LIST1 = 0xf3,
       B_LIST2 = 0x113 };

typedef struct {
    uint8_t *state;
    const uint8_t *armies, *map, *battle;
    const int16_t *strings;
    int32_t quest;
    int16_t side, type, hero, target;
} Quest;

/* The failure message `text` (lines 0 and 1, the second read first), unless the computer is acting. */
static void tell(const Quest *q, int16_t text)
{
    if (W2D_CALL(w2d_l20_d_computerActing)())
        return;
    uint32_t second = W2D_CALL(w2d_l20_d_stringText)(*q->strings, text, 1);
    uint32_t first = W2D_CALL(w2d_l20_d_stringText)(*q->strings, text, 0);
    W2D_CALL(w2d_l20_d_messageBox)(first, second);
}

static int8_t city_owner(const Quest *q)
{
    return (int8_t)q->state[l20d_city(q->target) + L20D_CITY_OWNER];
}

static uint8_t city_class(const Quest *q)
{
    int32_t c = l20d_city(q->target);
    return l20d_class_at(q->state, q->map, l20d_rd16(q->state, c), l20d_rd16(q->state, c + 2));
}

static int city_quest(const Quest *q)
{
    return q->type == QUEST_RAZE || q->type == QUEST_CAPTURE;
}

/* Whether a far pointer of a battle list is army `army`'s record (2dc1:8880 + 22 * army). */
static int list_has(const Quest *q, int32_t at, int16_t army)
{
    return l20d_rd16(q->battle, at + 2) == L20D_ARMY_SEG &&
           l20d_rd16(q->battle, at) == (int16_t)(L20D_ARMY_BASE + L20D_ARMY_SIZE * army);
}

/* Whether the quest hero is in the first battle list. */
static uint8_t hero_seen(const Quest *q)
{
    for (int16_t j = 0; (int8_t)q->battle[B_COUNT1] > j; ++j)
        if (list_has(q, B_LIST1 + 4 * j, q->hero))
            return 1;
    return 0;
}

/* Adds to the progress; answers whether it reached the amount. */
static uint8_t advance(const Quest *q, int16_t by)
{
    l20d_wr16(q->state, q->quest + L20D_Q_PROGRESS, (int16_t)(l20d_rd16(q->state, q->quest + L20D_Q_PROGRESS) + by));
    return l20d_rd16(q->state, q->quest + L20D_Q_PROGRESS) >= l20d_rd16(q->state, q->quest + L20D_Q_AMOUNT);
}

/* KIND_CHECK: the quest fails when its city is no longer a city or is the side's, its hero is no hero, its side
   is gone or its item is lost. Answers 1 when it failed. */
static int check_target(const Quest *q)
{
    int16_t text = 0;
    if (q->type == QUEST_CAPTURE && city_class(q) != L20D_CITY_CLASS)
        text = MSG_CITY_GONE;
    else if (q->type == QUEST_RAZE && city_class(q) != L20D_CITY_CLASS)
        text = MSG_CITY_GONE;
    else if (city_quest(q) && city_owner(q) == q->side)
        text = MSG_CITY_OWN;
    else if (q->type == QUEST_HERO && l20d_army(q->armies, q->target)[L20D_ARMY_TYPE] != L20D_HERO_TYPE)
        text = MSG_HERO_GONE;
    else if (q->type == QUEST_SIDE && l20d_rd16(q->state, L20D_ALIVE + 2 * q->target) == 0)
        text = MSG_SIDE_GONE;
    else if (q->type == QUEST_ITEM &&
             q->state[L20D_ITEMS + L20D_ITEM_SIZE * q->target + L20D_ITEM_STATE] == 0)
        text = MSG_ITEM_GONE;
    if (text)
        tell(q, text);
    return text != 0;
}

/* KIND_BATTLE with the hero in the first list: counts the dead of the quest's side, or finds the dead unit type
   or hero in the second list. */
static uint8_t battle(const Quest *q)
{
    int16_t j, n = (int8_t)q->battle[B_COUNT2];
    if (q->type == QUEST_SIDE && (int8_t)q->battle[B_LOSER] == q->target) {
        int16_t dead = 0;
        for (j = 0; n > j; ++j)
            if (q->battle[B_ALIVE + j] == 0)
                ++dead;
        return advance(q, dead);
    }
    if (q->type == QUEST_UNIT) {
        for (j = 0; n > j; ++j)
            if (q->battle[B_ALIVE + j] == 0 && (int8_t)q->battle[B_TYPES + j] == q->target)
                return 1;
    } else if (q->type == QUEST_HERO) {
        for (j = 0; n > j; ++j)
            if (q->battle[B_ALIVE + j] == 0 && list_has(q, B_LIST2 + 4 * j, q->target))
                return 1;
    }
    return 0;
}

enum { GO_ON, GO_FAIL, GO_STOP };

/* KIND_CAPTURED (table entry 5): the capture quest is done when its city is the side's and the hero took part
   (else it ends without a reward); a raze quest fails then. */
static int captured(const Quest *q, uint8_t *done)
{
    uint8_t seen = hero_seen(q);
    if (q->type == QUEST_CAPTURE && city_owner(q) == q->side && city_class(q) == L20D_CITY_CLASS) {
        if (!seen) {
            l20d_wr16(q->state, q->quest, 0);
            tell(q, MSG_NOT_SEEN);
            return GO_STOP;
        }
        *done = 1;
    }
    if (q->type == QUEST_RAZE && city_owner(q) == q->side && city_class(q) == L20D_CITY_CLASS) {
        tell(q, MSG_RAZE_OWN);
        return GO_FAIL;
    }
    return GO_ON;
}

/* KIND_LOOTED (table entry 2): a city quest fails when its city is the side's; a pillage or sack with the hero
   in the first list adds `amount` to a gold quest. */
static int looted(const Quest *q, int16_t amount, uint8_t *done)
{
    uint8_t seen = hero_seen(q);
    if (city_quest(q) && city_owner(q) == q->side && city_class(q) == L20D_CITY_CLASS) {
        tell(q, MSG_LOOT_OWN);
        return GO_FAIL;
    }
    if (seen && q->type == QUEST_GOLD && advance(q, amount))
        *done = 1;
    return GO_ON;
}

/* KIND_RAZED (table entry 3): the raze quest is done when its city, now neutral and no longer a city, is the
   one under the hero (81e1:047e); a capture quest fails when its city is gone. */
static int razed(const Quest *q, uint8_t *done)
{
    uint8_t seen = hero_seen(q);
    if (q->type == QUEST_RAZE && q->state[l20d_city(q->target) + L20D_CITY_OWNER] == L20D_NEUTRAL &&
        city_class(q) != L20D_CITY_CLASS) {
        const uint8_t *hero = l20d_army(q->armies, q->hero);
        if (W2D_CALL(w2d_l20_d_cityAt)(l20d_rd16(hero, 0), l20d_rd16(hero, 2)) == q->target) {
            if (!seen) {
                l20d_wr16(q->state, q->quest, 0);
                tell(q, MSG_RAZED_AWAY);
                return GO_STOP;
            }
            *done = 1;
        }
    }
    if (q->type == QUEST_CAPTURE && city_class(q) != L20D_CITY_CLASS) {
        tell(q, MSG_CAPTURE_RAZED);
        return GO_FAIL;
    }
    return GO_ON;
}

/* 2.2.4 9fbe:20be: an event's effect on the side's active quest (table 9fbe:2a72 by kind + 1, -1..4). A quest
   whose hero changed sides fails; a quest done is closed, its follow-up routine stored at ds:0x9819, its reward
   chosen (1a08), granted (1e2d) and shown (165e) unless the computer is acting. The quest record is sent in the
   end. Answers whether the quest was done. battle is the block from ds:0x8353, reward the original's local bp-8
   the reward's value goes to. */
uint8_t w2d_checkHeroQuest(int16_t kind, int16_t unused, int16_t amount, int16_t callback_offset,
                           int16_t callback_segment, uint8_t *state, const uint8_t *armies, const uint8_t *map,
                           const uint8_t *battle_block, uint8_t *saved_callback, const int16_t *strings,
                           uint8_t *reward)
{
    Quest q = {state, armies, map, battle_block, strings, l20d_quest(state), l20d_rd16(state, L20D_SIDE), 0, 0, 0};
    uint8_t done = 0;
    int go = GO_ON;
    (void)unused;
    if (l20d_rd16(state, q.quest) == 0)
        return 0;
    q.type = l20d_rd16(state, q.quest + L20D_Q_TYPE);
    q.hero = l20d_rd16(state, q.quest + L20D_Q_HERO);
    q.target = l20d_rd16(state, q.quest + L20D_Q_TARGET);
    if ((int8_t)l20d_army(armies, q.hero)[L20D_ARMY_OWNER] != q.side) {
        tell(&q, MSG_HERO_LOST);
        go = GO_FAIL;
    } else if (kind == KIND_CHECK) {
        go = check_target(&q) ? GO_FAIL : GO_ON;
    } else if (kind == KIND_BATTLE) {
        if (hero_seen(&q))
            done = battle(&q);
    } else if (kind == KIND_LOOTED) {
        go = looted(&q, amount, &done);
    } else if (kind == KIND_RAZED) {
        go = razed(&q, &done);
    } else if (kind == KIND_ITEM) {
        int32_t item = L20D_ITEMS + L20D_ITEM_SIZE * q.target;
        if (q.type == QUEST_ITEM && state[item + L20D_ITEM_STATE] == ITEM_HELD &&
            l20d_rd16(state, item + L20D_ITEM_HERO) == q.hero) {
            state[item + L20D_ITEM_STATE] = 0;
            W2D_CALL(w2d_l20_d_sendItem)(q.target);
            done = 1;
        }
    } else if (kind == KIND_CAPTURED) {
        go = captured(&q, &done);
    }
    if (go == GO_FAIL)
        l20d_wr16(state, q.quest, 0);
    if (go == GO_ON && done) {
        l20d_wr16(state, q.quest, 0);
        l20d_wr16(saved_callback, 0, callback_offset);
        l20d_wr16(saved_callback, 2, callback_segment);
        int16_t got = W2D_CALL(w2d_l20_d_chooseReward)(reward);
        W2D_CALL(w2d_l20_d_grantReward)(got, l20d_rd16(reward, 0));
        if (!W2D_CALL(w2d_l20_d_computerActing)()) {
            W2D_CALL(w2d_l20_d_closeViews)(CLOSE_VIEWS);
            W2D_CALL(w2d_l20_d_showReward)(got, l20d_rd16(reward, 0));
        }
    }
    W2D_CALL(w2d_l20_d_setQuest)(l20d_rd16(state, L20D_SIDE));
    return done;
}
