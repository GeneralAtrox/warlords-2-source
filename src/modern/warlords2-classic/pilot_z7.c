#include "block_hooks.h"
#include "pilot_z7.h"
#include "pilot_zw.h"

/* 6a89:0000 (combat_terrain_class) runs as the original: 0 for a tile with flag 0x2000 or of class 10 or 11,
   2 for class 4, 3 for classes 5 and 6, else 1. */
W2C_CALLEE_HOOK(int16_t, w2c_combatTerrainClassBlocks, (int16_t x, int16_t y))
W2C_CALLEE(int16_t, w2c_combatTerrainClassBlocks, (int16_t x, int16_t y));

uint8_t *z7Army(const Z7Battle *b, uint16_t roster, int16_t i)
{
    return b->armies + (uint16_t)(zWord(b->bt, (uint16_t)(roster + i * 4)) - 0x8880);
}

/* The first city whose 2x2 footprint holds (x, y), or the city count when none does. */
static int16_t z7FindCity(const uint8_t *cities, int16_t x, int16_t y)
{
    int16_t i = 0;
    while (zSWord(cities, 0) > i) {
        const uint8_t *c = cities + 2 + (uint16_t)(i * 0x41);
        if ((zSWord(c, 0) == x || zSWord(c, 0) == (int16_t)(x - 1)) &&
            (zSWord(c, 2) == y || zSWord(c, 2) == (int16_t)(y - 1)))
            break;
        i++;
    }
    return i;
}

/* A city tile: the battle covers the city's four squares (offsets ds:0xd46 / ds:0xd4e), set from the last. */
static void z7CitySquares(uint8_t *bt, const uint8_t *cities, const uint8_t *deltas, const uint8_t *map,
                          int16_t x, int16_t y)
{
    int16_t city = z7FindCity(cities, x, y);
    const uint8_t *c = cities + 2 + (uint16_t)(city * 0x41);
    int16_t k;
    bt[Z7_SQUARES] = 4;
    for (k = 3; k >= 0; k--) {
        int16_t sx = (int16_t)(zSWord(c, 0) + zSWord(deltas, (uint16_t)(k * 2)));
        int16_t sy = (int16_t)(zSWord(c, 2) + zSWord(deltas, (uint16_t)(8 + k * 2)));
        zPut(bt, (uint16_t)(Z7_TILES + k * 2), zSWord(map, (uint16_t)(sy * 0xe0 + sx * 2)));
        zPut(bt, (uint16_t)(Z7_X + k * 2), sx);
        zPut(bt, (uint16_t)(Z7_Y + k * 2), sy);
    }
    zPut(bt, Z7_CITY, (int16_t)(0x157d + city * 0x41));
    zPut(bt, Z7_CITY + 2, 0x2c04);
}

/* The attackers: the selected armies (count ds:0x5dfe, list ds:0x5e3e) when ds:0x2bda is set, else the one
   at ds:0x5e62. picked is the block at ds:0x5dfe. */
static void z7Attackers(uint8_t *bt, const uint8_t *multiple, const uint8_t *picked)
{
    int16_t i, k;
    bt[Z7_ACOUNT] = zSWord(multiple, 0) != 0 ? picked[0] : 1;
    for (i = 0; i < (int8_t)bt[Z7_ACOUNT]; i++)
        bt[Z7_AALIVE + i] = 1;
    if (zSWord(multiple, 0) != 0) {
        for (i = 0; i < (int8_t)bt[Z7_ACOUNT]; i++)
            for (k = 0; k < 4; k++)
                bt[Z7_AROSTER + i * 4 + k] = picked[0x40 + i * 4 + k];
    } else {
        for (k = 0; k < 4; k++)
            bt[Z7_AROSTER + k] = picked[0x64 + k];
    }
}

/* The defenders, from the last army down: every army not of the attacking side on the battle's square (or
   in its 2x2 block for a city). */
static void z7Defenders(uint8_t *bt, const uint8_t *armyCount, const uint8_t *armies)
{
    uint16_t i = zWord(armyCount, 0);
    int16_t x0 = zSWord(bt, Z7_X), y0 = zSWord(bt, Z7_Y);
    bt[Z7_DCOUNT] = 0;
    while (i-- != 0) {
        const uint8_t *a = armies + (uint16_t)(i * 0x16);
        int16_t ax = zSWord(a, 0), ay = zSWord(a, 2);
        int16_t k;
        if (a[5] == bt[Z7_SIDE])
            continue;
        if (bt[Z7_SQUARES] == 4) {
            if (ax < x0 || ax > (int16_t)(x0 + 1) || ay < y0 || ay > (int16_t)(y0 + 1))
                continue;
        } else if (ax != x0 || ay != y0) {
            continue;
        }
        k = (int8_t)bt[Z7_DCOUNT];
        zPut(bt, (uint16_t)(Z7_DROSTER + k * 4), (int16_t)(i * 0x16 + 0x8880));
        zPut(bt, (uint16_t)(Z7_DROSTER + k * 4 + 2), 0x1e1d);
        bt[Z7_DCOUNT]++;
    }
    for (i = 0; (int16_t)i < (int8_t)bt[Z7_DCOUNT]; i++)
        bt[Z7_DALIVE + i] = 1;
}

/* Marching grades from the table at 3c04:0x60b (0x1d bytes per side); returns whether a hero is present. */
static int16_t z7Grades(const Z7Battle *b, uint16_t roster, int16_t count, int16_t side, const uint8_t *grades,
                        int8_t *grade)
{
    int16_t i, hero = 0;
    for (i = 0; i < count; i++) {
        const uint8_t *a = z7Army(b, roster, i);
        grade[i] = (int8_t)grades[(uint16_t)(side * 0x1d + (int8_t)a[4])];
        if (!hero && a[4] == 0x1c)
            hero = 1;
    }
    return hero;
}

/* On water (classes 2, 3, 6) a force with a hero gives its first unembarked flyer (ds:0x45c4, 6 bytes per
   type) 80 more marching grade. */
static void z7Flyer(const Z7Battle *b, uint16_t roster, int16_t count, int16_t water, int16_t hero,
                    const uint8_t *flies, int8_t *grade)
{
    int16_t i;
    for (i = 0; i < count; i++) {
        const uint8_t *a = z7Army(b, roster, i);
        if (water && !(zWord(a, 0xc) & 0x1000) && flies[(uint16_t)((int8_t)a[4] * 6)] != 0 && hero) {
            grade[i] = (int8_t)(grade[i] + 0x50);
            return;
        }
    }
}

/* Stable insertion sort of a roster by marching grade, then its alive and type bytes from the last down. */
static void z7Sort(uint8_t *bt, const Z7Battle *b, uint16_t roster, int16_t count, int8_t *grade,
                   uint16_t ready, uint16_t types)
{
    int16_t i, j, k;
    for (i = 1; i < count; i++)
        for (j = i; j > 0 && grade[j] < grade[j - 1]; j--) {
            int8_t g = grade[j];
            for (k = 0; k < 4; k++) {
                uint8_t t = bt[roster + j * 4 + k];
                bt[roster + j * 4 + k] = bt[roster + (j - 1) * 4 + k];
                bt[roster + (j - 1) * 4 + k] = t;
            }
            grade[j] = grade[j - 1];
            grade[j - 1] = g;
        }
    for (i = count; i-- != 0;) {
        bt[ready + i] = 1;
        bt[types + i] = z7Army(b, roster, i)[4];
    }
}

/* 1.02 6a89:008b (combat_setup): builds the battle at the tile (x, y). A city tile (class 10 in 3c04:0x710)
   gives a four-square roster around the city, any other a single square. The attackers come from the
   selection, the defenders are every other side's armies there; both are graded and stably sorted, then
   z7Strengths gives each unit its battle strength with hero, command, terrain and fort bonuses. */
void w2c_prepareLandBattleBlock(int16_t x, int16_t y, uint8_t *battle, const uint8_t *multiple,
                                const uint8_t *picked, const uint8_t *deltas, const uint8_t *command,
                                const uint8_t *flies, const uint8_t *sideInfo, const uint8_t *armyCount,
                                const uint8_t *grades, const uint8_t *classes, const uint8_t *cities,
                                const uint8_t *map, uint8_t *armies, uint8_t *itemCount, uint8_t *itemIds,
                                uint8_t *items, const uint8_t *armyTypes)
{
    Z7Battle b;
    int8_t aGrade[128], dGrade[128];
    int16_t ground, side, water, aHero, dHero, acount, dcount;
    uint16_t tile = (uint16_t)(y * 0xe0 + x * 2);
    b.x = x;
    b.y = y;
    b.bt = battle;
    b.command = command;
    b.sideInfo = sideInfo;
    b.cities = cities;
    b.armyTypes = armyTypes;
    b.rec = 0;
    b.armies = armies;
    b.itemCount = itemCount;
    b.itemIds = itemIds;
    b.items = items;
    b.cls = (int8_t)classes[map[tile]];
    ground = W2C_CALL(w2c_combatTerrainClassBlocks)(x, y);
    battle[Z7_SIDE] = sideInfo[0];
    battle[Z7_OWNER] = (uint8_t)(map[(uint16_t)(tile + 1)] & 0xf);
    side = (int8_t)battle[Z7_OWNER] < 8 ? (int8_t)battle[Z7_OWNER] : 8;
    if (b.cls == 10) {
        z7CitySquares(battle, cities, deltas, map, x, y);
    } else {
        battle[Z7_SQUARES] = 1;
        zPut(battle, Z7_TILES, zSWord(map, tile));
        zPut(battle, Z7_X, x);
        zPut(battle, Z7_Y, y);
        zPut(battle, Z7_CITY, 0);
        zPut(battle, Z7_CITY + 2, 0);
    }
    z7Attackers(battle, multiple, picked);
    z7Defenders(battle, armyCount, armies);
    acount = (int8_t)battle[Z7_ACOUNT];
    dcount = (int8_t)battle[Z7_DCOUNT];
    water = b.cls == 2 || b.cls == 3 || b.cls == 6;
    dHero = z7Grades(&b, Z7_DROSTER, dcount, side, grades, dGrade);
    aHero = z7Grades(&b, Z7_AROSTER, acount, (int8_t)battle[Z7_SIDE], grades, aGrade);
    z7Flyer(&b, Z7_DROSTER, dcount, water, dHero, flies, dGrade);
    z7Flyer(&b, Z7_AROSTER, acount, water, aHero, flies, aGrade);
    z7Sort(battle, &b, Z7_AROSTER, acount, aGrade, Z7_AREADY, Z7_ATYPE);
    z7Sort(battle, &b, Z7_DROSTER, dcount, dGrade, Z7_DREADY, Z7_DTYPE);
    z7Strengths(&b, ground);
}
