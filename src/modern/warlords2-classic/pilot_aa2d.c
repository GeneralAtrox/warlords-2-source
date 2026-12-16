#include "pilot_aa2.h"

W2C_CALLEE_HOOK(int16_t, w2c_fightComputerFieldArmyBlocksaa2, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(int16_t, w2c_siteAtBlocksaa2, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(int16_t, w2c_fightComputerCityBlocksaa2, (int16_t city, int16_t a, int16_t b, int16_t *x, int16_t *y))

/* 1.02 1a8b:0001 (move_stack_to): the computer's leader (far pointer at ds:0x5e62) marches to (x,y); `silent` stops
   the final deselect. Returns the last movement status (0 when there is no leader or the point is off the map).
   Each round gives the plans aimed at the leader's tile their army (6087:0427), walks (1a8b:0c4f) and then acts on
   the status: 2 marks the selection done; 3 on a city tile (terrain class 10) that is not ours fights for it
   (1a8b:0254; the leader's city index is byte +0xf >> 1) and goes round again when that returns non-zero; 4 (also
   forced when the destination is reached) with orders mode 3 and a hero set (ds:0x5e5e) visits a ruin when the
   hero's tile has a site, and clears the selection's order bits; 5 fights a field army (1a8b:0476), going round again
   when armies are left. `aim` is ds:0x5dc6 (two words the fights are given as their battle tile, second word first). */
int16_t w2c_marchComputerStackBlock(int16_t x, int16_t y, int16_t silent, uint8_t *sel, uint8_t *armies,
                                    const uint8_t *aim, const uint8_t *tiles, const uint8_t *classes,
                                    const uint8_t *cities, const uint8_t *side, const uint8_t *armyCount,
                                    const uint8_t *sites, uint8_t *plans)
{
    (void)sites;
    int16_t result = 0, fought = 0, city = 0, mode = 0;
    int go = 1;
    uint8_t *lead;

    if (!aa2_far_null(sel + AA2_SEL_LEADER)) {
        lead = aa2_army(armies, sel + AA2_SEL_LEADER);
        city = (lead[0xf] >> 1) & 0x7f;
        mode = lead[0xe] & 0xf;
    }
    if (aa2_far_null(sel + AA2_SEL_LEADER) || x < 0 || y < 0 || x >= 0x70 || y >= 0x9c)
        return 0;
    while (go) {
        go = 0;
        lead = aa2_army(armies, sel + AA2_SEL_LEADER);
        w2c_assignPlansAtTile((int16_t)aa2_word(lead, 0), (int16_t)aa2_word(lead, 2), tiles, classes, plans,
                              armyCount, sel + AA2_SEL_HERO, 0x1e1d);
        result = W2C_CALL(w2c_moveStackBlocksaa2)(x, y, 1);
        lead = aa2_army(armies, sel + AA2_SEL_LEADER);
        if (aa2_word(lead, 0x12) == aa2_word(lead, 0) && aa2_word(lead, 2) == aa2_word(lead, 0x14)) {
            result = 4;
            aa2_put(lead, 0x14, 0xffff);
            aa2_put(lead, 0x12, 0xffff);
        }
        switch ((uint16_t)(result - 2)) {
        case 0:
            W2C_CALL(w2c_markSelectedArmiesDoneBlocksaa2)();
            break;
        case 1:
            if (classes[tiles[(uint16_t)(y * 0xe0 + x * 2)]] != 10)
                break;
            if (cities[2 + city * 0x41 + 0x15] != side[0])
                fought = W2C_CALL(w2c_fightComputerCityBlocksaa2)(city, (int16_t)aa2_word(aim, 2),
                                                                  (int16_t)aa2_word(aim, 0), &x, &y);
            if (fought != 0) {
                go = 1;
                lead = aa2_army(armies, sel + AA2_SEL_LEADER);
                city = (lead[0xf] >> 1) & 0x7f;
            }
            break;
        case 2:
            if (mode == 3 && !aa2_far_null(sel + AA2_SEL_HERO)) {
                for (int16_t i = (int16_t)aa2_word(armyCount, 0); i-- != 0;) {
                    if (aa2_word(sel, AA2_SEL_HERO + 2) == 0x1e1d &&
                        aa2_word(sel, AA2_SEL_HERO) == (uint16_t)(AA2_ARMY_BASE + i * 0x16)) {
                        const uint8_t *hero = armies + i * 0x16;
                        int16_t site = W2C_CALL(w2c_siteAtBlocksaa2)((int16_t)aa2_word(hero, 0), (int16_t)aa2_word(hero, 2));

                        if (site != -1)
                            W2C_CALL(w2c_visitRuinAfterMarchBlocks)(i, site);
                        break;
                    }
                }
                for (int i = 0; i < 8; i++) {
                    if (aa2_far_null(sel + i * 4))
                        continue;
                    uint8_t *army = aa2_army(armies, sel + i * 4);
                    army[0xe] &= 0xf0;
                    army[0xe] &= 0x8f;
                }
            }
            break;
        case 3:
            fought = W2C_CALL(w2c_fightComputerFieldArmyBlocksaa2)((int16_t)aa2_word(aim, 2),
                                                                   (int16_t)aa2_word(aim, 0));
            if (fought != 0)
                go = 1;
            break;
        default:
            break;
        }
    }
    if (silent == 0) {
        W2C_CALL(w2c_markSelectedArmiesDoneBlocksaa2)();
        W2C_CALL(w2c_deselectStackBlocksaa2)(1, 1);
    }
    return result;
}
