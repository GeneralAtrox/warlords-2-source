#include "pilot_a.h"
#include "pilot_ab2.h"
#include "pilot_z.h"

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 6536:0000 (site_search): what the selected army (far pointer ds:0x5e62, with strength byte +7 above 0) does at
   the site on its square. The square (x word +0, y word +2) is noted at ds:0x412a / 0x4128; its tile (first byte at
   y*0xe0 + x*2, class table 3c04:0x710) must be class 0xb with a site there (siteAt), else class 7. With no hero
   (ds:0x5e5e null) only a temple (site type +0x18 == 1) acts, by blessing the armies (temple_bless 6536:08a1). With a
   hero, a square already searched (tile byte +1 bit 0x40) does nothing; a sage (type 3) gives the hero 3
   experience, is logged (6d51:1244, event 0x65) and visited (sage_visit for a human turn, ai_sage_visit otherwise),
   then the square is marked; a temple is blessed (a human turn runs auto_ui_temple instead); any other site is a
   ruin and is searched (ruin_search 6536:01ab, an original callee, as is temple_bless). */
void w2c_selectedTempleBlock(uint8_t *leader, uint8_t *hero, uint8_t *lastX, uint8_t *lastY, uint8_t *tiles,
                             const uint8_t *classes, const uint8_t *siteBlock, const uint8_t *names,
                             const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride)
{
    int16_t x, y, kind, index = -1;
    uint8_t *site = NULL;
    uint16_t tile;
    if (leader == NULL || (int8_t)leader[7] <= 0)
        return;
    x = (int16_t)rd(leader, 0);
    y = (int16_t)rd(leader, 2);
    wr(lastX, 0, (uint16_t)x);
    wr(lastY, 0, (uint16_t)y);
    tile = (uint16_t)(y * 0xe0 + x * 2);
    kind = (int8_t)classes[tiles[tile]];
    if (kind == 0xb) {
        index = w2c_siteAtBlock(x, y, siteBlock);
        if (index < 0)
            kind = 7;
        else
            site = (uint8_t *)siteBlock + 2 + (uint16_t)(index * 0x1f);
    }
    if (hero == NULL) {
        if (kind == 0xb && site[0x18] == 1)
            W2C_CALL(w2c_blessTempleBlocksab2)(index);
        return;
    }
    if (kind != 0xb || (tiles[(uint16_t)(tile + 1)] >> 6 & 1) != 0)
        return;
    if (site[0x18] == 3) {
        W2C_CALL(w2c_addHeroExperienceBlocksab2)(hero, 3);
        W2C_CALL(w2c_logEventBlocksab2)((int16_t)rd(side, 0), 6, 0x65, 0, names + (uint16_t)((int16_t)(int8_t)hero[0xa] * 0x14));
        if (w2c_isComputerTurn(side, sideTypes, humanOverride) == 0)
            W2C_CALL(w2c_sageVisitBlocksab2)(index);
        else
            W2C_CALL(w2c_aiSageVisitBlocksab2)(index);
        tiles[(uint16_t)(tile + 1)] |= 0x40;
        return;
    }
    if (site[0x18] == 1) {
        if (w2c_isComputerTurn(side, sideTypes, humanOverride) == 0)
            W2C_CALL(w2c_autoUiTempleBlocksab2)();
        else
            W2C_CALL(w2c_blessTempleBlocksab2)(index);
        return;
    }
    W2C_CALL(w2c_ruinSearchBlocksab2)(site, x, y);
}
