#include "dlane15_b.h"

enum { ARMIES = 0x8880, ARMY_SIZE = 22, ARMY_SEGMENT = 0x2dc1, SITE_SEEN = 0x1d, SITE_ACTIVE = 0x1b,
       SITE_KIND = 0x18, SITE_ITEM = 0x19 };

/* 2.2.4 6a0f:03fd: after the current computer side's stack reaches (x, y). With quests on (word 3ba8:0x11e) and the
   side's quest active (its 12-byte record at 3ba8:0x1103: active, kind, hero, city), when the quest hero is in the
   moving group (roster) and the quest is to take (kind 4) or raze (kind 5) the city at (x, y), the plan counts the
   quest (+0x4a) and drops its target (+0x46 = -1); a raze razes the city (71cd:1a8f) and both report (9fbe:20be). */
void w2d_checkComputerCityQuestBlocks(int16_t x, int16_t y, const uint8_t *state, uint8_t *plan,
                                      const uint8_t *roster)
{
    int16_t cur = l15b_rd16(state, L15B_SIDE);
    uint16_t quest = (uint16_t)(L15B_QUESTS + (uint16_t)(cur * 12));
    int16_t city, kind, found = 0;
    if (!l15b_rd16(state, L15B_QUESTS_ON) || !l15b_rd16(state, quest))
        return;
    for (int16_t i = (int8_t)roster[0]; i-- != 0;) {
        uint16_t hero = (uint16_t)((uint16_t)(l15b_rd16(state, (uint16_t)(quest + 4)) * ARMY_SIZE) + ARMIES);
        uint16_t at = (uint16_t)(2 + (uint16_t)(i * 4));
        if ((uint16_t)l15b_rd16(roster, (uint16_t)(at + 2)) == ARMY_SEGMENT &&
            (uint16_t)l15b_rd16(roster, at) == hero)
            found = 1;
    }
    if (!found)
        return;
    kind = l15b_rd16(state, (uint16_t)(quest + 2));
    if (kind != 4 && kind != 5)
        return;
    city = W2D_CALL(w2d_l15b_getCityAt)(x, y);
    if (l15b_rd16(state, (uint16_t)(quest + 6)) != city)
        return;
    l15b_wr16(plan, 0x4a, (int16_t)(l15b_rd16(plan, 0x4a) + 1));
    l15b_wr16(plan, 0x46, -1);
    if (l15b_rd16(state, (uint16_t)(quest + 2)) == 5) {
        W2D_CALL(w2d_l15b_razeCity)(city, 1);
        W2D_CALL(w2d_l15b_questReport)(2, 0, 0, 0, 0);
    } else {
        W2D_CALL(w2d_l15b_questReport)(4, 0, 0, 0, 0);
    }
}

/* The item kind (byte +20 of its 29-byte record at 3ba8:0xce9) of the item a site holds. */
static int16_t held_item_kind(const uint8_t *state, uint16_t site)
{
    int16_t item = (int8_t)state[(uint16_t)(site + SITE_ITEM)];
    return (int8_t)state[(uint16_t)(L15B_ITEM_KINDS + (uint16_t)(item * L15B_ITEM_SIZE))];
}

/* 2.2.4 6a0f:0915: the sage shows the current side the nearest active site (word +0x1b set) within 35 squares of the selected
   army (far pointer ds:0x804c) that the side has not seen and whose square is not flagged (bit 6 of its second
   map byte): a site of kind 5, or (while none is chosen) one of kind 2 holding an item of kind 5 within 10 or of
   kind 6 within 15, counted 10 squares further. The site is marked seen by the side (bit side of its word +0x1d),
   sent (1762:1902), shown on the map (bb3d:19bf) and the side redrawn (8f1a:0af5); the map view is refreshed
   (b21f:254e, b21f:0000) unless the hidden-map word 3ba8:0x124 is set for a computer side, outside a remote game
   (3ba8:0x159) whose panel and report bytes are both clear. Returns 1 when a site was shown, else 0. */
int16_t w2d_revealNearbySageSiteBlocks(uint8_t *state, const uint8_t *tiles, const uint8_t *selected,
                                       const uint8_t *panel, const uint8_t *report)
{
    int16_t best = 10000, pick = -1;
    int16_t x = l15b_rd16(selected, 0), y = l15b_rd16(selected, 2);
    int16_t cur = l15b_rd16(state, L15B_SIDE);
    uint16_t bit = (uint16_t)(1u << (cur & 31));
    uint16_t site;
    for (int16_t i = 0; l15b_rd16(state, L15B_RUIN_COUNT) > i; ++i) {
        int16_t distance, sx, sy;
        site = (uint16_t)(L15B_RUINS + (uint16_t)(i * L15B_RUIN_SIZE));
        sx = l15b_rd16(state, site);
        sy = l15b_rd16(state, (uint16_t)(site + 2));
        if (!l15b_rd16(state, (uint16_t)(site + SITE_ACTIVE)) ||
            ((uint16_t)l15b_rd16(state, (uint16_t)(site + SITE_SEEN)) & bit))
            continue;
        if ((tiles[(uint16_t)((uint16_t)(sy * 0xe0) + (uint16_t)(sx * 2) + 1)] >> 6) & 1)
            continue;
        distance = W2D_CALL(w2d_l15b_lordsDistance)(sx, sy, x, y);
        if (distance >= 35)
            continue;
        if (pick == -1 && state[(uint16_t)(site + SITE_KIND)] == 2) {
            int16_t kind = held_item_kind(state, site);
            if ((kind == 5 && distance <= 10) || (kind == 6 && distance <= 15)) {
                distance = (int16_t)(distance + 10);
                if (distance < best) {
                    best = distance;
                    pick = i;
                }
            }
        }
        if (state[(uint16_t)(site + SITE_KIND)] == 5 && distance < best) {
            best = distance;
            pick = i;
        }
    }
    if (pick == -1)
        return 0;
    site = (uint16_t)(L15B_RUINS + (uint16_t)(pick * L15B_RUIN_SIZE));
    l15b_wr16(state, (uint16_t)(site + SITE_SEEN),
              (int16_t)((uint16_t)l15b_rd16(state, (uint16_t)(site + SITE_SEEN)) | bit));
    W2D_CALL(w2d_l15b_sendRuinRecord)(pick);
    W2D_CALL(w2d_l15b_showSite)(l15b_rd16(state, site), l15b_rd16(state, (uint16_t)(site + 2)));
    W2D_CALL(w2d_l15b_redrawSide)(cur);
    if (!l15b_rd16(state, L15B_HIDDEN) || (l15b_rd16(state, L15B_REMOTE) && !*panel && !*report) ||
        !l15b_side_word(state, L15B_LEVELS, cur)) {
        W2D_CALL(w2d_l15b_viewSide)(cur);
        W2D_CALL(w2d_l15b_refreshView)(1, 1, 0, 0);
    }
    return 1;
}
