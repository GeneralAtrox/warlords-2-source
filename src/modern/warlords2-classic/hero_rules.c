#include "hero_rules.h"

#include <string.h>

#include "in_game_lanes.h"
#include "pilot_a.h"
#include "pilot_ab3.h"
#include "pilot_ab4.h"
#include "pilot_c.h"
#include "pilot_y.h"
#include "pilot_z.h"

#ifndef W2C_COMPARE
#include <fcntl.h>
#include <io.h>
#include <share.h>
#endif

/* WARLORD2.EXE 1.02 hero rules (overlay 7563) and 67cc:04f7, block forms; layouts in hero_rules.h.
   Proven by dos_check (research/check-specs-lane2b.tsv). */

W2C_CALLEE_HOOK(void, w2c_cityCaptureDialogL2b, (const uint8_t *t1, const uint8_t *t2, int16_t side, int16_t city))
W2C_CALLEE_HOOK(void, w2c_drawStrategicMapL2b, (int16_t a, int16_t b, int16_t c, int16_t d))
W2C_CALLEE_HOOK(int16_t, w2c_gameTurnL2b, (void))
W2C_CALLEE_HOOK(uint32_t, w2c_getStringL2b, (int16_t group, int16_t index))
W2C_CALLEE_HOOK(uint32_t, w2c_getFileStringL2b, (int16_t group, int16_t index))
W2C_CALLEE_HOOK(int16_t, w2c_sprintfTextL2b, (uint8_t *dest, uint32_t format))
W2C_CALLEE_HOOK(int16_t, w2c_sprintfCountL2b, (uint8_t *dest, uint32_t format, int16_t count))
W2C_CALLEE_HOOK(int16_t, w2c_sprintfNameL2b, (uint8_t *dest, const uint8_t *format, const uint8_t *name))
W2C_CALLEE_HOOK(int16_t, w2c_sprintfRankL2b, (uint8_t *dest, uint32_t format, int16_t level, int16_t strength,
                                              int16_t gain, int16_t moves, int16_t bonus))
W2C_CALLEE_HOOK(void, w2c_oneLineWaitBoxL2b, (const uint8_t *text))
W2C_CALLEE_HOOK(void, w2c_loadHeroNameL2b, (void))
W2C_CALLEE_HOOK(void, w2c_recruitHeroL2b, (const uint8_t *name, int16_t female))
W2C_CALLEE_HOOK(void, w2c_promoteHeroL2b, (int16_t army, int16_t group, int16_t dialog))
W2C_CALLEE_HOOK(void, w2c_musicCueL2b, (int16_t cue))
W2C_CALLEE_HOOK(void, w2c_saveScreenL2b, (void))
W2C_CALLEE_HOOK(void, w2c_restoreScreenL2b, (void))
W2C_CALLEE_HOOK(void, w2c_openDialogL2b, (int16_t kind))
W2C_CALLEE_HOOK(void, w2c_closeDialogL2b, (void))
W2C_CALLEE_HOOK(void, w2c_textColoursL2b, (int16_t a, int16_t b, int16_t c, int16_t d))
W2C_CALLEE_HOOK(void, w2c_drawStringL2b, (int16_t x, int16_t y, uint32_t text))
W2C_CALLEE_HOOK(void, w2c_drawTextL2b, (int16_t x, int16_t y, const uint8_t *text))
W2C_CALLEE_HOOK(void, w2c_waitForKeyL2b, (void))
W2C_CALLEE_HOOK(int16_t, w2c_openFileL2b, (const uint8_t *path, int16_t mode))
W2C_CALLEE_HOOK(int32_t, w2c_fileLengthL2b, (int16_t fd))
W2C_CALLEE_HOOK(int16_t, w2c_readFileL2b, (int16_t fd, uint8_t *buffer, int16_t count))
W2C_CALLEE_HOOK(int16_t, w2c_closeFileL2b, (int16_t fd))

enum { NAMES = 0, ACTIVE = 0x320, FEMALE = 0x370, RANKS = 0x3c0, HERO_TYPE = 0x1c };

/* 67cc:04f7 (msgNotifyCityWon, W3 Fight.cpp:2155): the city at the capture block's (x, y) and the battle's side
   byte go to city_capture_dialog with the block's two titles, +0x14 first. */
void w2c_notifyHumanCityCapturedBlock(const uint8_t *capture, const uint8_t *battleSide, const uint8_t *cities)
{
    int16_t city = w2c_getCityAtBlock(w3SWord(capture, 0x2a), w3SWord(capture, 0x28), cities);
    W2C_CALL(w2c_cityCaptureDialogL2b)(capture + 0x14, capture, (int8_t)battleSide[0], city);
}

/* 7563:0579 (checkHeroLevels, W3 Newlvl.cpp:269): from the last army down, each hero (type 0x1c) of the current
   side with rank 0, 1 or 2 and experience (rank byte >> 2) at least 15, 30 or 60 is promoted with string group
   0x65, 0x66 or 0x67 and dialog 0x10, 0x11 or 0x12. */
void w2c_checkHeroPromotionsBlock(const uint8_t *armyCount, const uint8_t *side, const uint8_t *armies,
                                  const uint8_t *heroes)
{
    int16_t i = w3SWord(armyCount, 0);
    while (i-- != 0) {
        const uint8_t *army = armies + (uint16_t)(i * 22);
        uint8_t rank;
        if (army[4] != HERO_TYPE || (int8_t)army[5] != w3SWord(side, 0))
            continue;
        rank = heroes[(uint16_t)(RANKS + (int8_t)army[0xa])];
        if ((rank & 3) == 0 && rank >> 2 >= 15)
            W2C_CALL(w2c_promoteHeroL2b)(i, 0x65, 0x10);
        else if ((rank & 3) == 1 && rank >> 2 >= 30)
            W2C_CALL(w2c_promoteHeroL2b)(i, 0x66, 0x11);
        else if ((rank & 3) == 2 && rank >> 2 >= 60)
            W2C_CALL(w2c_promoteHeroL2b)(i, 0x67, 0x12);
    }
}

/* 7563:0672 (msgHeroLevel, W3 Newlvl.cpp:316): the hero's rank goes up one (two bits, wrapping), the army gains 1
   strength (add_army_strength, at most 9) and 2 moves (+6). A human side hears cue 7 and sees dialog `dialog`:
   strings base..base+4 of `group` (base 6 for a heroine) around the hero's name, and string base+5 formatted with
   the new rank, strength, the strength gained, moves and 2; it waits for a key with ds:0x166a set. */
void w2c_promoteHeroRankBlock(int16_t army, int16_t group, int16_t dialog, uint8_t *armies, uint8_t *heroes,
                              const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride,
                              uint8_t *busy)
{
    static const int16_t rows[5] = {0x5d, 0xa0, 0xb4, 0xc8, 0xe8};
    uint8_t *rec = armies + (uint16_t)(army * 22), text[40] = {0};
    int16_t gain = (int16_t)-(int8_t)rec[8], hero = (int8_t)rec[0xa], base, level, strength, moves, i;
    uint8_t *rank = heroes + (uint16_t)(RANKS + hero);
    uint32_t format;
    *rank = (uint8_t)((*rank & 0xfc) | (((*rank & 3) + 1) & 3));
    w2c_addArmyStrengthBlock(rec, 1);
    gain = (int16_t)(gain + (int8_t)rec[8]);
    rec[6] = (uint8_t)(rec[6] + 2);
    if (w2c_isComputerTurn(side, sideTypes, humanOverride) != 0)
        return;
    W2C_CALL(w2c_musicCueL2b)(7);
    W2C_CALL(w2c_saveScreenL2b)();
    W2C_CALL(w2c_openDialogL2b)(dialog);
    base = w3Word(heroes, (uint16_t)(FEMALE + 2 * hero)) == 0 ? 0 : 6;
    W2C_CALL(w2c_textColoursL2b)(1, 0xf, 0, 3);
    W2C_CALL(w2c_drawStringL2b)(0x140, rows[0], W2C_CALL(w2c_getStringL2b)(group, base));
    W2C_CALL(w2c_textColoursL2b)(2, 0xf, 0, 3);
    W2C_CALL(w2c_drawTextL2b)(0x140, 0x8c, heroes + (uint16_t)(NAMES + 20 * hero));
    for (i = 1; i < 5; i++)
        W2C_CALL(w2c_drawStringL2b)(0x140, rows[i], W2C_CALL(w2c_getStringL2b)(group, (int16_t)(base + i)));
    level = (int16_t)((*rank & 3) + 1);
    strength = (int8_t)rec[8];
    moves = (int8_t)rec[6];
    format = W2C_CALL(w2c_getStringL2b)(group, (int16_t)(base + 5));
    W2C_CALL(w2c_sprintfRankL2b)(text, format, level, strength, gain, moves, 2);
    W2C_CALL(w2c_drawTextL2b)(0x140, 0xfc, text);
    W2C_CALL(w2c_restoreScreenL2b)();
    w3Put(busy, 0, 1);
    W2C_CALL(w2c_waitForKeyL2b)();
    w3Put(busy, 0, 0);
    W2C_CALL(w2c_closeDialogL2b)();
}

/* 7563:0c67 (getRandomHeroName, W3 Newhero.cpp:595): the file named by FILE.DAT string (0x14, side) and the
   terrain set is read whole into a far block; after the dice(1, 100)th '#' its next byte gives the sex ('0' male)
   and the name runs from two bytes on to the first byte below 0x20 (signed), copied to the offer's name. */
void w2c_loadRandomHeroNameBlock(W2cRandom *r, const uint8_t *side, const uint8_t *terrain, uint8_t *path,
                                 uint8_t *offer)
{
    uint32_t format = W2C_CALL(w2c_getFileStringL2b)(0x14, w3SWord(side, 0));
    int16_t fd, length, roll, found = 0, at, end;
    uint8_t *names;
    W2C_CALL(w2c_sprintfCountL2b)(path, format, w3SWord(terrain, 0));
    fd = W2C_CALL(w2c_openFileL2b)(path, 2);
    length = (int16_t)W2C_CALL(w2c_fileLengthL2b)(fd);
    names = w2c_blockAlloc((uint16_t)length);
    W2C_CALL(w2c_readFileL2b)(fd, names, length);
    W2C_CALL(w2c_closeFileL2b)(fd);
    roll = w2c_dice(r, 1, 100, 0);
    for (at = 0; at < length; at++) {
        if (names[at] == '#' && ++found == roll) {
            at++;
            break;
        }
    }
    w3Put(offer, 0, names[at] != '0');
    at = (int16_t)(at + 2);
    for (end = at; end < length; end++) {
        if ((int8_t)names[end] < 0x20) {
            names[end] = 0;
            memcpy(offer + 2, names + at, strlen((const char *)names + at) + 1); /* strcpy */
            break;
        }
    }
    w2c_blockFree(names);
}

/* 7563:0301 (msgAddHero for a computer side, W3 prod.cpp:95): load a name, then recruit it. */
void w2c_recruitComputerHeroBlock(const uint8_t *offer)
{
    W2C_CALL(w2c_loadHeroNameL2b)();
    W2C_CALL(w2c_recruitHeroL2b)(offer + 2, w3SWord(offer, 0));
}

/* 7563:01fc (openNewhero's allies, W3 Newhero.cpp:60): the strategic map is drawn (834b:0000 with 1, 0, 0, 0),
   the hero's cost (ds:0x1110) is paid from the side's gold and cleared. After turn 1 an ally type is drawn
   (random_magical_type) and dice(1, 100) gives 1 ally below 70, 2 below 95, else 3; a human side sees string
   (0x60, 0) or (0x60, 1) with the count in a wait box. Each ally is made at the hero's tile and its tile marked. */
void w2c_announceHeroAlliesJoinedBlock(const W2cHeroBlocks *b)
{
    int16_t side = w3SWord(b->side, 0), type, roll, count, i;
    uint16_t gold = (uint16_t)(side * 0x14);
    uint8_t text[50] = {0};
    W2C_CALL(w2c_drawStrategicMapL2b)(1, 0, 0, 0);
    w3Put(b->sides, gold, (int16_t)(w3SWord(b->sides, gold) - w3SWord(b->cost, 0)));
    w3Put(b->cost, 0, 0);
    if (W2C_CALL(w2c_gameTurnL2b)() == 1)
        return;
    type = (int16_t)w2c_randomMagicalType(b->random, b->magicTable);
    roll = w2c_dice(b->random, 1, 100, 0);
    count = roll < 70 ? 1 : roll < 95 ? 2 : 3;
    if (w2c_isComputerTurn(b->side, b->sideTypes, b->humanOverride) == 0) {
        if (count == 1)
            W2C_CALL(w2c_sprintfTextL2b)(text, W2C_CALL(w2c_getStringL2b)(0x60, 0));
        else
            W2C_CALL(w2c_sprintfCountL2b)(text, W2C_CALL(w2c_getStringL2b)(0x60, 1), count);
        W2C_CALL(w2c_oneLineWaitBoxL2b)(text);
    }
    for (i = 0; i < count; i++) {
        uint8_t *ally = w2c_createAllyArmyBlock(type, w3SWord(b->offer, 0x1a), w3SWord(b->offer, 0x18), b->side,
                                                b->tiles, b->armies, b->armyCount, b->scratch);
        /* Null after ten failed tries: the original then marks the tile named by 0000:0000; not reproduced. */
        if (ally != NULL)
            w2c_markArmyTileBlock(ally, b->tiles);
    }
}

/* 7563:031b (msgAddHero, W3 prod.cpp:95): the first free hero slot (active word 0; slot 40 when all are taken)
   gets the name (sprintf with ds:0x115a), active 1, the sex and rank 0. An army record (allocate) at a free tile of
   the offer's city (city_free_tile, nearby) becomes the hero: type 0x1c, moves 14/14, strength 5, home city, slot;
   the tile takes the side, the offer keeps the tile and the army's far pointer. On turn 1 the side's standard is
   given to it (item +0x16 = 3, +0x17 = its index); later turns run hero_brings_allies. History records the hero. */
void w2c_recruitHeroBlock(const uint8_t *name, int16_t female, const W2cHeroBlocks *b)
{
    int16_t city = w3SWord(b->offer, 0x1c), slot = 0, x = 0, y = 0, side, i;
    uint8_t *army, *tile;
    while (slot < 40 && w3Word(b->heroes, (uint16_t)(ACTIVE + 2 * slot)) != 0)
        slot++;
    W2C_CALL(w2c_sprintfNameL2b)(b->heroes + (uint16_t)(NAMES + 20 * slot), b->nameFormat, name);
    w3Put(b->heroes, (uint16_t)(ACTIVE + 2 * slot), 1);
    w3Put(b->heroes, (uint16_t)(FEMALE + 2 * slot), female);
    b->heroes[RANKS + slot] = 0; /* and 0xfc, then and 3 */
    (void)w2c_cityFreeTileBlock(b->random, city, 1, &x, &y, b->cities, b->deltas, b->tiles, b->armies,
                                b->armyCount, b->list);
    army = w2c_allocateArmyBlock(b->armies, b->armyCount, b->side);
    w3Put(b->offer, 0x1a, x);
    w3Put(b->offer, 0x18, y);
    /* Null only with all 1000 records in use: the original then writes the record at 0000:0000; not reproduced. */
    if (army != NULL) {
        w3Put(army, 0, x);
        w3Put(army, 2, y);
        army[4] = HERO_TYPE;
        army[6] = army[7] = 0xe;
        army[8] = 5;
        army[9] = (uint8_t)city;
        army[0xa] = (uint8_t)slot;
        army[0xb] = 0;
    }
    side = w3SWord(b->side, 0);
    tile = b->tiles + (uint16_t)(y * 0xe0 + x * 2 + 1);
    *tile = (uint8_t)((*tile & 0xf0) | (side & 0xf));
    w3Put(b->offer, 0x1e, army != NULL ? (int16_t)(0x8880 + (army - b->armies)) : 0);
    w3Put(b->offer, 0x20, army != NULL ? (int16_t)b->armySegment : 0);
    if (army != NULL)
        w2c_markArmyTileBlock(army, b->tiles);
    if (W2C_CALL(w2c_gameTurnL2b)() < 2) {
        side = w3SWord(b->side, 0);
        b->items[(uint16_t)(side * 0x1d + 0x16)] = 3;
        i = w3SWord(b->armyCount, 0);
        while (i-- != 0 && b->armies + (uint16_t)(i * 22) != army)
            ;
        w3Put(b->items, (uint16_t)(side * 0x1d + 0x17), i);
    } else {
        w2c_announceHeroAlliesJoinedBlock(b);
    }
    w2c_recordBattleHistoryBlock(w3SWord(b->side, 0), 0, w3SWord(b->offer, 0x1c), 0, name, b->history);
}

#ifdef W2C_COMPARE
static void fill(W2cHeroBlocks *b, W2cRandom *r, uint8_t *offer, uint8_t *cost, uint8_t *heroes, uint8_t *sides,
                 uint8_t *items, uint8_t *history, uint8_t *armies, uint8_t *armyCount, uint8_t *tiles, uint8_t *list,
                 uint8_t *scratch)
{
    memset(b, 0, sizeof(*b));
    b->random = r;
    b->offer = offer;
    b->cost = cost;
    b->heroes = heroes;
    b->sides = sides;
    b->items = items;
    b->history = history;
    b->armies = armies;
    b->armyCount = armyCount;
    b->tiles = tiles;
    b->list = list;
    b->scratch = scratch;
    b->armySegment = 0x1e1d;
}

void w2c_announceHeroAlliesJoinedBlockFlat(W2cRandom *r, uint8_t *offer, uint8_t *cost, uint8_t *heroes, uint8_t *sides,
                                           uint8_t *items, uint8_t *history, uint8_t *armies, uint8_t *armyCount,
                                           uint8_t *tiles, uint8_t *list, uint8_t *scratch, const uint8_t *side,
                                           const uint8_t *sideTypes, const uint8_t *humanOverride,
                                           const uint8_t *magicTable, const uint8_t *cities,
                                           const uint8_t *nameFormat)
{
    W2cHeroBlocks b;
    fill(&b, r, offer, cost, heroes, sides, items, history, armies, armyCount, tiles, list, scratch);
    b.side = side;
    b.sideTypes = sideTypes;
    b.humanOverride = humanOverride;
    b.magicTable = magicTable;
    b.cities = cities;
    b.nameFormat = nameFormat;
    w2c_announceHeroAlliesJoinedBlock(&b);
}

void w2c_recruitHeroBlockFlat(const uint8_t *name, int16_t female, W2cRandom *r, uint8_t *offer, uint8_t *cost,
                              uint8_t *heroes, uint8_t *sides, uint8_t *items, uint8_t *history, uint8_t *armies,
                              uint8_t *armyCount, uint8_t *tiles, uint8_t *list, uint8_t *scratch,
                              const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride,
                              const uint8_t *magicTable, const uint8_t *cities, const uint8_t *nameFormat)
{
    W2cHeroBlocks b;
    fill(&b, r, offer, cost, heroes, sides, items, history, armies, armyCount, tiles, list, scratch);
    b.side = side;
    b.sideTypes = sideTypes;
    b.humanOverride = humanOverride;
    b.magicTable = magicTable;
    b.cities = cities;
    b.nameFormat = nameFormat;
    w2c_recruitHeroBlock(name, female, &b);
}
#else
/* Game builds: the callees that have a live or lane counterpart. */
void w2c_cityCaptureDialogL2b(const uint8_t *t1, const uint8_t *t2, int16_t side, int16_t city)
{
    w2c_openCityCaptureDialog((const char *)t1, (const char *)t2, side, city);
}

void w2c_oneLineWaitBoxL2b(const uint8_t *text)
{
    w2c_showOneLineWaitBox((const char *)text);
}

void w2c_musicCueL2b(int16_t cue)
{
    w2c_playMusicCue(cue);
}

void w2c_loadHeroNameL2b(void)
{
    w2c_loadRandomHeroName();
}

void w2c_recruitHeroL2b(const uint8_t *name, int16_t female)
{
    w2c_recruitHero((const char *)name, female);
}

static W2cHeroBlocks live; /* bound by w2c_heroBindLive */
static const uint8_t *liveTerrain;
static uint8_t *livePath, *liveBusy;

void w2c_heroBindLive(const W2cHeroBlocks *blocks, const uint8_t *terrain, uint8_t *path, uint8_t *busy)
{
    liveTerrain = terrain;
    livePath = path;
    liveBusy = busy;
    live = *blocks;
}

void w2c_promoteHeroL2b(int16_t army, int16_t group, int16_t dialog)
{
    if (live.armies != NULL)
        w2c_promoteHeroRankBlock(army, group, dialog, live.armies, live.heroes, live.side, live.sideTypes,
                                 live.humanOverride, liveBusy);
}

/* 170b: the C library's file calls. The hero name file is only read, so it opens read-only in binary mode. */
int16_t w2c_openFileL2b(const uint8_t *path, int16_t mode)
{
    int fd = -1;
    (void)mode;
    return _sopen_s(&fd, (const char *)path, _O_RDONLY | _O_BINARY, _SH_DENYNO, 0) == 0 ? (int16_t)fd : -1;
}

int32_t w2c_fileLengthL2b(int16_t fd)
{
    return (int32_t)_filelength(fd);
}

int16_t w2c_readFileL2b(int16_t fd, uint8_t *buffer, int16_t count)
{
    return (int16_t)_read(fd, buffer, (unsigned)(uint16_t)count);
}

int16_t w2c_closeFileL2b(int16_t fd)
{
    return (int16_t)_close(fd);
}

#ifdef W2C_LANE2_IMPL
void w2c_loadRandomHeroName(void)
{
    if (live.offer != NULL)
        w2c_loadRandomHeroNameBlock(live.random, live.side, liveTerrain, livePath, live.offer);
}

void w2c_recruitHero(const char *name, int16_t female)
{
    if (live.offer != NULL)
        w2c_recruitHeroBlock((const uint8_t *)name, female, &live);
}

/* pilot_ab7c.c's hooks: 7563:0301 and 7563:0579 are the block forms above. */
void w2c_heroOfferShowBlocksab7(void)
{
    if (live.offer != NULL)
        w2c_recruitComputerHeroBlock(live.offer);
}

void w2c_heroCheckPromotionsBlocksab7(void)
{
    if (live.armies != NULL)
        w2c_checkHeroPromotionsBlock(live.armyCount, live.side, live.armies, live.heroes);
}
#endif
#endif
