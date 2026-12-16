#ifndef WARLORDS2_CLASSIC_HERO_RULES_H
#define WARLORDS2_CLASSIC_HERO_RULES_H
#include <stdint.h>

#include "block_hooks.h"
#include "random.h"

/* Lane 2 worker b: hero recruitment and promotion (WARLORD2.EXE 1.02 overlay 7563) and the captured-city notice
   (67cc:04f7). Block forms: each global is a pointer to a block with the original byte layout.
     scenario segment 3c04: side 0x110, terrain set 0x161, side types 0xd0, army count 0x181, sides 0x185 (20 bytes,
       gold +0), hero names 0x223 (40 x 20), hero active words 0x543, female words 0x593, rank bytes 0x5e3 (bits 0-1
       rank, 2-7 experience), items 0xce9 (29 bytes; the standard of a side at its own index), cities 0x157d,
       history 0x13e3.
     armies 2e1d:0x8880 (1000 x 22 bytes: x, y, type +4, side +5, moves +6/+7, strength +8, home +9, hero +0xa),
       map words 2e1d:0.
     heroes: the block 3c04:0x223..0x60b (names +0, active +0x320, female +0x370, ranks +0x3c0, and the byte after).
     data segment: offer ds:0x44d0 (0x22 bytes: female word +0, name +2 (20), y +0x18, x +0x1a, city +0x1c, far
       pointer of the hero's army +0x1e), hero cost ds:0x1110, dialog busy flag ds:0x166a, path ds:0x5c88,
       name format ds:0x115a, capture block ds:0x4134 (0x2c bytes: titles +0 and +0x14, y +0x28, x +0x2a).
   Callees with no block form run as the original in dos_check (W2C_CALLEE, names ending L2b). */

/* 67cc:04f7: the human side's notice that a city was taken (city_capture_dialog with the battle's side byte). */
void w2c_notifyHumanCityCapturedBlock(const uint8_t *capture, const uint8_t *battleSide, const uint8_t *cities);
/* 7563:0579: promotes every hero of the current side whose experience reached its rank's bar. */
void w2c_checkHeroPromotionsBlock(const uint8_t *armyCount, const uint8_t *side, const uint8_t *armies,
                                  const uint8_t *heroes);
/* 7563:0672: raises the hero in army record `army` one rank (+1 strength, +2 moves); a human side sees the rank's
   dialog (strings of `group`, dialog `dialog`). */
void w2c_promoteHeroRankBlock(int16_t army, int16_t group, int16_t dialog, uint8_t *armies, uint8_t *heroes,
                              const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride,
                              uint8_t *busy);
/* 7563:0c67: a random name and sex from TERRAIN<n>\HERONAM<side>.DAT into the offer block. */
void w2c_loadRandomHeroNameBlock(W2cRandom *r, const uint8_t *side, const uint8_t *terrain, uint8_t *path,
                                 uint8_t *offer);

/* The blocks of hero_recruit and hero_brings_allies. */
typedef struct W2cHeroBlocks {
    W2cRandom *random;
    uint8_t *offer, *cost, *heroes, *sides, *items, *history, *armies, *armyCount, *tiles, *list, *scratch;
    const uint8_t *side, *sideTypes, *humanOverride, *magicTable, *cities, *deltas, *nameFormat;
    uint16_t armySegment; /* the armies' segment as the original's far pointers hold it (1e1d) */
} W2cHeroBlocks;

/* 7563:01fc: pays the hero's cost and, after turn 1, 1-3 allies of one magical type join at the hero. */
void w2c_announceHeroAlliesJoinedBlock(const W2cHeroBlocks *b);
/* 7563:031b: the hero `name` (female when set) joins at the offer's city. heroes is 3c04:0x223 through 0x60a. */
void w2c_recruitHeroBlock(const uint8_t *name, int16_t female, const W2cHeroBlocks *b);
/* 7563:0301: a computer side's hero: load a name, then recruit it. */
void w2c_recruitComputerHeroBlock(const uint8_t *offer);

#ifndef W2C_COMPARE
/* Game builds: the live images the entry points work on (the DS state, offer, cost, path and busy flag, has no live
   counterpart, so the binder supplies it). Until bound, every entry does nothing, like in_game_lanes_stub.c. */
void w2c_heroBindLive(const W2cHeroBlocks *blocks, const uint8_t *terrain, uint8_t *path, uint8_t *busy);
#endif
#ifdef W2C_COMPARE
/* dos_check entries for the two W2cHeroBlocks functions (armySegment 0x1e1d). */
void w2c_announceHeroAlliesJoinedBlockFlat(W2cRandom *r, uint8_t *offer, uint8_t *cost, uint8_t *heroes, uint8_t *sides,
                                           uint8_t *items, uint8_t *history, uint8_t *armies, uint8_t *armyCount,
                                           uint8_t *tiles, uint8_t *list, uint8_t *scratch, const uint8_t *side,
                                           const uint8_t *sideTypes, const uint8_t *humanOverride,
                                           const uint8_t *magicTable, const uint8_t *cities,
                                           const uint8_t *nameFormat);
void w2c_recruitHeroBlockFlat(const uint8_t *name, int16_t female, W2cRandom *r, uint8_t *offer, uint8_t *cost,
                              uint8_t *heroes, uint8_t *sides, uint8_t *items, uint8_t *history, uint8_t *armies,
                              uint8_t *armyCount, uint8_t *tiles, uint8_t *list, uint8_t *scratch,
                              const uint8_t *side, const uint8_t *sideTypes, const uint8_t *humanOverride,
                              const uint8_t *magicTable, const uint8_t *cities, const uint8_t *nameFormat);
#endif

W2C_CALLEE(void, w2c_cityCaptureDialogL2b, (const uint8_t *t1, const uint8_t *t2, int16_t side,
                                            int16_t city));                                  /* 63fa:0000 */
W2C_CALLEE(void, w2c_drawStrategicMapL2b, (int16_t a, int16_t b, int16_t c, int16_t d));    /* 834b:0000 */
W2C_CALLEE(int16_t, w2c_gameTurnL2b, (void));                                               /* 8065:225b */
W2C_CALLEE(uint32_t, w2c_getStringL2b, (int16_t group, int16_t index));                     /* 7ecb:04f0 */
W2C_CALLEE(uint32_t, w2c_getFileStringL2b, (int16_t group, int16_t index));                 /* 7ecb:0505 */
W2C_CALLEE(int16_t, w2c_sprintfTextL2b, (uint8_t *dest, uint32_t format));                  /* 1000:4944 */
W2C_CALLEE(int16_t, w2c_sprintfCountL2b, (uint8_t *dest, uint32_t format, int16_t count));  /* 1000:4944 */
W2C_CALLEE(int16_t, w2c_sprintfNameL2b, (uint8_t *dest, const uint8_t *format, const uint8_t *name)); /* 4944 */
W2C_CALLEE(int16_t, w2c_sprintfRankL2b, (uint8_t *dest, uint32_t format, int16_t level, int16_t strength,
                                         int16_t gain, int16_t moves, int16_t bonus));       /* 1000:4944 */
W2C_CALLEE(void, w2c_oneLineWaitBoxL2b, (const uint8_t *text));                             /* 8065:10fb */
W2C_CALLEE(void, w2c_loadHeroNameL2b, (void));                                              /* 7563:0c67 */
W2C_CALLEE(void, w2c_recruitHeroL2b, (const uint8_t *name, int16_t female));                /* 7563:031b */
W2C_CALLEE(void, w2c_promoteHeroL2b, (int16_t army, int16_t group, int16_t dialog));        /* 7563:0672 */
W2C_CALLEE(void, w2c_musicCueL2b, (int16_t cue));                                           /* 7dda:0000 */
W2C_CALLEE(void, w2c_saveScreenL2b, (void));                                                /* 22bf:07a5 */
W2C_CALLEE(void, w2c_restoreScreenL2b, (void));                                             /* 22bf:0757 */
W2C_CALLEE(void, w2c_openDialogL2b, (int16_t kind));                                        /* 54f6:0000 */
W2C_CALLEE(void, w2c_closeDialogL2b, (void));                                               /* 54f6:069c */
W2C_CALLEE(void, w2c_textColoursL2b, (int16_t a, int16_t b, int16_t c, int16_t d));         /* 78a8:06ae */
W2C_CALLEE(void, w2c_drawStringL2b, (int16_t x, int16_t y, uint32_t text));                 /* 7ecb:00d6 */
W2C_CALLEE(void, w2c_drawTextL2b, (int16_t x, int16_t y, const uint8_t *text));             /* 7ecb:00d6 */
W2C_CALLEE(void, w2c_waitForKeyL2b, (void));                                                /* 7ecb:0142 */
W2C_CALLEE(int16_t, w2c_openFileL2b, (const uint8_t *path, int16_t mode));                  /* 170b:0006 */
W2C_CALLEE(int32_t, w2c_fileLengthL2b, (int16_t fd));                                       /* 170b:00a9 */
W2C_CALLEE(int16_t, w2c_readFileL2b, (int16_t fd, uint8_t *buffer, int16_t count));         /* 170b:006d */
W2C_CALLEE(int16_t, w2c_closeFileL2b, (int16_t fd));                                        /* 170b:003a */
#endif
