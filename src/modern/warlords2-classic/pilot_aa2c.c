#include "pilot_aa2.h"

W2C_CALLEE_HOOK(void, w2c_redrawBoardBlocksaa2, (void))
W2C_CALLEE_HOOK(int16_t, w2c_markSelectedArmiesDoneBlocksaa2, (void))
W2C_CALLEE_HOOK(void, w2c_deselectStackBlocksaa2, (int16_t redraw, int16_t flag))
W2C_CALLEE_HOOK(uint32_t, w2c_getFileStringBlocksaa2, (int16_t low, int16_t high))
W2C_CALLEE_HOOK(void, w2c_showMessageBlocksaa2, (uint32_t text))
W2C_CALLEE_HOOK(void, w2c_mousePositionBlocksaa2, (uint32_t *position))
W2C_CALLEE_HOOK(void, w2c_citySquareRedrawBlocksaa2, (void))
W2C_CALLEE_HOOK(int16_t, w2c_rerouteCityAssaultBlocksaa2, (int16_t city, int16_t a, int16_t b))
W2C_CALLEE_HOOK(void, w2c_computerConquestBlocksaa2, (int16_t city, int16_t oldOwner))
W2C_CALLEE_HOOK(int16_t, w2c_moveStackBlocksaa2, (int16_t x, int16_t y, int16_t silent))

/* Clears the low nibble of byte +0xe and, with `keep`, masks byte +0xf of every selected army. */
static void clear_selected_orders(uint8_t *sel, uint8_t *armies)
{
    for (int i = 7; i >= 0; i--) {
        if (aa2_far_null(sel + i * 4))
            continue;
        uint8_t *army = aa2_army(armies, sel + i * 4);
        army[0xe] &= 0xf0;
        army[0xf] &= 1;
    }
}

/* 1.02 1a8b:0254 (enter_or_attack_city): the computer stack reaches city `city` and fights for it at (b, a) (the
   two words are passed on to the battle; auto_ui_being_attacked takes (a, b)). `outX`/`outY` get the city to march on
   to. Neutral city (owner 15): fight, then the AI block (ds:0x40ee) notes +0x56+city = 1 if it is now ours. Enemy
   city: if the AI's chosen target (+0x46) is another city (or no hero is assigned, ds:0x5e5e), 623c:1771 may
   re-route; a re-route sends the selected armies there (orders low nibble 1, city in byte +0xf) and returns 1;
   otherwise fight, and if it falls call 5e97:0000. The selection's order bits are cleared at the end (returns 0). */
int16_t w2c_fightComputerCityBlock(int16_t city, int16_t a, int16_t b, int16_t *outX, int16_t *outY,
                                   const uint8_t *flag, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                                   uint8_t *sel, uint8_t *armies)
{
    const uint8_t *record = cities + 2 + city * 0x41;
    uint8_t owner = record[0x15];
    int16_t current = (int16_t)aa2_word(side, 0);

    if (owner == 0x0f) {
        if (aa2_word(flag, 0) != 0)
            W2C_CALL(w2c_centerViewOnLeaderBlocksaa2)();
        (void)W2C_CALL(w2c_autoUiBeingAttackedBlocks)(a, b, 1);
        if (aa2_word(flag, 0) != 0) {
            if (aa2_far_null(sel + AA2_SEL_LEADER)) {
                W2C_CALL(w2c_redrawBoardBlocksaa2)();
                W2C_CALL(w2c_citySquareRedrawBlocksaa2)();
            } else {
                W2C_CALL(w2c_centerViewOnLeaderBlocksaa2)();
            }
        }
        if ((int8_t)record[0x15] == current)
            ai[0x56 + city] = 1;
    } else if (owner != (uint8_t)current) {
        int16_t target = city;

        if ((int16_t)aa2_word(ai, 0x46) != city || aa2_far_null(sel + AA2_SEL_HERO))
            target = W2C_CALL(w2c_rerouteCityAssaultBlocksaa2)(city, a, b);
        if (target != city) {
            for (int i = 7; i >= 0; i--) {
                if (aa2_far_null(sel + i * 4))
                    continue;
                uint8_t *army = aa2_army(armies, sel + i * 4);
                army[0xe] = (uint8_t)((army[0xe] & 0xf0) | 1);
                army[0xf] = (uint8_t)((army[0xf] & 1) | (uint8_t)((target & 0x7f) << 1));
            }
            *outX = (int16_t)aa2_word(cities, (uint16_t)(2 + target * 0x41));
            *outY = (int16_t)aa2_word(cities, (uint16_t)(4 + target * 0x41));
            return 1;
        }
        if (aa2_word(flag, 0) != 0)
            W2C_CALL(w2c_centerViewOnLeaderBlocksaa2)();
        (void)W2C_CALL(w2c_autoUiBeingAttackedBlocks)(a, b, 1);
        if ((int8_t)record[0x15] == current)
            W2C_CALL(w2c_computerConquestBlocksaa2)(city, (int16_t)(int8_t)owner);
        if (aa2_word(flag, 0) != 0) {
            if (aa2_far_null(sel + AA2_SEL_LEADER)) {
                W2C_CALL(w2c_redrawBoardBlocksaa2)();
                W2C_CALL(w2c_citySquareRedrawBlocksaa2)();
            } else {
                W2C_CALL(w2c_centerViewOnLeaderBlocksaa2)();
            }
        }
    }
    clear_selected_orders(sel, armies);
    return 0;
}

/* 1.02 1c8c:01fd (move_stack_step_with_tutorial): walks the selection to (x,y) (when both are 0 the point under
   the mouse, 22bf:0af4, mapped to a tile through the view origin at 3c04:0x175/0x177 and 40-pixel squares),
   returning the movement status. Does nothing (returns 0) without a leader (far pointer at ds:0x5e62) or for a
   point off the map. Afterwards the leader's destination (+0x12, +0x14) is cleared if reached; status 0 redraws the
   board; status 2 marks the selection done, deselects and, on turn 1 with tutorial hints on (3c04:0x12e), shows
   message 9:0x19; otherwise the commands are refreshed and the tutorial hints are checked once each: an enemy
   city next to the leader (3c04:0x134 bit 4, message 4) and the leader hero (type 0x1c) on a tile of class 11
   (bit 7, message 5). `offsets` is ds:0x2b4c: eight x then eight y neighbour offsets. */
int16_t w2c_moveHumanSelectionBlock(int16_t x, int16_t y, uint8_t *sel, uint8_t *armies, const uint8_t *view,
                                    const uint8_t *side, uint8_t *flags, const uint8_t *cities,
                                    const uint8_t *offsets, const uint8_t *tiles, const uint8_t *classes)
{
    int16_t status;
    uint8_t *lead;

    if (aa2_far_null(sel + AA2_SEL_LEADER) || x < 0 || y < 0 || x >= 0x70 || y >= 0x9c)
        return 0;
    if (x == 0 && y == 0) {
        uint32_t pos = 0;
        W2C_CALL(w2c_mousePositionBlocksaa2)(&pos);
        x = (int16_t)(aa2_word(view, 2) + (int16_t)(((int16_t)(pos & 0xffff) - 0x10) / 0x28));
        y = (int16_t)(aa2_word(view, 0) + (int16_t)(((int16_t)(pos >> 16) - 0x1e) / 0x28));
    }
    status = W2C_CALL(w2c_moveStackBlocksaa2)(x, y, 0);
    lead = aa2_army(armies, sel + AA2_SEL_LEADER);
    if (aa2_word(lead, 0x12) == aa2_word(lead, 0) && aa2_word(lead, 2) == aa2_word(lead, 0x14)) {
        aa2_put(lead, 0x14, 0xffff);
        aa2_put(lead, 0x12, 0xffff);
    }
    if (status == 0)
        W2C_CALL(w2c_redrawBoardBlocksaa2)();
    if (status == 2) {
        W2C_CALL(w2c_markSelectedArmiesDoneBlocksaa2)();
        W2C_CALL(w2c_deselectStackBlocksaa2)(1, 1);
        if (aa2_word(flags, 0) != 0 && W2C_CALL(w2c_gameTurnNumberBlocks)() == 1)
            W2C_CALL(w2c_showMessageBlocksaa2)(W2C_CALL(w2c_getFileStringBlocksaa2)(0x19, 9));
        return 2;
    }
    W2C_CALL(w2c_refreshCommandsBlocksaa2)();
    if (aa2_word(flags, 0) == 0)
        return status;
    if (!(flags[6] & 0x10)) {
        for (int i = 0; i < 8; i++) {
            int16_t nx = (int16_t)(aa2_word(lead, 0) + aa2_word(offsets, (uint16_t)(i * 2)));
            int16_t ny = (int16_t)(aa2_word(lead, 2) + aa2_word(offsets, (uint16_t)(0x10 + i * 2)));
            int16_t found = W2C_CALL(w2c_cityAtTileBlocks)(nx, ny);

            if (found >= 0 && (int16_t)(int8_t)cities[2 + found * 0x41 + 0x15] != (int16_t)aa2_word(side, 0)) {
                flags[6] |= 0x10;
                W2C_CALL(w2c_showMessageBlocksaa2)(W2C_CALL(w2c_getFileStringBlocksaa2)(0x19, 4));
                break;
            }
        }
    }
    if (!(flags[6] & 0x80)) {
        lead = aa2_army(armies, sel + AA2_SEL_LEADER);
        uint16_t tile = (uint16_t)(aa2_word(lead, 2) * 0xe0 + aa2_word(lead, 0) * 2);
        if (classes[tiles[tile]] == 0x0b && lead[4] == 0x1c) {
            flags[6] |= 0x80;
            W2C_CALL(w2c_showMessageBlocksaa2)(W2C_CALL(w2c_getFileStringBlocksaa2)(0x19, 5));
        }
    }
    return status;
}
