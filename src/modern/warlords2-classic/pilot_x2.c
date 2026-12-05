#include "pilot_x2.h"

/* 1.02 558d:0851 (check_city_target_diplomacy): whether the computer may attack city `city`. `world` is the block
   at 3c04:0x153b: relation bytes of side*8+other from +0, the city count word at +64, city records of 0x41
   bytes from +66 (owner byte +0x15, so at +87 for city 0). A city owned by side 15 (neutral) may always be
   attacked. Otherwise the relation (low two bits) of the current side (3c04:0x110) to the owner decides: 2 yes,
   3 no, 1 only when bit 0 of the word at +0xc of the AI block (ds:0x40ee) is set, 0 when that bit is set and no
   other present side (words at 3c04:0x137) is at relation 2 to the current side, or exactly one is and it is
   the owner. */
int16_t w2c_mayAttackCityBlock(int16_t city, const uint8_t *currentSide, const uint8_t *present,
                               const uint8_t *world, const uint8_t *ai)
{
    int16_t count = 0, last = 0;
    int16_t owner = (int8_t)world[(uint16_t)(city * 0x41 + 0x57)];
    int16_t side = (int16_t)x2Word(currentSide, 0);

    if (owner == 15)
        return 1;
    for (int16_t other = 8; other-- != 0;) {
        if (x2Word(present, (uint16_t)(2 * other)) != 0 && (world[(uint16_t)(side * 8 + other)] & 3) == 2) {
            last = other;
            count++;
        }
    }
    switch (world[(uint16_t)(side * 8 + owner)] & 3) {
    case 0:
        if (count == 0 || (count == 1 && last == owner))
            return (ai[0xc] & 1) != 0;
        return 0;
    case 1:
        return (ai[0xc] & 1) != 0;
    case 2:
        return 1;
    default:
        return 0;
    }
}

/* 1.02 563e:08b2 (register_assault_leader): fills the highest empty leader slot (+0x28a, four words, -1 empty)
   of assault group `group` with an army of `list` (eight words, -1 for none, read from the last): the first one
   of type 0x1c (armies record +4), otherwise the one with the greatest signed score byte (+8). Nothing
   happens when no slot is empty or the list holds no army. */
void w2c_registerAssaultLeaderBlock(int16_t group, const int16_t *list, const uint8_t *armies, uint8_t *ai)
{
    for (int16_t slot = 4; slot-- != 0;) {
        uint16_t at = x2Group(group, (uint16_t)(0x28a + 2 * slot));
        int16_t chosen = -1, best = -1;

        if (x2Word(ai, at) != 0xffff)
            continue;
        for (int16_t k = 8; k-- != 0;) {
            int16_t army = list[k];
            int16_t score;

            if (army == -1)
                continue;
            if (armies[x2Army(army, 4)] == 0x1c) {
                chosen = army;
                break;
            }
            score = (int8_t)armies[x2Army(army, 8)];
            if (score > best) {
                chosen = army;
                best = score;
            }
        }
        if (chosen != -1)
            x2Put(ai, at, (uint16_t)chosen);
        return;
    }
}

/* 1.02 563e:1251 (prune_assault_leaders): empties the leader slots (+0x28a, four words) of assault group
   `group` whose army is not owned by the current side (3c04:0x110, owner byte +5) or whose group tag (bits 4..6
   of byte +0xe) is not group + 1. */
void w2c_pruneAssaultLeadersBlock(int16_t group, const uint8_t *currentSide, const uint8_t *armies, uint8_t *ai)
{
    for (int16_t slot = 4; slot-- != 0;) {
        uint16_t at = x2Group(group, (uint16_t)(0x28a + 2 * slot));
        int16_t army = (int16_t)x2Word(ai, at);

        if (army == -1)
            continue;
        if ((uint16_t)(int16_t)(int8_t)armies[x2Army(army, 5)] == x2Word(currentSide, 0) &&
            (int16_t)(group + 1) == ((armies[x2Army(army, 0xe)] >> 4) & 7))
            continue;
        x2Put(ai, at, 0xffff);
    }
}

/* 1.02 563e:066d (cancel_assault): gives up assault group `index` (the original takes a second, unused word):
   its city (+0x250) and the cities of its four supply words (+0x252, -1 for none) get state 8 (bytes +0x56 +
   city of the AI block), then the group's plan record is cleared (5f19:08ba, run as the original). */
void w2c_cancelAssaultGroupBlock(int16_t index, uint8_t *ai)
{
    ai[(uint16_t)(x2Word(ai, x2Group(index, 0x250)) + 0x56)] = 8;
    for (int16_t slot = 4; slot-- != 0;) {
        uint16_t city = x2Word(ai, x2Group(index, (uint16_t)(0x252 + 2 * slot)));

        if (city != 0xffff)
            ai[(uint16_t)(city + 0x56)] = 8;
    }
    W2C_CALL(w2c_clearAssaultPlanBlocks)(index);
}

/* 1.02 563e:0607 (abandon_oldest_assaults): cancels the assault group (of the count at +0x24a) with the greatest
   positive signed counter word (+0x24c), the highest index winning no tie; groups with counter 0 are skipped. */
void w2c_abandonOldestAssaultBlock(uint8_t *ai)
{
    int16_t found = -1, best = -1;
    uint16_t count = x2Word(ai, 0x24a);

    while (count != 0) {
        int16_t group = (int16_t)--count;
        int16_t counter = (int16_t)x2Word(ai, x2Group(group, 0x24c));

        if (counter == 0)
            continue;
        if (counter > best) {
            best = counter;
            found = group;
        }
    }
    if (found != -1)
        w2c_cancelAssaultGroupBlock(found, ai);
}
