#include "lane5_calls.h"

#include <string.h>

/* 8065:1fbd */
void w2c_openGameOverDefeatDialog(uint8_t *menu, uint8_t *shown)
{
    W2C_CALL(w2c_l4PlayCue)(3);
    W2C_CALL(w2c_l4MouseHide)();
    l4_put(menu, 0, 1);
    W2C_CALL(w2c_l4DialogOpen)(22);
    W2C_CALL(w2c_l4UseScreen)(32);
    W2C_CALL(w2c_l4SetLook)(0x1e3, 1);
    l4_put(shown, 0, 1);
    W2C_CALL(w2c_l4MouseShow)();
}

/* 8065:1f68 */
void w2c_openEnemySurrenderOfferDialog(uint8_t *menu, uint8_t *offered)
{
    W2C_CALL(w2c_l4MouseHide)();
    l4_put(menu, 0, 1);
    W2C_CALL(w2c_l4PlayCue)(9);
    W2C_CALL(w2c_l4DialogOpen)(20);
    W2C_CALL(w2c_l4UseScreen)(30);
    W2C_CALL(w2c_l4SetLook)(0x1e5, 1);
    W2C_CALL(w2c_l4SetLook)(0x1e6, 1);
    l4_put(offered, 0, 1);
    W2C_CALL(w2c_l4MouseShow)();
}

/* 8065:1ecd */
void w2c_openVictoryCelebrationDialog(uint8_t *scenario, uint8_t *winners)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4PlayCue)(10);
    W2C_CALL(w2c_l4DialogOpen)(21);
    W2C_CALL(w2c_l4UseScreen)(31);
    W2C_CALL(w2c_l4SetLook)(0x1e4, 1);
    W2C_CALL(w2c_l4MouseShow)();
    for (int i = 0; i < 8; ++i) {
        if (!l4_word(scenario, SCN_ACTIVE + 2 * i)) continue;
        for (int j = 0; j < 8; ++j) {
            if (l4_word(scenario, SCN_ACTIVE + 2 * j) && !l4_word(scenario, SCN_COMPUTER + 2 * j))
                l4_put(winners, 2 * i, l4_word(scenario, SCN_SIDE));
        }
    }
}

/* 8065:1e4e */
void w2c_acceptComputerSurrender(uint8_t *scenario)
{
    int16_t side = l4_word(scenario, SCN_SIDE);
    for (int i = 0; i < 8; ++i) {
        if (l4_word(scenario, SCN_COMPUTER + 2 * i) == 1 && l4_word(scenario, SCN_ACTIVE + 2 * i))
            l4_put(scenario, SCN_ACTIVE + 2 * i, 0);
    }
    l4_put(scenario, 0x15b, 1);
    W2C_CALL(w2c_l4RecordBattle)(side, 7, side, 0, 0x2b03, 0x3125);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l5Defeat)();
    W2C_CALL(w2c_l4MouseShow)();
}

/* 8065:2004 */
void w2c_resumeWithWorldRevealed(uint8_t *menu, uint8_t *hidden)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4MouseShow)();
    l4_put(menu, 0, 0);
    W2C_CALL(w2c_l5ClearFog)();
    l4_put(hidden, 0, 0);
    W2C_CALL(w2c_l4RedrawGame)(1, 1, 1);
    W2C_CALL(w2c_l4Production)(0);
}

/* 8065:2046 */
void w2c_rejectSurrenderAndContinue(uint8_t *menu)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4MouseShow)();
    l4_put(menu, 0, 0);
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
    W2C_CALL(w2c_l4Production)(0);
}

/* 8065:18ab */
void w2c_checkAndEliminateDefeatedSides(uint8_t *scenario, const uint8_t *armies, const uint8_t *cities,
    uint8_t *message)
{
    int human = 0;
    W2C_CALL(w2c_l4CountCities)();
    for (int side = 0; side < 8; ++side)
        if (l4_word(scenario, SCN_ACTIVE + 2 * side) && !l4_word(scenario, SCN_COMPUTER + 2 * side)) {
            human = 1;
            break;
        }
    for (int16_t side = 0; side < 8; ++side) {
        if (!l4_word(scenario, SCN_ACTIVE + 2 * side) || l4_word(cities, 2 * side)) continue;
        for (int i = l4_word(scenario, 0x181); i-- > 0;) {
            const uint8_t *a = armies + 22 * i;
            if (a[5] != side) continue;
            uint32_t address = 0x1e1d8880u + 22u * (unsigned)i;
            if (a[4] == 28) {
                int16_t current = l4_word(scenario, SCN_SIDE);
                l4_put(scenario, SCN_SIDE, side);
                W2C_CALL(w2c_l4DropItems)(address, l4_word(a, 0), l4_word(a, 2));
                l4_put(scenario, SCN_SIDE, current);
            }
            W2C_CALL(w2c_l4ReleaseArmy)(address);
        }
        W2C_CALL(w2c_l4RecordBattle)(side, 4, side, 0, 0x2b00, 0x3125);
        W2C_CALL(w2c_l4FormatOneFar)(message, W2C_CALL(w2c_l4Text)(11, -1), L4_SCENARIO + 20u * (unsigned)side);
        if (!l4_word(scenario, SCN_COMPUTER + 2 * side) || human)
            W2C_CALL(w2c_l5WaitText)(message);
        else
            W2C_CALL(w2c_l4FlashBanner)(message, 100);
        l4_put(scenario, SCN_ACTIVE + 2 * side, 0);
        l4_put(scenario, 0x185 + 20 * side, 0);
        for (int i = 0; i < 8; ++i) {
            uint8_t *a = scenario + SCN_RELATIONS + 8 * side + i;
            uint8_t *b = scenario + SCN_RELATIONS + 8 * i + side;
            *a = (uint8_t)((*a & 0xf0) | 5);
            *b = (uint8_t)((*b & 0xf0) | 5);
        }
    }
    memset(message, 0, 80);
}

static void end_notices(int16_t group)
{
    for (int16_t i = 0; i < 4; i += 2) {
        uint32_t second = W2C_CALL(w2c_l4Text)(group, (int16_t)(i + 1));
        uint32_t first = W2C_CALL(w2c_l4Text)(group, i);
        W2C_CALL(w2c_l4WaitBoxTwo)(first, second);
    }
}

/* 8065:1aed */
void w2c_checkVictoryAndEndGame(uint8_t *scenario, const uint8_t *cities, const uint8_t *tiles,
    uint8_t *message)
{
    int intact = 0, humans = 0, computers = 0, last = 0, any = 0, hadHuman = 0;
    W2C_CALL(w2c_l4CountCities)();
    int total = l4_word(scenario, 0x157b);
    for (int i = 0; i < total; ++i) {
        const uint8_t *city = scenario + 0x157d + 65 * i;
        int at = 224 * l4_word(city, 2) + 2 * l4_word(city, 0);
        if (scenario[0x710 + tiles[at]] == 10) ++intact;
    }
    for (int i = 7; i >= 0; --i) {
        int playing = l4_word(scenario, SCN_ACTIVE + 2 * i);
        int controller = l4_word(scenario, SCN_COMPUTER + 2 * i);
        if (playing) any = 1;
        if (!controller) {
            hadHuman = 1;
            if (playing) {
                ++humans;
                last = i;
            } else {
                l4_put(scenario, SCN_COMPUTER + 2 * i, 1);
            }
        } else if (playing && controller == 1) ++computers;
    }
    if (!any) {
        end_notices(12);
        W2C_CALL(w2c_l5EndSession)();
    }
    if (l4_word(scenario, 0x15b)) return;
    if (!humans && hadHuman) end_notices(13);
    if (humans == 1 && !computers && l4_word(cities, 2 * last) > intact / 2) {
        l4_put(scenario, 0x15b, 1);
        W2C_CALL(w2c_l4RecordBattle)((int16_t)last, 7, (int16_t)last, 0, 0x2b01, 0x3125);
    } else if (!humans && computers == 1) {
        int16_t winner = 0;
        l4_put(scenario, 0x15b, 1);
        while (winner < 8 && !l4_word(scenario, SCN_ACTIVE + 2 * winner)) ++winner;
        W2C_CALL(w2c_l4FormatOneFar)(message, W2C_CALL(w2c_l4Text)(15, 0), L4_SCENARIO + 20u * (unsigned)winner);
        W2C_CALL(w2c_l5WaitText)(message);
        memset(message, 0, 80);
        l4_put(scenario, SCN_COMPUTER + 2 * winner, 0);
        W2C_CALL(w2c_l4RecordBattle)(winner, 7, winner, 0, 0x2b02, 0x3125);
    } else if (humans == 1 && computers && !l4_word(scenario, 0x15d)) {
        int strongest = 0;
        for (int i = 0; i < 8; ++i)
            if (l4_word(scenario, SCN_ACTIVE + 2 * i) && l4_word(scenario, SCN_COMPUTER + 2 * i) == 1 &&
                l4_word(cities, 2 * i) > strongest)
                strongest = l4_word(cities, 2 * i);
        int held = l4_word(cities, 2 * last);
        if (held > total / 2 && held > strongest + total / 8) l4_put(scenario, 0x15d, 1);
    }
}
