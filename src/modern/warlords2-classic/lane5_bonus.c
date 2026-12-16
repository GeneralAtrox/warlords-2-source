#include "lane5_calls.h"
#include <string.h>

/* A type record has four personal terrain modifiers at 32, four
 * group modifiers at 40, then the special combat effects. */

/* 89e0:1a07 */
uint32_t w2c_formatArmyCombatBonusLine(int16_t type, uint32_t army, const uint8_t *record,
    const uint8_t *leadership, uint8_t *text, uint8_t *data)
{
    int16_t label = 0, amount = 0;
    W2C_CALL(w2c_l4StrCopy)(text, W2C_CALL(w2c_l4Text)(163, 0));
    if (army && (l4_word(record, 12) & 0x1000)) {
        label = 1;
    } else if (type == 28 && army) {
        int strength = (int8_t)record[8] + W2C_CALL(w2c_l5BattleItems)(army);
        int command = l4_word(leadership, strength * 2) + W2C_CALL(w2c_l5CommandItems)(army);
        label = 2;
        amount = (int16_t)(command > 6 ? 6 : command);
    } else {
        if (type != 28) W2C_CALL(w2c_l5ArmyRow)(type, data);
        int effect = l4_word(data, 52);
        if (effect == 2 || effect == 3) {
            label = (int16_t)(effect + 1);
        } else if (l4_word(data, 48)) {
            label = 5;
            amount = l4_word(data, 42);
        } else if (l4_word(data, 46) && l4_word(data, 44) && l4_word(data, 42) && l4_word(data, 40)) {
            label = 16;
            amount = l4_word(data, 40);
        } else if (effect == 1) {
            label = 6;
        } else if (l4_word(data, 50)) {
            label = 7;
            amount = l4_word(data, 50);
        } else {
            for (int i = 0; i < 8; ++i) {
                amount = l4_word(data, 46 - 2 * i);
                if (amount) {
                    label = (int16_t)(8 + i);
                    break;
                }
            }
        }
    }
    if (label == 1 || label == 3 || label == 4 || label == 6)
        W2C_CALL(w2c_l4StrCopy)(text, W2C_CALL(w2c_l4Text)(163, label));
    else if (label)
        W2C_CALL(w2c_l4FormatWord)(text, W2C_CALL(w2c_l4Text)(163, label), amount);
    memset(data, 0, 62);
    return 0x31255c88u;
}

/* 89e0:1b9c */
void w2c_collectStackBonusBreakdown(uint8_t *out, const uint8_t *count, const uint8_t *slots,
    const uint8_t *armies, const uint8_t *selected, const uint8_t *leader, const uint8_t *cap,
    const uint8_t *leadership, uint8_t *data)
{
    const uint8_t *head = slot_army(armies, leader, 0);
    int terrain = W2C_CALL(w2c_l5Terrain)(l4_word(head, 0), l4_word(head, 2));
    int n = l4_word(count, 0), command = 0, best = 0;
    for (int i = 0; i < n; ++i) {
        if (!l4_word(selected, 2 * i)) continue;
        const uint8_t *a = slot_army(armies, slots, i);
        if (l4_word(a, 12) & 0x1000) continue;
        if (a[4] == 28) {
            uint32_t ptr = l4_long(slots, 4 * i);
            int value = (int8_t)a[8] + W2C_CALL(w2c_l5BattleItems)(ptr);
            command += l4_word(leadership, 2 * (value < 9 ? value : 9)) + W2C_CALL(w2c_l5CommandItems)(ptr);
        } else {
            W2C_CALL(w2c_l5ArmyRow)((int8_t)a[4], data);
            int bonus = l4_word(data, 40 + 2 * terrain);
            if (bonus > best) best = bonus;
        }
    }
    command += best;
    if (command > l4_word(cap, 0)) command = l4_word(cap, 0);
    for (int i = 0; i < n; ++i) {
        if (!l4_word(selected, 2 * i)) continue;
        const uint8_t *a = slot_army(armies, slots, i);
        int strength = (int8_t)a[8];
        if (a[4] != 28) W2C_CALL(w2c_l5ArmyRow)((int8_t)a[4], data);
        if (l4_word(a, 12) & 0x1000) strength = 4;
        else if (a[4] == 28) strength += W2C_CALL(w2c_l5BattleItems)(l4_long(slots, 4 * i));
        else strength += l4_word(data, 32 + 2 * terrain);
        l4_put(out, 2 * i, (strength < 9 ? strength : 9) + command);
    }
    memset(data, 0, 62);
}
