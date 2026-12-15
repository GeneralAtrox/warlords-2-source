#ifndef WARLORDS2_CLASSIC_COMBAT_H
#define WARLORDS2_CLASSIC_COMBAT_H

#include "computer.h"

enum { W2C_ATTACKERS = 8, W2C_DEFENDERS = 32 };

typedef struct {
    int16_t index;
    int8_t type, grade, strength, wounds, alive, ship;
} W2cFighter;

typedef struct W2cBattle {
    W2cFighter attackers[W2C_ATTACKERS], defenders[W2C_DEFENDERS];
    int16_t attacker_count, defender_count, death_count, empty_battle;
    uint8_t death_order[W2C_ATTACKERS + W2C_DEFENDERS]; /* 1 attacker, 0 defender. */
} W2cBattle;

/* What the last sack or pillage took (ds:0x410e), for the loot dialog: up to three units' half prices, their total,
   the first slot taken (1 for a sack, the last for a pillage), how many, then their type ids. */
typedef struct W2cLoot {
    int16_t value[3], total, first, count, unit[3];
} W2cLoot;

typedef struct W2cCombat {
    W2cCity *cities;
    int16_t strength_bonus_limit, alternate_dice, entry_cost;
    int16_t losses[8][8][5];
    unsigned battle_number;
    int16_t last_army, last_city, attacker_won, attacker_losses, defender_losses;
    W2cPoint contact;
    int16_t capture_pending, allow_raze;
    W2cLoot loot;
    /* The save stores 40 named hero slots, separately from the mobile army pool. */
    struct W2cHeroBattleRecords *heroes;
    uint8_t roster_types[W2C_ATTACKERS + W2C_DEFENDERS];
} W2cCombat;

typedef struct W2cHeroBattleRecords {
    char name[40][20];
    int16_t active[40];
    uint8_t advancement[40], history[8][43];
} W2cHeroBattleRecords;

void w2c_readHeroBattleRecords(W2cHeroBattleRecords *heroes, const uint8_t scenario[12001]);
void w2c_addHeroExperience(W2cHeroBattleRecords *heroes, const W2cSelectedArmy *army, int16_t points);
void w2c_addArmyStrength(W2cSelectedArmy *army, int8_t amount);
void w2c_recordBattleHistory(W2cTurn *turn, int side, uint8_t priority, int detail, int city, const char *name);
void w2c_dropDeadHeroItems(W2cTurn *turn, int army, W2cPoint contact);

int w2c_combatTerrainClass(const W2cMovement *movement, W2cPoint tile);
int w2c_prepareLandBattle(W2cTurn *turn, W2cBattle *battle, int city);
int w2c_prepareCityBattle(W2cTurn *turn, W2cBattle *battle, int city);
int w2c_estimateComputerCityAttackAt(W2cTurn *turn, int city, W2cPoint target);
int w2c_estimateComputerCityAttack(W2cTurn *turn, int city);
int w2c_resolveBattle(W2cBattle *battle, W2cRandom *random, int alternate_dice, int protect_attacking_hero);
int w2c_fightComputerCity(W2cTurn *turn, int city);
int w2c_fightComputerFieldArmy(W2cTurn *turn);
int w2c_attackHostileArmy(W2cTurn *turn);
int w2c_attackNeutralCity(W2cTurn *turn);
int w2c_attackCity(W2cTurn *turn);
/* Exported from the files split from combat.c so the comparison twins call them. */
int w2c_enterLandBattle(W2cTurn *t, const W2cBattle *battle);
void w2c_recordBattleLosses(W2cTurn *t, const W2cBattle *battle, int side, int defender);
void w2c_recordDefenderBattle(W2cTurn *t, const W2cBattle *battle, int side, int defender, int city);
void w2c_applyBattleOutcome(W2cTurn *t, const W2cBattle *battle, int city, int defender, int fortified);
void w2c_checkRegularMedals(W2cTurn *t, const W2cBattle *battle);
void w2c_declareCityWar(W2cTurn *t, int side, int defender);

#endif
