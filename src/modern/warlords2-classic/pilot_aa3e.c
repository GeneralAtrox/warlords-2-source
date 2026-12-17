#include "economy.h"
#include "search.h"
#include "pilot_aa3q.h"
#include "pilot_aa3.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void set_word(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 4976:1c02 (quest_give_reward): hands the current side's quest hero (word at 3c04:0x1107 + side * 0xc, an
   army record of 0x16 bytes from 2e1d:0x8880) the reward `type` (jump table at cs:0x1de5): 2 gold (word at 3c04:0x185 + side * 0x14),
   0 item `amount` (0x1d-byte records from 3c04:0xcff: byte +0 set to 3, word +1 the hero), 1 site `amount`
   (0x1f-byte records from 3c04:0x811: x +0, y +2, seen-by mask +0x1d) is revealed to the side and, for a
   human or with word 3c04:0x159 set and ds:0x3254 clear, announced (8611:1298, 834b:2200, 66d4:09f2), 3 `amount`
   ally armies of type 0x13 at the hero (6536:12e6). Every type ends with the quest note (6d51:1244) naming the
   hero (byte +10 of its record indexes the 0x14-byte names from 3c04:0x223) and 10 experience (7563:04f1). */
void w2c_giveQuestRewardBlock(int16_t edition, uint8_t *ally, int16_t type, int16_t amount, const uint8_t *side, uint8_t *sides,
                              const uint8_t *names, uint8_t *items, const uint8_t *quests, uint8_t *sites,
                              const uint8_t *flag159, const uint8_t *flag3254, const uint8_t *levels,
                              uint8_t *armies)
{
    int16_t current = (int16_t)word16(side, 0);
    int16_t hero = (int16_t)word16(quests, (uint16_t)(current * 0xc));
    uint8_t *record = armies + hero * 0x16;
    if ((uint16_t)type < 4) {
        switch (type) {
        case 2:
            set_word(sides, (uint16_t)(current * 0x14), (uint16_t)w2c_awardGold(
                edition, (int16_t)word16(sides, (uint16_t)(current * 0x14)), amount));
            break;
        case 0:
            items[amount * 0x1d] = 3;
            set_word(items, (uint16_t)(amount * 0x1d + 1), (uint16_t)hero);
            break;
        case 1:
            set_word(sites, (uint16_t)(amount * 0x1f + 0x1d),
                     (uint16_t)(word16(sites, (uint16_t)(amount * 0x1f + 0x1d)) | (uint16_t)(1U << current)));
            if ((word16(flag159, 0) != 0 && word16(flag3254, 0) == 0) || word16(levels, (uint16_t)(current * 2)) == 0) {
                W2C_CALL(w2c_revealQuestSiteBlocksaa3)(current, (int16_t)word16(sites, (uint16_t)(amount * 0x1f)),
                                                       (int16_t)word16(sites, (uint16_t)(amount * 0x1f + 2)));
                W2C_CALL(w2c_updateSiteTilesBlocksaa3)(current);
                W2C_CALL(w2c_questSiteNoticeBlocksaa3)(current);
            }
            break;
        case 3: {
            int16_t unit = 0x13;
            if (edition == W2C_CLASSIC_111) {
                unit = W2C_CALL(w2c_randomMagicalTypeBlocksaa3q)();
                set_word(ally, 0, (uint16_t)unit);
            }
            for (int16_t i = 0; i < amount; ++i)
                W2C_CALL(w2c_createAllyArmyBlocksaa3)(unit, (int16_t)word16(record, 0), (int16_t)word16(record, 2));
            break;
        }
        }
    }
    W2C_CALL(w2c_questHistoryBlocksaa3)(current, 2, 0L, names + (int16_t)(int8_t)record[10] * 0x14);
    W2C_CALL(w2c_heroExperienceBlocksaa3)(record, 10);
}
