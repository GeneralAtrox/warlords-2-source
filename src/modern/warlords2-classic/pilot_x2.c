#include "pilot_x2.h"
#include "image_bridge.h"
#include <string.h>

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
    uint8_t record[W2C_AI_PLAYER_BYTES] = {0};
    W2cAiImage *g = w2c_bridgeAiReset();
    int side = x2Word(currentSide, 0) & 7;
    memcpy(g->b->diplomacy, world, 80); /* owners 8..14 read on into the city count and records */
    w2c_bridgeAiCitiesIn(g, world + 64, city + 1);
    w2c_bridgeWordsIn(g->b->turn.active, present, 8);
    memcpy(record, ai, 16);
    w2c_bridgeAiPlayerIn(g, side, record);
    g->b->rules.current_side = (int16_t)side;
    return (int16_t)w2c_mayAttackCity(&g->b->turn, city);
}

/* 1.02 563e:08b2 (register_assault_leader): fills the highest empty leader slot (+0x28a, four words, -1 empty)
   of assault group `group` with an army of `list` (eight words, -1 for none, read from the last): the first one
   of type 0x1c (armies record +4), otherwise the one with the greatest signed score byte (+8). Nothing
   happens when no slot is empty or the list holds no army. */
void w2c_registerAssaultLeaderBlock(int16_t group, const int16_t *list, const uint8_t *armies, uint8_t *ai)
{
    /* The original's list keeps -1 holes; the live roster is the same armies packed in the same order. */
    int roster[8], count = 0;
    W2cAiImage *g = w2c_bridgeAiReset();
    for (int k = 0; k < 8; ++k)
        if (list[k] != -1)
            roster[count++] = list[k];
    w2c_bridgeArmiesIn(g->b, 12, armies);
    w2c_bridgeAiPlayerIn(g, 0, ai);
    w2c_registerAssaultLeader(&g->b->turn, group, roster, count);
    w2c_bridgeAiPlayerOut(g, 0, ai);
}

/* 1.02 563e:1251 (prune_assault_leaders): empties the leader slots (+0x28a, four words) of assault group
   `group` whose army is not owned by the current side (3c04:0x110, owner byte +5) or whose group tag (bits 4..6
   of byte +0xe) is not group + 1. */
void w2c_pruneAssaultLeadersBlock(int16_t group, const uint8_t *currentSide, const uint8_t *armies, uint8_t *ai)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    int side = x2Word(currentSide, 0) & 7;
    w2c_bridgeArmiesIn(g->b, 12, armies);
    w2c_bridgeAiPlayerIn(g, side, ai);
    g->b->rules.current_side = (int16_t)side;
    w2c_pruneAssaultLeaders(&g->b->turn, group);
    w2c_bridgeAiPlayerOut(g, side, ai);
}

/* 1.02 563e:066d (cancel_assault): gives up assault group `index` (the original takes a second, unused word):
   its city (+0x250) and the cities of its four supply words (+0x252, -1 for none) get state 8 (bytes +0x56 +
   city of the AI block), then the group's plan record is cleared (5f19:08ba, run as the original). */
void w2c_cancelAssaultGroupBlock(int16_t index, uint8_t *ai)
{
    /* The original does not read the city count: every city number names a city. */
    W2cAiImage *g = w2c_bridgeAiReset();
    w2c_bridgeAiPlayerIn(g, 0, ai);
    g->b->rules.city_count = W2C_GAME_CITIES;
    w2c_cancelAssaultGroup(&g->b->turn, index);
    w2c_bridgeAiPlayerOut(g, 0, ai);
}

/* 1.02 563e:0607 (abandon_oldest_assaults): cancels the assault group (of the count at +0x24a) with the greatest
   positive signed counter word (+0x24c), the highest index winning no tie; groups with counter 0 are skipped. */
void w2c_abandonOldestAssaultBlock(uint8_t *ai)
{
    W2cAiImage *g = w2c_bridgeAiReset();
    w2c_bridgeAiPlayerIn(g, 0, ai);
    g->b->rules.city_count = W2C_GAME_CITIES;
    w2c_abandonOldestAssault(&g->b->turn);
    w2c_bridgeAiPlayerOut(g, 0, ai);
}
