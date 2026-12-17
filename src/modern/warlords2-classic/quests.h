#ifndef WARLORDS2_CLASSIC_QUESTS_H
#define WARLORDS2_CLASSIC_QUESTS_H

#include "turn.h"

typedef enum {
    W2C_QUEST_HERO, W2C_QUEST_ITEM, W2C_QUEST_UNIT, W2C_QUEST_ARMIES,
    W2C_QUEST_OCCUPY, W2C_QUEST_RAZE, W2C_QUEST_GOLD
} W2cQuestType;

typedef enum { W2C_QUEST_REWARD_ITEM, W2C_QUEST_REWARD_SITE, W2C_QUEST_REWARD_GOLD, W2C_QUEST_REWARD_ARMIES } W2cQuestReward;
typedef enum { W2C_QUEST_VALIDATE = -1, W2C_QUEST_BATTLE, W2C_QUEST_PILLAGE, W2C_QUEST_RAZED,
               W2C_QUEST_TAKE_ITEM, W2C_QUEST_OCCUPIED } W2cQuestEvent;

int w2c_canRequestTempleQuest(const W2cTurn *turn);
int w2c_questArmyCount(const W2cArmyWorld *world, int enemy);
int w2c_selectQuestCity(const W2cTurn *turn, int side, W2cPoint hero, int16_t urgent, W2cQuestType type);
int w2c_assignTempleQuest(W2cTurn *turn, int16_t urgent);
int w2c_hasActiveQuest(const W2cTurn *turn);
W2cQuestReward w2c_chooseQuestReward(W2cTurn *turn, int16_t *amount);
void w2c_giveQuestReward(W2cTurn *turn, W2cQuestReward reward, int16_t amount);
void w2c_checkQuest(W2cTurn *turn, W2cQuestEvent event, int actor, int value);
struct W2cBattle;
void w2c_checkBattleQuest(W2cTurn *turn, const struct W2cBattle *battle, int defender);

#endif
