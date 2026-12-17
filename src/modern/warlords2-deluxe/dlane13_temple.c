#include "dlane13_temple.h"

#include <string.h>

#include "computer_site.h"
#include "saved_player.h"

enum { STATE = 12003, RUINS = 40, RUIN_COUNT = 0x80f, RUIN = 0x811, RUIN_SIZE = 31, RUIN_KIND = 24, HERO = 28,
       EXPERIENCE = 0x5e3, ARMIES = 0x8880, ARMY_SIZE = 22, RECORDS = 24, NONE_BLESSED = 56, BLESSED = 57 };

typedef struct {
    W2DSavedCitySession s;
    W2DSavedPlayer player;
    uint8_t state[STATE], points[RUINS];
    uint16_t flags[RECORDS];
    int16_t blessed;
} Temple;

/* A far pointer into the army table, or null. */
static W2DArmy *army_at(const uint8_t *far_pointer, uint8_t *armies)
{
    uint16_t offset = (uint16_t)l13_rd16(far_pointer, 0);
    return offset ? (W2DArmy *)armies + (offset - ARMIES) / ARMY_SIZE : NULL;
}

/* The live function reports each army of the group as update 0x13, after its strength, flag and experience. The
   original sends the hero's experience first (sendHeroStatAdd, with the points), then the same update. */
static void update(void *context, int16_t command, int16_t index)
{
    Temple *t = context;
    const W2DArmy *army = t->s.map.armies + index;
    const uint8_t *record = (const uint8_t *)army;
    if (command != 0x13)
        return;
    if (army->flags != t->flags[index]) {
        ++t->blessed;
        if (army->type == HERO) {
            uint32_t hero = army->bytes8to11[2];
            uint8_t points = t->state[EXPERIENCE + hero] >> 2;
            W2D_CALL(w2d_l13_heroStat)(record, (int16_t)(points - t->points[hero]));
            t->points[hero] = points;
        }
        t->flags[index] = army->flags;
    }
    W2D_CALL(w2d_l13_updateArmy)(record);
}

/* 2.2.4 a979:0994. The report after the loop is the original's alone, the live function leaves it to its caller: the
   message for none, one or several blessed armies is formatted at ds:0x999e and shown to a human side. */
static void report(const Temple *t, const uint8_t *replay, const uint8_t *strings, const uint8_t *text)
{
    int16_t file = l13_rd16(strings, 0);
    uint32_t line = W2D_CALL(w2d_l13_stringText)(file, t->blessed ? BLESSED : NONE_BLESSED, t->blessed > 1);
    W2D_CALL(w2d_l13_format)(text, line);
    if (l13_rd16(t->state, L13_LEVELS + 2u * (uint32_t)t->s.world.side) == 1 || l13_rd16(replay, 0))
        return;
    line = W2D_CALL(w2d_l13_stringText)(file, BLESSED, 2);
    W2D_CALL(w2d_l13_message)(text, (int16_t)line, (int16_t)(line >> 16));
}

void w2d_blessArmiesAtTempleBlocks(int16_t site, const uint8_t *state, uint8_t *armies, const uint8_t *grouped,
                                   const uint8_t *group, const uint8_t *selected, const uint8_t *replay,
                                   const uint8_t *strings, const uint8_t *text)
{
    static Temple t;
    memset(&t, 0, sizeof t);
    memcpy(t.state, state, sizeof t.state);
    t.s.player = &t.player;
    t.player.state = t.state;
    t.s.world.side = l13_rd16(state, L13_SIDE);
    t.s.map.armies = (W2DArmy *)armies;
    t.s.map.group_mode = *grouped;
    t.s.map.selected = army_at(selected, armies);
    for (uint32_t i = 0; i < 8; ++i)
        t.s.map.group[i] = army_at(group + 4 * i, armies);
    t.s.map.ruins = t.player.ruins;
    t.s.map.ruin_count = l13_rd16(state, RUIN_COUNT);
    for (uint32_t i = 0; i < RUINS; ++i) {
        t.player.ruins[i].kind = (int8_t)state[RUIN + RUIN_SIZE * i + RUIN_KIND];
        t.points[i] = state[EXPERIENCE + i] >> 2;
    }
    for (uint32_t i = 0; i < RECORDS; ++i)
        t.flags[i] = t.s.map.armies[i].flags;
    t.s.production.context = &t;
    t.s.production.send = update;
    w2d_blessArmiesAtTemple(&t.s, site);
    report(&t, replay, strings, text);
}
