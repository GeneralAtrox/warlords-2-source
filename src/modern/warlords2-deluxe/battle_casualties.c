#include "assault_internal.h"

int16_t w2d_heroItemStrength(const uint8_t *state, int16_t army)
{
    int16_t bonus = 0;
    for (int i = 0; i < 22; ++i) {
        const uint8_t *item = state + 0xce9 + 29*i;
        if (item[22] == 3 && read_word(item + 23) == army && item[20] == 1)
            bonus += (int8_t)item[21];
    }
    return bonus;
}

int16_t w2d_heroItemCommand(const uint8_t *state, int16_t army)
{
    int16_t bonus = 0;
    for (int i = 0; i < 22; ++i) {
        const uint8_t *item = state + 0xce9 + 29*i;
        if (item[22] != 3 || read_word(item + 23) != army) continue;
        if (item[20] == 2) bonus += (int8_t)item[21];
        if (item[20] == 8) ++bonus;
    }
    return bonus;
}

void w2d_awardHeroExperience(uint8_t *state, const W2DArmy *army, int16_t amount)
{
    if (army->type != 28 || army->bytes8to11[2] >= 40) return;
    uint8_t *record = state + 0x5e3 + army->bytes8to11[2];
    uint16_t points = (uint16_t)((*record >> 2) + amount);
    *record = (uint8_t)((*record & 3) | ((points < 60u ? points : 60u) << 2));
}

static void count_loss(uint8_t *game, int side, int opponent, unsigned category)
{
    if (side == 15) return;
    uint8_t *own = game + 0x1163 + 80*side + 10*side + 2*category;
    write_word(own,(int16_t)((uint16_t)read_word(own) + 1u));
    if (opponent != 15) {
        uint8_t *other = game + 0x1163 + 80*opponent + 10*side + 2*category;
        write_word(other,(int16_t)((uint16_t)read_word(other) + 1u));
    }
}

void w2d_recordBattleCasualties(uint8_t *game, const W2DArmy *army_base,
                               const W2DBattle *battle, const W2DFieldRoster *r,
                               const uint8_t *unit_flags, W2DSendLossTable send, void *context)
{
    int defender_survived = 0;
    for (int team = 0; team < 2; ++team) {
        const W2DCombatSide *units = team ? &battle->defenders : &battle->attackers;
        W2DArmy *const *records = team ? r->defenders : r->attackers;
        int side = team ? battle->defender_side : r->attacker_side;
        int opponent = team ? r->attacker_side : battle->defender_side;
        for (int i = 0; i < units->count; ++i) {
            if (units->alive[i]) {
                if (team) defender_survived = 1;
                continue;
            }
            if ((r->tile_class == 2 || r->tile_class == 3) && (records[i]->flags & 0x1000))
                count_loss(game,side,opponent,3);
            int type = units->types[i];
            count_loss(game,side,opponent,type == 28 ? 2 : unit_flags[type] ? 1 : 0);
        }
    }
    const W2DCombatSide *losers = defender_survived ? &battle->attackers : &battle->defenders;
    W2DArmy *const *records = defender_survived ? r->attackers : r->defenders;
    int side = defender_survived ? r->attacker_side : battle->defender_side;
    int opponent = defender_survived ? battle->defender_side : r->attacker_side;
    for (int i = 0; i < losers->count; ++i) {
        if (losers->types[i] != 28) continue;
        int16_t id = (int16_t)(records[i] - army_base);
        for (int item = 0; item < 8; ++item) {
            const uint8_t *entry = game + 0xce9 + 29*item;
            if (entry[22] == 3 && read_word(entry+23) == id) count_loss(game,side,opponent,4);
        }
    }
    if (send) {
        send(context,battle->defender_side,game+0x1163+80*battle->defender_side);
        send(context,r->attacker_side,game+0x1163+80*r->attacker_side);
    }
}
