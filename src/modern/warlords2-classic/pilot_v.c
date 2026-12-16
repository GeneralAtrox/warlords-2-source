#include "pilot_v.h"

#include "pilot_g.h"
#include "pilot_p.h"
#include "pilot_r.h"

W2C_CALLEE_HOOK(int16_t, w2c_inPortCityBlocks, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(int16_t, w2c_visibleNearArmyBlocks, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(void, w2c_issueCityOrderBlocks, (int16_t *party, int16_t kind, int16_t index, int16_t flag))
W2C_CALLEE_HOOK(int16_t, w2c_visitRuinAfterMarchBlocks, (int16_t hero, int16_t city))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Offset of map cell (x, y) in the workspace's tile-type map (112 cells a row from +0x6120), in the original's
   16-bit arithmetic: dx and dy move off the cell by whole cells, so a row above or below the map still lands in
   the block the way it does in the original. */
static uint16_t tileAt(int16_t x, int16_t y)
{
    return (uint16_t)((uint16_t)(y * 0x70) + (uint16_t)x + 0x6120);
}

/* 1.02 4bed:0449 (FUN_4bed_0449): draws every cell of the 112x156 map on the mini-map, column by column, through
   the mini-map cell routine 4bed:03aa (w2c_drawMiniMapCell). */
void w2c_redrawWholeMiniMap(const uint8_t *miniMapOn, const uint8_t *terrain, const uint8_t *workspace)
{
    for (int16_t x = 0; x < 0x70; x++)
        for (int16_t y = 0; y < 0x9c; y++)
            w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
}

/* 1.02 4c49:0087 (FUN_4c49_0087): sets player `player`'s two map points in the random-map workspace (the
   words at +0x244 and +0x254, 4 bytes each, indexed by player). With the player's word at +0x2c at most 2 they
   are plain copies of the start points at +0x8c and +0x90 (8 bytes each). Above 2 each is the start point moved
   by -10 times the offset pair at +0xac/+0xae (4 bytes each, the second one taken for player+1 modulo 4), walked
   randomly by w2c_wanderMapPoint (16 faces, snapped to the edge), marked tile type 7 on the map and drawn on the
   mini-map. */
void w2c_setPlayerMapCoordinates(W2cRandom *r, int16_t player, uint8_t *workspace, const uint8_t *miniMapOn,
                                 const uint8_t *terrain)
{
    uint16_t p = (uint16_t)player;
    int16_t next = (int16_t)(((int16_t)(player + 1)) % 4);
    int16_t x, y;
    if ((int16_t)word16(workspace, (uint16_t)(0x2c + p * 2)) <= 2) {
        put16(workspace, (uint16_t)(0x244 + p * 4), word16(workspace, (uint16_t)(0x8c + p * 8)));
        put16(workspace, (uint16_t)(0x246 + p * 4), word16(workspace, (uint16_t)(0x8e + p * 8)));
        put16(workspace, (uint16_t)(0x254 + p * 4), word16(workspace, (uint16_t)(0x90 + p * 8)));
        put16(workspace, (uint16_t)(0x256 + p * 4), word16(workspace, (uint16_t)(0x92 + p * 8)));
        return;
    }
    x = (int16_t)word16(workspace, (uint16_t)(0x8c + p * 8));
    y = (int16_t)word16(workspace, (uint16_t)(0x8e + p * 8));
    x = (int16_t)(x + (int16_t)(-(int16_t)word16(workspace, (uint16_t)(0xac + p * 4)) * 10));
    y = (int16_t)(y + (int16_t)(-(int16_t)word16(workspace, (uint16_t)(0xae + p * 4)) * 10));
    w2c_wanderMapPoint(r, &x, &y, 0x10, 1);
    workspace[(uint16_t)(tileAt(0, y) + (uint16_t)x)] = 7;
    w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
    put16(workspace, (uint16_t)(0x244 + p * 4), (uint16_t)x);
    put16(workspace, (uint16_t)(0x246 + p * 4), (uint16_t)y);
    x = (int16_t)word16(workspace, (uint16_t)(0x90 + p * 8));
    y = (int16_t)word16(workspace, (uint16_t)(0x92 + p * 8));
    x = (int16_t)(x + (int16_t)(-(int16_t)word16(workspace, (uint16_t)(0xac + next * 4)) * 10));
    y = (int16_t)(y + (int16_t)(-(int16_t)word16(workspace, (uint16_t)(0xae + next * 4)) * 10));
    w2c_wanderMapPoint(r, &x, &y, 0x10, 1);
    workspace[(uint16_t)(tileAt(0, y) + (uint16_t)x)] = 7;
    w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
    put16(workspace, (uint16_t)(0x254 + p * 4), (uint16_t)x);
    put16(workspace, (uint16_t)(0x256 + p * 4), (uint16_t)y);
}

/* 1.02 4d71:0495 (FUN_4d71_0495): once for each count in the workspace word at +0x34, rolls random cells
   (dice(1,112,-1), dice(1,156,-1)) until one is tile type 7, makes it type 6, appends a 14-byte record to the
   list at +0x5dd6 (x, y, 2, 0 in its first four words; the count is the word at +0x611e) and draws the cell on
   the mini-map. The original loops for ever when no type 7 tile exists. */
void w2c_scatterSeedTilesOnLand(W2cRandom *r, uint8_t *workspace, const uint8_t *miniMapOn,
                                const uint8_t *terrain)
{
    (void)r;
    for (int16_t i = 0; i < (int16_t)word16(workspace, 0x34); i++) {
        int16_t x, y;
        do {
            x = W2C_ROLL(r, 1, 0x70, -1);
            y = W2C_ROLL(r, 1, 0x9c, -1);
        } while (workspace[(uint16_t)(tileAt(0, y) + (uint16_t)x)] != 7);
        workspace[(uint16_t)(tileAt(0, y) + (uint16_t)x)] = 6;
        put16(workspace, (uint16_t)(word16(workspace, 0x611e) * 0xe + 0x5dd6), (uint16_t)x);
        put16(workspace, (uint16_t)(word16(workspace, 0x611e) * 0xe + 0x5dd8), (uint16_t)y);
        put16(workspace, (uint16_t)(word16(workspace, 0x611e) * 0xe + 0x5dda), 2);
        put16(workspace, (uint16_t)(word16(workspace, 0x611e) * 0xe + 0x5ddc), 0);
        put16(workspace, 0x611e, (uint16_t)(word16(workspace, 0x611e) + 1));
        w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
    }
}

static int is357(uint8_t tile)
{
    return tile == 5 || tile == 3 || tile == 7;
}

/* 1.02 4e47:03d9 (FUN_4e47_03d9): two passes over the workspace tile-type map (+0x6120, 112 cells a row).
   Pass 1: a type 7 cell with at least 3 type 4 neighbours among its four sides becomes type 4 (the word at
   +0x1f52 counts them) and is drawn. Pass 2, over the inner cells: a type 4 cell with type 4 at two opposite
   corners and type 3, 5 or 7 at the other two gets, by a roll of dice(1,10) below 5 or not, type 4 at one of those
   two corners, which is drawn. The original calls dice with only two arguments, so the third one, the
   adjustment, is whatever the caller's DI held on entry; callerDi stands for it. */
void w2c_fillTerrainFourGaps(W2cRandom *r, int16_t callerDi, uint8_t *workspace, const uint8_t *miniMapOn,
                             const uint8_t *terrain)
{
    (void)r;
    int16_t x, y;
    for (x = 0; x < 0x70; x++) {
        for (y = 0; y < 0x9c; y++) {
            int16_t fours;
            if (workspace[tileAt(x, y)] != 7)
                continue;
            fours = workspace[tileAt(x, (int16_t)(y + 1))] == 4;
            fours = (int16_t)(fours + (workspace[tileAt(x, (int16_t)(y - 1))] == 4));
            fours = (int16_t)(fours + (workspace[tileAt((int16_t)(x + 1), y)] == 4));
            fours = (int16_t)(fours + (workspace[tileAt((int16_t)(x - 1), y)] == 4));
            if (fours < 3)
                continue;
            workspace[tileAt(x, y)] = 4;
            put16(workspace, 0x1f52, (uint16_t)(word16(workspace, 0x1f52) + 1));
            w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
        }
    }
    for (x = 1; x < 0x6f; x++) {
        for (y = 1; y < 0x9b; y++) {
            int16_t xm = (int16_t)(x - 1), xp = (int16_t)(x + 1), ym = (int16_t)(y - 1), yp = (int16_t)(y + 1);
            if (workspace[tileAt(x, y)] != 4)
                continue;
            if (workspace[tileAt(xp, yp)] == 4 && workspace[tileAt(xm, ym)] == 4 &&
                is357(workspace[tileAt(xp, ym)]) && is357(workspace[tileAt(xm, yp)])) {
                if (W2C_ROLL(r, 1, 10, callerDi) < 5) {
                    workspace[tileAt(xp, ym)] = 4;
                    w2c_drawMiniMapCell(xp, ym, miniMapOn, terrain, workspace);
                } else {
                    workspace[tileAt(xm, yp)] = 4;
                    w2c_drawMiniMapCell(xm, yp, miniMapOn, terrain, workspace);
                }
            } else if (workspace[tileAt(xm, yp)] == 4 && workspace[tileAt(xp, ym)] == 4 &&
                       is357(workspace[tileAt(xm, ym)]) && is357(workspace[tileAt(xp, yp)])) {
                if (W2C_ROLL(r, 1, 10, callerDi) < 5) {
                    workspace[tileAt(xm, ym)] = 4;
                    w2c_drawMiniMapCell(xm, ym, miniMapOn, terrain, workspace);
                } else {
                    workspace[tileAt(xp, yp)] = 4;
                    w2c_drawMiniMapCell(xp, yp, miniMapOn, terrain, workspace);
                }
            }
        }
    }
}

/* 1.02 57ea:1bab (FUN_57ea_1bab): when the army (22-byte record at 2e1d:0x8880) is within distance 3 of (x, y)
   (the distance is 2 when the word at ds:0x5dfc is 2, otherwise map_distance from the army's position), and,
   if the army's flag word (+0xc) has 0x1000, (x, y) is in a port city (1555:109d), scans the 3x3 cells around
   (x, y) in the 112x156 map flag bytes; each one with flag bit 0x20 sets *state to 1 and the outputs to (x, y). */
void w2c_markTargetNearFlaggedTile(int16_t army, int16_t x, int16_t y, int16_t *state, int16_t *outX,
                                   int16_t *outY, const uint8_t *armies, const uint8_t *flags,
                                   const uint8_t *distanceMode)
{
    const uint8_t *a = armies + (uint16_t)(army * 0x16);
    int16_t armyX = (int16_t)word16(a, 0), armyY = (int16_t)word16(a, 2), distance, tx, ty;
    int portOnly;
    if ((int16_t)word16(distanceMode, 0) == 2)
        distance = 2;
    else
        distance = w2c_mapDistance(armyX, armyY, x, y);
    portOnly = (word16(a, 0xc) & 0x1000) != 0;
    if (distance >= 4)
        return;
    if (portOnly && W2C_CALL(w2c_inPortCityBlocks)(x, y) == 0)
        return;
    for (tx = (int16_t)(x - 1); (int16_t)(x + 1) >= tx; tx++) {
        for (ty = (int16_t)(y - 1); (int16_t)(y + 1) >= ty; ty++) {
            if (tx >= 0 && ty >= 0 && tx < 0x70 && ty < 0x9c && ((flags[(uint16_t)(ty * 0x70 + tx)] >> 5) & 1) != 0) {
                *state = 1;
                *outX = x;
                *outY = y;
            }
        }
    }
}

/* Scores a destination at distance d the way ai_send_hero_party does: nearer than `near` gets bonus + near,
   otherwise within `far` gets base + far, minus d; the best score so far is kept in *best. Returns 1 when it
   replaced it. The bonus differs for a city (200, then 50) and for a site (100, then 0). */
static int betterTarget(int16_t d, int16_t nearBonus, int16_t farBonus, int16_t *best)
{
    int16_t near = 0xf, far = 0x28, score;
    if (d < near && (int16_t)(near + nearBonus - d) > *best) {
        score = (int16_t)(near + nearBonus);
    } else if (d < far && (int16_t)(far + farBonus - d) > *best) {
        score = (int16_t)(far + farBonus);
    } else {
        return 0;
    }
    *best = (int16_t)(score - d);
    return 1;
}

/* 1.02 5ad0:11a6 (ai_send_hero_party): the computer picks a hero (army type 0x1c) and a companion (a type whose
   byte at ds:0x45c4 + 6 * type is set) among the 8 army numbers of `party`. No hero: returns 0; a hero but no
   companion: returns 1. Otherwise the party list becomes (hero, companion, -1 ...) and both armies lose the low
   nibble of +0xe and all but bit 0 of +0xf. Then every city (31-byte records from 3c04:0x811, count at 0x80f),
   scanned from the last, that has no other own type-0x1c army with +0xe low nibble 3 and +0xf >> 1 equal to its
   number, is visible near an army (623c:16ae), has terrain class 0xb, record byte +0x18 (0x829) not 1 and bit 6 of the tile's
   second byte clear, is scored against the hero by map distance; likewise the 65-byte sites from 3c04:0x157b
   (count at 0x157b, owner byte +0x17, distance cut by 80 when the scenario byte +0x56+n is 7). A city target
   issues order 3 and marches the stack to the point the leader (far pointer ds:0x5e62) holds at +0x12/+0x14, then
   returns the ruin visit's answer; with none, a site farther than 2 gets order 1 and the march and 0 is returned. */
int16_t w2c_aiSendHeroParty(int16_t *party, uint8_t *armies, const uint8_t *tiles, const uint8_t *currentSide,
                            const uint8_t *capableTypes, const uint8_t *classTable, const uint8_t *cityBlock,
                            const uint8_t *armyCount, const uint8_t *sites, const uint8_t *scenario,
                            uint8_t **leader)
{
    int16_t bestScore = -1, bestSite = -1, bestCity = -1, hero = -1, companion = -1, i, n;
    int16_t heroX, heroY;
    uint8_t *army;
#define ARMY(a) (armies + (uint16_t)((a) * 0x16))
    for (i = 0; i < 8; i++) {
        if (hero == -1 && (int8_t)ARMY(party[i])[4] == 0x1c)
            hero = party[i];
        if (companion == -1 && capableTypes[(uint16_t)((int8_t)ARMY(party[i])[4] * 6)] != 0)
            companion = party[i];
    }
    if (hero == -1)
        return 0;
    if (companion == -1)
        return 1;
    army = ARMY(hero);
    heroX = (int16_t)word16(army, 0);
    heroY = (int16_t)word16(army, 2);
    for (i = 0; i < 8; i++)
        party[i] = -1;
    party[0] = hero;
    party[1] = companion;
    ARMY(companion)[0xe] &= 0xf0;
    army[0xe] &= 0xf0;
    ARMY(companion)[0xf] &= 1;
    army[0xf] &= 1;
    for (n = (int16_t)word16(cityBlock, 0); n != 0;) {
        const uint8_t *city;
        int16_t cityX, cityY, found = 0, a;
        n = (int16_t)(n - 1);
        city = cityBlock + (uint16_t)(n * 0x1f);
        cityX = (int16_t)word16(city, 2);
        cityY = (int16_t)word16(city, 4);
        for (a = (int16_t)word16(armyCount, 0); a != 0;) {
            const uint8_t *o;
            a = (int16_t)(a - 1);
            o = ARMY(a);
            if (o[5] == currentSide[0] && hero != a && o[4] == 0x1c && (o[0xe] & 0xf) == 3 &&
                (uint16_t)(o[0xf] >> 1) == (uint16_t)n) {
                found = 1;
                break;
            }
        }
        if (found || W2C_CALL(w2c_visibleNearArmyBlocks)(cityX, cityY) == 0)
            continue;
        if (classTable[tiles[(uint16_t)(cityY * 0xe0 + cityX * 2)]] != 0xb ||
            city[0x1a] == 1 || (tiles[(uint16_t)(cityY * 0xe0 + cityX * 2 + 1)] & 0x40) != 0)
            continue;
        if (betterTarget(w2c_mapDistance(heroX, heroY, cityX, cityY), 200, 50, &bestScore))
            bestCity = n;
    }
    for (n = (int16_t)word16(sites, 0); n != 0;) {
        const uint8_t *site;
        int16_t siteX, siteY, d;
        n = (int16_t)(n - 1);
        site = sites + (uint16_t)(n * 0x41);
        if (site[0x17] != currentSide[0])
            continue;
        siteX = (int16_t)word16(site, 2);
        siteY = (int16_t)word16(site, 4);
        d = w2c_mapDistance(heroX, heroY, siteX, siteY);
        if (scenario[(uint16_t)(n + 0x56)] == 7)
            d = (int16_t)(d - 0x50);
        if (betterTarget(d, 100, 0, &bestScore))
            bestSite = n;
    }
    if (bestCity != -1) {
        W2C_CALL(w2c_issueCityOrderBlocks)(party, 3, bestCity, 0x100);
        W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)word16(*leader, 0x12), (int16_t)word16(*leader, 0x14), 0);
        return W2C_CALL(w2c_visitRuinAfterMarchBlocks)(hero, bestCity);
    }
    if (bestSite != -1) {
        const uint8_t *site = sites + (uint16_t)(bestSite * 0x41);
        if (w2c_mapDistance(heroX, heroY, (int16_t)word16(site, 2), (int16_t)word16(site, 4)) > 2) {
            W2C_CALL(w2c_issueCityOrderBlocks)(party, 1, bestSite, 0);
            W2C_CALL(w2c_marchComputerStackBlocks)((int16_t)word16(*leader, 0x12), (int16_t)word16(*leader, 0x14), 0);
        }
    }
    return 0;
#undef ARMY
}
