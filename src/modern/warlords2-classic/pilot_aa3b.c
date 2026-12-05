#include "pilot_aa3.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void add_word(uint8_t *block, uint16_t at, int16_t amount)
{
    uint16_t value = (uint16_t)(word16(block, at) + (uint16_t)amount);
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Offsets used below: city record = 0x41 bytes from 3c04:0x157d (x +0, y +2, name +4, owner +0x15); income words
   at 3c04:0x10e3 by side; gold word of side `s` at 3c04:0x185 + s * 0x14; the three message formats are the
   strings at ds:0x788 (razed), 0x79b (sacked) and 0x7af (pillaged), all read through the block `text`. */
#define NAME(city) (cities + (city) * 0x41 + 4)

/* 5db9:0656 (FUN_5db9_0656). The original first locks the AI data (with ds:0x834 and ds:0x836 set the lock is
   skipped and the far pointer ds:0x40ea is used as it stands); natively the table is the block. */
int16_t w2c_cityNeighbourListBlock(int16_t city, uint16_t key, uint8_t *neighbours, uint8_t *costs,
                                   const uint8_t *table)
{
    int16_t found = 0;
    for (int i = 5; i >= 0; --i) {
        if (table[city * 6 + i] == key)
            found = 1;
        if (neighbours != NULL)
            neighbours[i] = table[city * 6 + i];
        if (costs != NULL)
            costs[i] = table[city * 6 + i + 600];
    }
    return found;
}

/* 1.02 563e:1a2a (auto_str_is_being_pillaged): when the city's pillage value is nonzero, announces it, credits
   the current side's gold, applies the pillage and adds 1d5 to the side's income word. */
void w2c_assaultConquestBlock_1a2a(int16_t city, const uint8_t *side, const uint8_t *cities, uint8_t *income,
                                   uint8_t *sides, uint8_t *msg, const uint8_t *text)
{
    int16_t value = W2C_CALL(w2c_cityPillageValueBlocksaa3)(city);
    if (value == 0)
        return;
    W2C_CALL(w2c_sprintfBlocksaa3)(msg, text + 0x27, NAME(city));
    W2C_CALL(w2c_showMessageBlocksaa3)(msg);
    add_word(sides, (uint16_t)(word16(side, 0) * 0x14), value);
    W2C_CALL(w2c_cityApplyPillageBlocksaa3)(city);
    int16_t roll = W2C_CALL(w2c_diceBlocksaa3)(1, 5, 0);
    add_word(income, (uint16_t)(word16(side, 0) * 2), roll);
}

/* 1.02 563e:199c (auto_str_is_being_sacked): a city with sack value 0 is pillaged instead; otherwise announces
   the sack, applies it, adds 1d10 + 5 to the side's income word and the sack value to its gold. */
void w2c_assaultConquestBlock_199c(int16_t city, const uint8_t *side, const uint8_t *cities, uint8_t *income,
                                   uint8_t *sides, uint8_t *msg, const uint8_t *text)
{
    int16_t value = W2C_CALL(w2c_citySackValueBlocksaa3)(city);
    if (value == 0) {
        w2c_assaultConquestBlock_1a2a(city, side, cities, income, sides, msg, text);
        return;
    }
    W2C_CALL(w2c_sprintfBlocksaa3)(msg, text + 0x13, NAME(city));
    W2C_CALL(w2c_showMessageBlocksaa3)(msg);
    W2C_CALL(w2c_cityApplySackBlocksaa3)(city);
    int16_t roll = W2C_CALL(w2c_diceBlocksaa3)(1, 10, 0);
    add_word(income, (uint16_t)(word16(side, 0) * 2), (int16_t)(roll + 5));
    add_word(sides, (uint16_t)(word16(side, 0) * 0x14), value);
}

/* 1.02 563e:1864 (auto_str_is_being_razed): returns -1 when the city is kept. With `objectives` zero and three
   or more of the city's neighbours (cost under 45) already ours, nothing is done; a sack value of 400 or more
   sacks it instead; otherwise it is announced, made ruins (1 flag), 1d15 + 10 goes to the income word, the
   screen is refocused on it and the leader's alternate city is rescanned, whose result is returned. */
int16_t w2c_assaultConquestBlock_1864(int16_t city, int16_t objectives, const uint8_t *side, const uint8_t *cities,
                                      uint8_t *income, uint8_t *sides, uint8_t *msg, const uint8_t *text,
                                      const uint8_t *table)
{
    int16_t sack = W2C_CALL(w2c_citySackValueBlocksaa3)(city);
    if (objectives == 0) {
        uint8_t neighbours[6], costs[6];
        int16_t ours = 0;
        w2c_cityNeighbourListBlock(city, 0, neighbours, costs, table);
        for (int i = 5; i >= 0; --i) {
            uint16_t other = neighbours[i];
            if (other != 0xff && (int8_t)cities[other * 0x41 + 0x15] == (int16_t)word16(side, 0) && costs[i] < 0x2d)
                ++ours;
        }
        if (ours >= 3)
            return -1;
    }
    if (sack >= 400) {
        w2c_assaultConquestBlock_199c(city, side, cities, income, sides, msg, text);
        return -1;
    }
    W2C_CALL(w2c_sprintfBlocksaa3)(msg, text, NAME(city));
    W2C_CALL(w2c_showMessageBlocksaa3)(msg);
    int16_t x = (int16_t)word16(cities, (uint16_t)(city * 0x41)), y = (int16_t)word16(cities, (uint16_t)(city * 0x41 + 2));
    W2C_CALL(w2c_makeCityRuinsBlocksaa3)(x, y, 1);
    int16_t roll = W2C_CALL(w2c_diceBlocksaa3)(1, 15, 0);
    add_word(income, (uint16_t)(word16(side, 0) * 2), (int16_t)(roll + 10));
    W2C_CALL(w2c_cityFocusBlocksaa3)(x, y);
    return W2C_CALL(w2c_rescanLeaderAlternateBlocksaa3)();
}
