#include "pilot_a.h"
#include "pilot_ab2.h"
#include "pilot_c.h"
#include "pilot_y.h"
#include "pilot_z.h"

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* The ruin search's shared state: the hero (its 22-byte army record, behind the far pointer at ds:0x5e5e), the ruin
   (site record, tile x, y), the current side word and the blocks the branches write to. */
typedef struct {
    W2cRandom *r;
    uint8_t *site, *hero, *tiles, *items, *sides, *message;
    const uint8_t *side, *heroName;
    int16_t x, y, human;
} Ruin;

static void markRuinTile(const Ruin *s) { s->tiles[(uint16_t)(s->y * 0xe0 + s->x * 2 + 1)] |= 0x40; }

/* Logs the event (6d51:1244) for the current side with the hero's player name. */
static void logRuin(const Ruin *s, int16_t kind, int16_t what)
{
    W2C_CALL(w2c_logEventBlocksab2)((int16_t)rd(s->side, 0), kind, what, 0, s->heroName);
}

/* Site type 2: a hero offers to join. Item record (site byte +0x19, 0x1d bytes, state byte +0x14 = block +0x1f) gets
   state 3 with the hero's army index (computer) or state 1 at this tile (human, after the message). */
static void allyBranch(const Ruin *s, const uint8_t *armyCount, const uint8_t *heroSlot)
{
    uint8_t *item = s->items + (uint16_t)((int8_t)s->site[0x19] * 0x1d);
    if (s->human) {
        W2C_CALL(w2c_sprintfNamesBlocksab2)(s->message, W2C_CALL(w2c_getStringBlocksab2)(0x34, 0), s->heroName,
                                            item + 9);
        W2C_CALL(w2c_ruinMessageBlocksab2)(s->message);
        W2C_CALL(w2c_ruinContinueBlocksab2)(1);
        item[0x1f] = 1;
        wr(item, 0x20, 0);
        wr(item, 0x22, (uint16_t)s->x);
        wr(item, 0x24, (uint16_t)s->y);
    } else {
        item[0x1f] = 3;
        wr(item, 0x20, (uint16_t)w2c_armyIndexFromFarPointer(armyCount, rd(heroSlot, 0), rd(heroSlot, 2),
                                                             rd(heroSlot, 2)));
        wr(item, 0x22, 0);
        wr(item, 0x24, 0);
    }
    logRuin(s, 6, (int8_t)s->site[0x19]);
    markRuinTile(s);
    s->site[0x18] = 0;
}

/* Site type 4: gold, 3d500+500 or (site word +0x1b set) 3d1000+1000 added to the side's gold word. */
static void goldBranch(const Ruin *s)
{
    int16_t gold = s->site[0x1b] | s->site[0x1c] ? W2C_ROLL(s->r, 3, 1000, 1000) : W2C_ROLL(s->r, 3, 500, 500);
    uint16_t at = (uint16_t)(rd(s->side, 0) * 0x14);
    markRuinTile(s);
    wr(s->sides, at, (uint16_t)(rd(s->sides, at) + (uint16_t)gold));
    if (s->human) {
        W2C_CALL(w2c_sprintfGoldBlocksab2)(s->message, W2C_CALL(w2c_getStringBlocksab2)(0x35, 0), s->heroName, gold);
        W2C_CALL(w2c_ruinMessageBlocksab2)(s->message);
        W2C_CALL(w2c_ruinContinueBlocksab2)(0);
    }
    logRuin(s, 6, 0x66);
}

/* Site type 5: allied armies, 1d2 (+2 when site word +0x1b is set) of the site's army type appear at the ruin
   (createAllyArmy, then markArmyTile) after a message naming the type (7087:14f4) and the hero. */
static void armiesBranch(const Ruin *s, uint8_t *armies, uint8_t *armyCount, uint8_t *scratch)
{
    int16_t count, type = (int8_t)s->site[0x1a], i;
    uint32_t name;
    markRuinTile(s);
    count = W2C_ROLL(s->r, 1, 2, 0);
    if (s->site[0x1b] | s->site[0x1c])
        count = (int16_t)(count + 2);
    name = W2C_CALL(w2c_typeNameBlocksab2)(type);
    if (count > 1)
        W2C_CALL(w2c_sprintfArmiesManyBlocksab2)(s->message, W2C_CALL(w2c_getStringBlocksab2)(0x36, 1), count, name,
                                                  s->heroName);
    else
        W2C_CALL(w2c_sprintfArmiesOneBlocksab2)(s->message, W2C_CALL(w2c_getStringBlocksab2)(0x36, 0), name,
                                                 s->heroName);
    if (s->human) {
        W2C_CALL(w2c_ruinMessageBlocksab2)(s->message);
        W2C_CALL(w2c_ruinContinueBlocksab2)(0);
    }
    markRuinTile(s);
    for (i = 0; i < count; i++) {
        uint8_t *army = w2c_createAllyArmyBlock(type, s->x, s->y, s->side, s->tiles, armies, armyCount, scratch);
        if (army != NULL)
            w2c_markArmyTileBlock(army, s->tiles);
    }
    logRuin(s, 6, 0x64);
}

/* 1.02 6536:01ab (ruin_search): the hero (far pointer slot ds:0x5e5e) searches the ruin `site` at tile (x, y). A
   human turn (not isComputerTurn) shows each step; every step's state changes are the same for the computer. The hero
   gains 3 experience. A site that is not type 5 with a guardian (byte +0x1a) is fought (guardianKillsHero): the hero's
   death logs it, counts the loss and his items in the side's statistics (3c04:0x1167 and 0x116b, 0x5a bytes a side),
   drops his items, releases his army, clears the slot and refreshes the map owners, ending the search; surviving
   clears the guardian. Then by site type (byte +0x18): 2 a hero joins, 4 gold, 5 allied armies; other types end. */
void w2c_searchRuinBlock(W2cRandom *r, uint8_t *site, int16_t x, int16_t y, uint8_t *heroSlot, const uint8_t *side,
                         const uint8_t *sideTypes, const uint8_t *humanOverride, const uint8_t *siteBlock,
                         uint8_t *tiles, uint8_t *items, const uint8_t *names, const uint8_t *monsterNames,
                         uint8_t *sides, uint8_t *stats, uint8_t *itemCount, uint8_t *itemIds, uint8_t *message,
                         uint8_t *armies, uint8_t *armyCount, const uint8_t *strengthTable, uint8_t *scratch)
{
    Ruin s;
    int16_t siteIndex;
    s.r = r; s.site = site; s.x = x; s.y = y; s.side = side; s.tiles = tiles; s.items = items; s.sides = sides;
    s.message = message;
    s.human = w2c_isComputerTurn(side, sideTypes, humanOverride) == 0;
    s.hero = armies + (uint16_t)(rd(heroSlot, 0) - 0x8880);
    s.heroName = names + (uint16_t)((int16_t)(int8_t)s.hero[0xa] * 0x14);
    siteIndex = w2c_siteAtBlock(x, y, siteBlock);
    W2C_CALL(w2c_prepareRuinSearchBlocksab2)();
    if (s.human) {
        W2C_CALL(w2c_hideCursorBlocksab2)();
        W2C_CALL(w2c_centerMapBlocksab2)((int16_t)rd(s.hero, 0), (int16_t)rd(s.hero, 2), 0);
        W2C_CALL(w2c_ruinIntroBlocksab2)(siteIndex);
        W2C_CALL(w2c_soundDramaticBlocksab2)(0);
        W2C_CALL(w2c_showCursorBlocksab2)();
    }
    W2C_CALL(w2c_addHeroExperienceBlocksab2)(s.hero, 3);
    if (site[0x18] != 5) {
        if (site[0x1a] == 0) {
            if (s.human) {
                W2C_CALL(w2c_ruinTextBlocksab2)(W2C_CALL(w2c_getStringBlocksab2)(0x32, 0));
                W2C_CALL(w2c_ruinPauseBlocksab2)(0, 0);
            }
        } else {
            uint16_t at = (uint16_t)(rd(side, 0) * 0x5a);
            if (s.human) {
                W2C_CALL(w2c_sprintfNamesBlocksab2)(message, W2C_CALL(w2c_getStringBlocksab2)(0x33, 0), s.heroName,
                                                    monsterNames + (uint16_t)((int8_t)site[0x1a] * 0x10));
                W2C_CALL(w2c_ruinMessageBlocksab2)(message);
                W2C_CALL(w2c_ruinPauseBlocksab2)(0, 0);
                W2C_CALL(w2c_soundDramaticBlocksab2)(1);
            }
            if (w2c_guardianKillsHeroBlock(r, site, s.hero, itemCount, itemIds, items, armyCount, armies,
                                           strengthTable)) {
                int16_t i;
                logRuin(&s, 1, (int16_t)0xfffe);
                wr(stats, at, (uint16_t)(rd(stats, at) + 1));
                W2C_CALL(w2c_listCarriedItemsBlocks)(2, 0, 0, s.hero);
                for (i = 0; i < (int16_t)rd(itemCount, 0); i++)
                    if ((int16_t)rd(itemIds, (uint16_t)(i * 2)) < 8)
                        wr(stats, (uint16_t)(at + 4), (uint16_t)(rd(stats, (uint16_t)(at + 4)) + 1));
                W2C_CALL(w2c_dropHeroItemsBlocksab2)(s.hero, (int16_t)rd(s.hero, 0), (int16_t)rd(s.hero, 2));
                w2c_releaseArmyBlock(s.hero);
                wr(heroSlot, 0, 0);
                wr(heroSlot, 2, 0);
                W2C_CALL(w2c_refreshMapOwnersBlocksab2)();
                if (s.human) {
                    W2C_CALL(w2c_ruinTextBlocksab2)(W2C_CALL(w2c_getStringBlocksab2)(0x33, 1));
                    W2C_CALL(w2c_ruinContinueBlocksab2)(0);
                }
                return;
            }
            if (s.human) {
                W2C_CALL(w2c_ruinTextBlocksab2)(W2C_CALL(w2c_getStringBlocksab2)(0x33, 2));
                W2C_CALL(w2c_ruinPauseBlocksab2)(0, 0);
            }
            site[0x1a] = 0;
        }
    }
    switch ((int8_t)site[0x18]) {
    case 2: allyBranch(&s, armyCount, heroSlot); break;
    case 4: goldBranch(&s); break;
    case 5: armiesBranch(&s, armies, armyCount, scratch); break;
    default: break;
    }
}
