#include "pilot_aa5.h"

static void clearList(uint8_t list[16])
{
    for (int k = 0; k < 16; ++k)
        list[k] = 0xff;
}

/* 1.02 6087:07ea (auto_str_scan_dist_status_bonus): sends hero slot `slot` (army id = word 2 * slot of the targets
   record) to its target: kind 3 the site number at +0x34 (sites, x +0, y +2 of 31-byte records), any other kind
   the ground item number at +0x3c (words at 3c04:0xd02 + 29 * item, x then y; item + 1000 is the order). The hero's
   stack on its tile (623c:13b2 with its order, 12 moves) must exist. A hero in a city (word +0xc + 2 * slot of the
   record) whose nearest enemy army (57ea:0a3e, the original) is 15 or more away, or who has a stack member of
   a unit type with a trait byte (ds:0x45c4 + 6 * type), goes on alone or with that member; the stack is then
   marked (623c:14d3). Nothing more is done when the city's AI byte (+0x182) equals the stack size under 3 and an enemy
   is near. Otherwise the stack mode is set (1c8c:0529, the original), the stack ordered (623c:0ae7, the original: kind
   3 and the site for a site, kind 4 and 0 for an item with its x, y written into the leader's destination), and
   marched (1a8b:0001, the original). Returns 1 when the march returned 4. scratch is 16 spare bytes the stack list
   is lent to the original callee in; they are restored afterwards. */
int16_t w2c_issueComputerRuinOrderBlock(int16_t slot, int16_t kind, const uint8_t *targets, uint8_t *scratch,
                                        const uint8_t *sites, const uint8_t *items, uint8_t *map,
                                        const uint8_t *traits, const uint8_t *ai, const uint8_t *armyCount,
                                        const uint8_t *side, uint8_t *state, uint8_t *twoMarked)
{
    int16_t result = 0, hero = (int16_t)aa5Word(targets, (uint16_t)(slot * 2));
    int16_t tx, ty, order, count, city, nearest = 0, chosen;
    const uint8_t *h = AA5_ARMY(map, hero);
    uint8_t list[16], saved[16];

    if (kind == 3) {
        int16_t site = (int16_t)aa5Word(targets, 0x34);
        tx = (int16_t)aa5Word(sites, AA5_SITE(site));
        ty = (int16_t)aa5Word(sites, (uint16_t)(AA5_SITE(site) + 2));
        order = site;
    } else {
        int16_t item = (int16_t)aa5Word(targets, 0x3c);
        tx = (int16_t)aa5Word(items, (uint16_t)(item * 0x1d));
        ty = (int16_t)aa5Word(items, (uint16_t)(item * 0x1d + 2));
        order = (int16_t)(item + 1000);
    }
    (void)w2c_mapDistance(tx, ty, (int16_t)aa5Word(h, 0), (int16_t)aa5Word(h, 2));
    count = w2c_collectStackAtTileByOrder((int16_t)aa5Word(h, 0), (int16_t)aa5Word(h, 2), list,
                                          (int16_t)((h[0xe] >> 4) & 7), (int16_t)(h[0xe] & 0xf), 0xc, side,
                                          armyCount, map + 0x8880, state, twoMarked);
    if (count == 0)
        return 0;
    city = (int16_t)aa5Word(targets, (uint16_t)(0xc + slot * 2));
    nearest = city == -1 ? 100
                         : W2C_CALL(w2c_nearestArmyDistanceBlocksaa5)((int16_t)aa5Word(h, 0), (int16_t)aa5Word(h, 2), -1);
    if (city != -1) {
        chosen = -1;
        for (int dx = 7; dx >= 0; --dx) {
            int16_t id = (int16_t)aa5Word(list, (uint16_t)(dx * 2));
            if (id != -1 && traits[(uint16_t)((int16_t)(int8_t)AA5_ARMY(map, id)[4] * 6)] != 0)
                chosen = id;
        }
        if (chosen != -1 || nearest >= 0xf) {
            clearList(list);
            aa5Put(list, 0, (uint16_t)hero);
            if (chosen != -1)
                aa5Put(list, 2, (uint16_t)chosen);
            count = chosen != -1 ? 2 : 1;
            w2c_markStackArmyPointers(list, map + 0x8880, state, twoMarked, 0x1e1d);
        }
    }
    if (!(city == -1 || ai[(uint16_t)(0x182 + city)] != count || count >= 3 || nearest >= 0xf))
        return 0;
    if (city != -1 && count == 3) {
        clearList(list);
        aa5Put(list, 0, (uint16_t)hero);
        w2c_markStackArmyPointers(list, map + 0x8880, state, twoMarked, 0x1e1d);
    }
    W2C_CALL(w2c_stackMovementModeBlocksaa5)();
    if (order == -1)
        return 0;
    for (int k = 0; k < 16; ++k) {
        saved[k] = scratch[k];
        scratch[k] = list[k];
    }
    if (order >= 1000) {
        uint8_t *leader;
        W2C_CALL(w2c_issueCityOrderBlocks)((int16_t *)scratch, 4, 0, 0);
        leader = map + aa5Word(state, 0x64);
        aa5Put(leader, 0x12, aa5Word(items, (uint16_t)((order - 1000) * 0x1d)));
        aa5Put(leader, 0x14, aa5Word(items, (uint16_t)((order - 1000) * 0x1d + 2)));
    } else {
        W2C_CALL(w2c_issueCityOrderBlocks)((int16_t *)scratch, 3, order, 0);
    }
    for (int k = 0; k < 16; ++k)
        scratch[k] = saved[k];
    {
        const uint8_t *leader = map + aa5Word(state, 0x64);
        if (W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)aa5Word(leader, 0x12), (int16_t)aa5Word(leader, 0x14), 0) == 4)
            result = 1;
    }
    return result;
}
