#ifndef WARLORDS2_CLASSIC_ECONOMY_H
#define WARLORDS2_CLASSIC_ECONOMY_H

#include <stdint.h>

struct W2cTurn;

/* Signed DOS treasury, with the 1.11 ceiling applied before narrowing. */
int16_t w2c_awardGold(int16_t edition, int16_t balance, int16_t amount);
typedef struct {
    char name[20];
    int8_t power, amount, location;
    int16_t carrier;
    int16_t x, y;
} W2cItem;

typedef struct {
    W2cItem *items; /* The DOS scenario has 22 item slots. */
    int16_t income[8], upkeep[8];
    int16_t carried_count, carried[30];
    char carried_names[30][32];
} W2cEconomy;

int16_t w2c_sideGoldPerCity(struct W2cTurn *turn, int16_t player);
void w2c_recalcIncome(struct W2cTurn *turn);
void w2c_computeUpkeep(struct W2cTurn *turn);
void w2c_applyIncome(struct W2cTurn *turn);

#endif
