#include "quests.h"
#include "combat.h"
#include "computer.h"

static void finish_quest(W2cTurn *turn, int side, int success)
{
    W2cComputer *ai = turn->computer;
    ai->quest_active[side] = 0;
    if (success) {
        int16_t amount;
        W2cQuestReward reward = w2c_chooseQuestReward(turn, &amount);
        w2c_giveQuestReward(turn, reward, amount);
    } else {
        ai->quest_notice[side] = -1;
    }
}

static int quest_hero_alive(W2cTurn *turn, int side)
{
    W2cComputer *ai = turn->computer;
    if (!ai || side < 0 || side >= 8 || !ai->quest_active[side])
        return 0;
    int index = ai->quest_hero[side];
    if (index < 0 || index >= turn->world->army_count || turn->world->armies[index].owner != side) {
        finish_quest(turn, side, 0);
        return 0;
    }
    return 1;
}

void w2c_checkBattleQuest(W2cTurn *turn, const W2cBattle *battle, int defender)
{
    int side = turn->world->selection->movement->search->current_side;
    W2cComputer *ai = turn->computer;
    if (!quest_hero_alive(turn, side)) {
        if (ai)
            ai->quest_battle_hero = 0;
        return;
    }
    int hero = ai->quest_hero[side], target = ai->quest_target[side];
    ai->quest_battle_hero = 0;
    for (int i = 0; i < battle->attacker_count; ++i)
        if (battle->attackers[i].index == hero)
            ai->quest_battle_hero = 1;
    if (!ai->quest_battle_hero)
        return;
    int type = ai->quest_type[side];
    for (int i = 0; i < battle->defender_count; ++i) {
        const W2cFighter *fighter = &battle->defenders[i];
        if (fighter->alive)
            continue;
        if ((type == W2C_QUEST_HERO && fighter->index == target) || (type == W2C_QUEST_UNIT && fighter->type == target)) {
            finish_quest(turn, side, 1);
            return;
        }
        if (type == W2C_QUEST_ARMIES && defender == target)
            ++ai->quest_progress[side];
    }
    if (type == W2C_QUEST_ARMIES && defender == target && ai->quest_progress[side] >= ai->quest_goal[side])
        finish_quest(turn, side, 1);
}

void w2c_checkQuest(W2cTurn *turn, W2cQuestEvent event, int actor, int value)
{
    int side = turn->world->selection->movement->search->current_side;
    if (!quest_hero_alive(turn, side))
        return;
    W2cComputer *ai = turn->computer;
    W2cArmyWorld *world = turn->world;
    const W2cMovement *movement = world->selection->movement;
    int hero = ai->quest_hero[side], type = ai->quest_type[side], target = ai->quest_target[side];
    if (event == W2C_QUEST_TAKE_ITEM) {
        if (type == W2C_QUEST_ITEM && actor == hero && value == target && target >= 0 && target < 22 &&
            turn->economy.items && turn->economy.items[target].location == 3 && turn->economy.items[target].carrier == hero) {
            turn->economy.items[target].location = 0;
            finish_quest(turn, side, 1);
        }
        return;
    }
    if (event == W2C_QUEST_VALIDATE) {
        if ((type == W2C_QUEST_HERO && (target < 0 || target >= world->army_count || world->armies[target].type != 28)) ||
            (type == W2C_QUEST_ARMIES && (target < 0 || target >= 8 || !turn->active[target])) ||
            (type == W2C_QUEST_ITEM && (target < 0 || target >= 22 || !turn->economy.items ||
                                       turn->economy.items[target].location == 0))) {
            finish_quest(turn, side, 0);
            return;
        }
    }
    if (event == W2C_QUEST_PILLAGE && type == W2C_QUEST_GOLD && ai->quest_battle_hero) {
        ai->quest_progress[side] = (int16_t)((uint16_t)ai->quest_progress[side] + (uint16_t)value);
        if (ai->quest_progress[side] >= ai->quest_goal[side])
            finish_quest(turn, side, 1);
        return;
    }
    if (type != W2C_QUEST_OCCUPY && type != W2C_QUEST_RAZE)
        return;
    if (target < 0 || target >= movement->search->city_count) {
        finish_quest(turn, side, 0);
        return;
    }
    const W2cCity *city = &movement->search->cities[target];
    unsigned tile = (unsigned)city->position.y * W2C_MAP_WIDTH + city->position.x;
    int intact = movement->map.classes[(uint8_t)world->tiles[tile]] == 10;
    if (event == W2C_QUEST_VALIDATE && (!intact || city->owner == side))
        finish_quest(turn, side, 0);
    if (event == W2C_QUEST_PILLAGE && intact && city->owner == side)
        finish_quest(turn, side, 0);
    if (event == W2C_QUEST_OCCUPIED && intact && city->owner == side)
        finish_quest(turn, side, type == W2C_QUEST_OCCUPY && ai->quest_battle_hero);
    if (event == W2C_QUEST_RAZED && !intact) {
        if (type == W2C_QUEST_OCCUPY)
            finish_quest(turn, side, 0);
        else if (city->owner == 15 && w2c_getCityAt(turn, world->armies[hero].position) == target)
            finish_quest(turn, side, ai->quest_battle_hero);
    }
}
