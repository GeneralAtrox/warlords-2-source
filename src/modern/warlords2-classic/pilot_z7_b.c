#include "pilot_z.h"
#include "pilot_z7.h"
#include "pilot_zw.h"

static const uint8_t z7NoRecord[0x3e] = {0};

/* 7087:14ac (armytype_lookup) copies the 0x3e-byte army type record whose first word is the type from the
   locked table (abs:10000:0x20 in the checker) and leaves the caller's copy alone when none matches. Its
   destination is the original's stack, which the hook cannot carry back, so the lookup is read in place. */
static const uint8_t *z7TypeRecord(const uint8_t *table, int16_t type, const uint8_t *previous)
{
    int16_t i;
    for (i = 0; i < 0x1d; i++)
        if (zSWord(table, (uint16_t)(i * 0x3e)) == type)
            return table + (uint16_t)(i * 0x3e);
    return previous ? previous : z7NoRecord;
}

/* What one side's types and heroes give: command (hero command items plus ds:0xce4[best hero strength]),
   the lowest nonzero +0x32, the highest nonzero terrain value for the ground (+0x28..+0x2e), and which of the
   cancel codes 1..3 (+0x34) appear. */
typedef struct Z7Group {
    int16_t command, minimum, terrain, one, two, three;
} Z7Group;

static void z7Group(Z7Battle *b, int16_t defenders, int16_t ground, Z7Group *g)
{
    uint16_t roster = defenders ? Z7_DROSTER : Z7_AROSTER, types = defenders ? Z7_DTYPE : Z7_ATYPE;
    int16_t count = (int8_t)b->bt[defenders ? Z7_DCOUNT : Z7_ACOUNT];
    int16_t i, k, hero = 0, command = 0;
    for (i = 0; i < count; i++) {
        uint8_t type = b->bt[types + i];
        uint8_t *army = z7Army(b, roster, i);
        int16_t code;
        b->rec = z7TypeRecord(b->armyTypes, (int8_t)type, b->rec);
        if (type == 0x1c) {
            int16_t s = (int16_t)((int8_t)army[8] +
                                  w2c_heroBattleItemsBlock(army, b->itemCount, b->itemIds, b->items));
            if (s > hero)
                hero = s > 9 ? 9 : s;
        }
        code = zSWord(b->rec, 0x34);
        if (!defenders && code == 1)
            g->one = 1;
        if (code == 2)
            g->two = 1;
        if (code == 3)
            g->three = 1;
        if (zSWord(b->rec, 0x32) != 0 && g->minimum >= zSWord(b->rec, 0x32))
            g->minimum = zSWord(b->rec, 0x32);
        for (k = 0; k < 4; k++) {
            int16_t v = zSWord(b->rec, (uint16_t)(0x28 + k * 2));
            if (ground == k && v != 0 && g->terrain <= v)
                g->terrain = v;
        }
        if (type == 0x1c)
            command = (int16_t)(command + w2c_heroCommandItemsBlock(army, b->itemCount, b->itemIds, b->items));
    }
    g->command = (int16_t)(command + zSWord(b->command, (uint16_t)(hero * 2)));
}

/* Each unit's strength: 4 for an embarked unit (flag 0x1000) on water classes 2 and 3, with its flag byte
   set; else its strength (+8) plus the side's bonus, hero battle items and its type's terrain bonus
   (+0x20..+0x26 for the ground), at most 15. */
static void z7Strength(Z7Battle *b, int16_t defenders, int16_t ground, int16_t bonus)
{
    uint16_t roster = defenders ? Z7_DROSTER : Z7_AROSTER, types = defenders ? Z7_DTYPE : Z7_ATYPE;
    uint16_t flags = defenders ? Z7_DFLAG : Z7_AFLAG, strength = defenders ? Z7_DSTR : Z7_ASTR;
    int16_t count = (int8_t)b->bt[defenders ? Z7_DCOUNT : Z7_ACOUNT];
    int16_t i, k;
    for (i = 0; i < count; i++) {
        uint8_t type = b->bt[types + i];
        uint8_t *army = z7Army(b, roster, i);
        uint8_t s;
        b->rec = z7TypeRecord(b->armyTypes, (int8_t)type, b->rec);
        b->bt[flags + i] = 0;
        if ((zWord(army, 0xc) & 0x1000) && (b->cls == 2 || b->cls == 3)) {
            b->bt[strength + i] = 4;
            b->bt[flags + i] = 1;
            continue;
        }
        s = (uint8_t)(army[8] + (uint8_t)bonus);
        if (type == 0x1c)
            s = (uint8_t)(s + (uint8_t)w2c_heroBattleItemsBlock(army, b->itemCount, b->itemIds, b->items));
        for (k = 0; k < 4; k++)
            if (ground == k && zSWord(b->rec, (uint16_t)(0x20 + k * 2)) != 0)
                s = (uint8_t)(s + b->rec[0x20 + k * 2]);
        b->bt[strength + i] = (int8_t)s > 15 ? 15 : s;
    }
}

/* The fort bonus for the defenders when no attacker cancels it (+0x34 == 1) on ground 0: 1 for a tile with
   flag 0x2000, 2 for class 11, else the city's byte +0x14; halved for neutral (owner 15). The single-square
   battle has no city pointer, but ground 0 there always comes from the flag or class 11. */
static int16_t z7Fort(const Z7Battle *b)
{
    int16_t fort;
    if (b->bt[Z7_TILES + 1] & 0x20)
        fort = 1;
    else if (b->cls == 0xb)
        fort = 2;
    else if (zWord(b->bt, Z7_CITY + 2) != 0)
        fort = (int8_t)b->cities[(uint16_t)(zWord(b->bt, Z7_CITY) - 0x157b + 0x14)];
    else
        fort = 0;
    if (b->bt[Z7_OWNER] == 0xf)
        fort = (int16_t)(fort / 2);
    return fort;
}

/* Second half of 6a89:008b: group bonuses for both sides, capped by 3c04:0x112, plus the other side's lowest
   +0x32 (an enemy penalty), then each unit's strength. */
void z7Strengths(Z7Battle *b, int16_t ground)
{
    Z7Group a = {0, 0, 0, 0, 0, 0}, d = {0, 0, 0, 0, 0, 0};
    int16_t fort = 0, cap = zSWord(b->sideInfo, 2), att = 0, def = 0;
    z7Group(b, 0, ground, &a);
    z7Group(b, 1, ground, &d);
    if (!a.one && ground == 0)
        fort = z7Fort(b);
    if (!d.two)
        att = (int16_t)(att + a.command);
    if (!d.three)
        att = (int16_t)(att + a.terrain);
    if (cap < att)
        att = cap;
    att = (int16_t)(att + d.minimum);
    if (!a.two)
        def = (int16_t)(def + d.command);
    if (!a.three)
        def = (int16_t)(def + d.terrain);
    if (!a.one)
        def = (int16_t)(def + fort);
    if (cap < def)
        def = cap;
    def = (int16_t)(def + a.minimum);
    z7Strength(b, 0, ground, att);
    z7Strength(b, 1, ground, def);
}
