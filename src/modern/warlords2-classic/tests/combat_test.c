#include "combat.h"
#include <stdio.h>
#include <string.h>

static void load_roster(W2cFighter *fighters, int count, const int8_t *strengths)
{
    for (int i = 0; i < count; ++i) {
        fighters[i].strength = strengths[i];
        fighters[i].alive = 1;
        fighters[i].wounds = (int8_t)(i % 3 != 2);
    }
}

int main(void)
{
    static const uint8_t deaths[] = {0, 0, 1, 0, 1, 1, 0, 0};
    static const int8_t attack[] = {2, 5, 1, 6}, defend[] = {4, 1, 1, 6, 3};
    W2cBattle battle = {0};
    W2cRandom random;
    w2c_srand(&random, 1);
    if (!w2c_resolveBattle(&battle, &random, 0, 0) || !battle.empty_battle || battle.death_count)
        return 1;
    battle.attacker_count = 4;
    battle.defender_count = 5;
    load_roster(battle.attackers, 4, attack);
    load_roster(battle.defenders, 5, defend);
    if (!w2c_resolveBattle(&battle, &random, 0, 0) || battle.death_count != 8 ||
        memcmp(battle.death_order, deaths, sizeof(deaths)) || !battle.attackers[3].alive ||
        battle.attackers[3].wounds != 0 || random.state != 0x9b3a5affUL)
        return 1;
    static const int8_t heroes[] = {1, 6}, garrison[] = {3, 5, 2};
    memset(&battle, 0, sizeof(battle));
    battle.attacker_count = 2;
    battle.defender_count = 3;
    load_roster(battle.attackers, 2, heroes);
    load_roster(battle.defenders, 3, garrison);
    battle.attackers[0].type = 28;
    w2c_srand(&random, 65535);
    if (!w2c_resolveBattle(&battle, &random, 1, 1) || battle.death_count != 3 ||
        battle.attackers[0].wounds != 1 || random.state != 0x80d48a45UL)
        return 1;
    puts("Classic battle results, casualties, tutorial protection and RNG "
         "matched.");
    return 0;
}
