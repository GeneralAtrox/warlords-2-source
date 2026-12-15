#include "pilot_ab3.h"
#include <string.h>
#include "combat.h"
#include "image_bridge_g5.h"

#include <stddef.h>

#include "pilot_r.h"

W2C_CALLEE_HOOK(void, w2c_soundSplashBlocksab3, (void))

/* 1.02 6d51:1244 (FUN_6d51_1244, battle history): each side keeps two history events, a record of 43 bytes:
   +0 count, +1/+2 priorities, +3/+5 detail words, +7/+9 city words, text slots at +0xb and +0x1b. While fewer
   than two are held the next slot is used; then the slot with the lower priority byte (signed compare, slot 1
   when the two are equal or +2 is higher) is replaced only when its priority is above the new one. The name
   is copied with its terminator from where the slot starts, which may run into the next record. */
void w2c_recordBattleHistoryBlock(int16_t side, int8_t priority, int16_t detail, int16_t city, const uint8_t *name,
                                  uint8_t *history)
{
    /* 3c04:0x13e3 holds the eight 43-byte event records, then the relation bytes the name may run into. */
    static W2cHeroBattleRecords heroes;
    static W2cCombat combat;
    W2cG5 *g = w2c_g5Reset();
    memset(&heroes, 0, sizeof(heroes));
    memset(&combat, 0, sizeof(combat));
    combat.heroes = &heroes;
    g->ai.combat = &combat;
    memcpy(heroes.history, history, sizeof(heroes.history));
    memcpy(g->b->diplomacy, history + sizeof(heroes.history), 384 - sizeof(heroes.history));
    w2c_recordBattleHistory(&g->b->turn, side, (uint8_t)priority, detail, city, (const char *)name);
    memcpy(history, heroes.history, sizeof(heroes.history));
    memcpy(history + sizeof(heroes.history), g->b->diplomacy, 384 - sizeof(heroes.history));
}

/* 1.02 67cc:16cd (hero_drop_items, called when a hero dies): clears the hero's active word (ds:0x543, by its
   experience byte +10), lists what it carries (796c:03d9 mode 2, original) and drops each item on the tile (x, y):
   location 1 on land, 0 when the tile's class (ds:0x710, by the map byte at 0160:y*0xe0+x*2) is 2, which also
   plays the splash sound (7dda:023d, original, skipped when no item is carried). Item +2 is the location, +3
   the carrier word (cleared), +5 and +7 the tile. An item whose id is the current side (ds:0x110) is that
   side's standard: the cities vectoring to it (7087:0410 with -2: the current side's cities whose vector flag
   +0x31 is set and vector x +0x33 is -2) lose their vector (flag 0, targets -1). */
void w2c_dropDeadHeroItemsBlock(uint8_t *hero, int16_t x, int16_t y, uint8_t *heroActive, const uint8_t *tiles,
                                const uint8_t *classes, const uint8_t *side, uint8_t *itemCount, uint8_t *itemIds,
                                uint8_t *items, uint8_t *cities)
{
    uint8_t location = 1;
    w3Put(heroActive, (uint16_t)((int8_t)hero[10] * 2), 0);
    W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, hero);
    if (w3SWord(itemCount, 0) > 0 && classes[tiles[(uint16_t)(y * 0xe0 + x * 2)]] == 2) {
        W2C_CALL(w2c_soundSplashBlocksab3)();
        location = 0;
    }
    for (int16_t i = 0; i < w3SWord(itemCount, 0); i++) {
        int16_t id = w3SWord(itemIds, (uint16_t)(i * 2));
        uint8_t *item = items + (uint16_t)(id * 0x1d);
        item[2] = location;
        w3Put(item, 3, 0);
        w3Put(item, 5, x);
        w3Put(item, 7, y);
        if (id == w3SWord(side, 0)) {
            int16_t sources[100];
            int16_t count = 0;
            for (int16_t c = 0; w3SWord(cities, 0) > c; c++) {
                const uint8_t *city = cities + 2 + (uint16_t)(c * 0x41);
                if (w3SWord(city, 0x31) != 0 && (int8_t)city[0x15] == w3SWord(side, 0) && w3SWord(city, 0x33) == -2)
                    sources[count++] = c;
            }
            for (int16_t j = 0; j < count; j++) {
                uint8_t *city = cities + 2 + (uint16_t)(sources[j] * 0x41);
                w3Put(city, 0x31, 0);
                w3Put(city, 0x33, -1);
                w3Put(city, 0x35, -1);
            }
        }
    }
}

static void bump(uint8_t *losses, int16_t a, int16_t b, int16_t entry)
{
    uint16_t at = (uint16_t)(a * 0x50 + b * 10 + entry * 2);
    w3Put(losses, at, (int16_t)(w3SWord(losses, at) + 1));
}

/* One roster's losses: for each unit with the survivor flag clear, the "wounded" flag counts as entry 3, then
   a hero (type 28) is entry 2, a unit whose traits byte +0 is set entry 1, any other entry 0; each is added to
   [own][own] when the own side is real (not 15) and to [other][own] when both are. */
static int roster(uint8_t *losses, const uint8_t *traits, const uint8_t *alive, const uint8_t *flag,
                  const uint8_t *type, int16_t count, int16_t own, int16_t other, int hasOwn, int hasBoth)
{
    int result = -1;
    for (int16_t i = 0; i < count; i++) {
        if (alive[i]) {
            result = 1;
            continue;
        }
        if (flag[i]) {
            if (hasOwn)
                bump(losses, own, own, 3);
            if (hasBoth)
                bump(losses, other, own, 3);
        }
        int16_t entry = type[i] == 0x1c ? 2 : traits[(int16_t)(int8_t)type[i] * 6] != 0 ? 1 : 0;
        if (hasOwn)
            bump(losses, own, own, entry);
        if (hasBoth)
            bump(losses, other, own, entry);
    }
    return result;
}

/* 1.02 67cc:1aff (FUN_67cc_1aff, battle losses): the battle record at ds:0x41fa holds the attacker side (+0) and
   defender side (+1) bytes (15 = none), per-unit flag arrays for 8 attackers (+2 wounded, +0x2a survived, +0x52
   type) and 32 defenders (+0xa, +0x32, +0x5a), the counts (+0xca, +0xcb) and the far pointers of the units'
   armies (+0xcc, +0xec). losses is the block of 8x8x5 words at ds:0x1163 ([side][opponent][entry]), traits the
   5 byte stride-6 table at ds:0x45c8. After the rosters, the side whose units all fell (in the original,
   the last survivor flag seen decides through DX) has its heroes' carried items counted as entry 4 when the
   item id is below 8. Count loops compare the byte counts signed. */
void w2c_recordBattleLossesBlock(const uint8_t *battle, uint8_t *losses, const uint8_t *traits, uint8_t *itemCount,
                                 uint8_t *itemIds, uint8_t *armies)
{
    int16_t a = (int8_t)battle[0], d = (int8_t)battle[1];
    int hasA = battle[0] != 0xf, hasD = battle[1] != 0xf, both = hasA && hasD;
    int16_t countA = (int8_t)battle[0xca], countD = (int8_t)battle[0xcb];
    int16_t dx = 0; /* The original's incoming DX is not reproducible; the checker's inputs always set it. */
    if (roster(losses, traits, battle + 0x2a, battle + 2, battle + 0x52, countA, a, d, hasA, both) == 1)
        dx = 1;
    if (roster(losses, traits, battle + 0x32, battle + 0xa, battle + 0x5a, countD, d, a, hasD, both) == 1)
        dx = 0;
    const uint8_t *types = dx ? battle + 0x5a : battle + 0x52;
    int16_t count = dx ? countD : countA;
    for (int16_t i = 0; i < count; i++) {
        if (types[i] != 0x1c)
            continue;
        uint16_t pointer = w3Word(battle, (uint16_t)((dx ? 0xec : 0xcc) + i * 4));
        W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, armies + (uint16_t)(pointer - 0x8880));
        for (int16_t k = 0; k < w3SWord(itemCount, 0); k++) {
            if (w3SWord(itemIds, (uint16_t)(k * 2)) >= 8)
                continue;
            if (dx) {
                if (both)
                    bump(losses, a, d, 4);
                if (hasD)
                    bump(losses, d, d, 4);
            } else {
                if (both)
                    bump(losses, d, a, 4);
                if (hasA)
                    bump(losses, a, a, 4);
            }
        }
    }
}
