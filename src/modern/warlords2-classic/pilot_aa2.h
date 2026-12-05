#ifndef WARLORDS2_CLASSIC_PILOT_AA2_H
#define WARLORDS2_CLASSIC_PILOT_AA2_H
#include <stdint.h>

#include "block_hooks.h"
#include "pilot_d.h"

/* Block-form rebuilds of the stack-movement functions (1a8b, 1b62, 1c8c). Globals are passed as pointers to blocks
   with the original byte layout. The armies array (2e1d:0x8880 in Ghidra's segments, 22-byte records) is one
   block `armies`; a far pointer to an army, stored as offset word then segment word, is turned into a record
   address by AA2_ARMY_BASE. */
#define AA2_ARMY_BASE 0x8880u

static inline uint16_t aa2_word(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static inline void aa2_put(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* A far pointer cell (4 bytes) is null when both words are zero. */
static inline int aa2_far_null(const uint8_t *cell)
{
    return aa2_word(cell, 0) == 0 && aa2_word(cell, 2) == 0;
}

/* The army record a far pointer cell points at. */
static inline uint8_t *aa2_army(uint8_t *armies, const uint8_t *cell)
{
    return armies + (uint16_t)(aa2_word(cell, 0) - AA2_ARMY_BASE);
}

int16_t w2c_lordsDirectionBlock(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
int16_t w2c_lordsDistanceBlock(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
void w2c_spendSeaChangeMovesBlock(const uint8_t *selection, const uint8_t *seaChange, uint8_t *armies);
uint16_t w2c_updateVacatedTileBlock(int16_t x, int16_t y, uint8_t *tiles, const uint8_t *armyCount,
                                    const uint8_t *armies);
void w2c_clearSingleArmyGroupsBlock(const uint8_t *side, const uint8_t *armyCount, uint8_t *armies);
int16_t w2c_armyGroupCanFlyBlock(const uint8_t *pointers, const uint8_t *included, int16_t count,
                                 const uint8_t *traits, uint8_t *armies);

/* Callees without a block-form rebuild in this tree run as the original (block_hooks.h). Far pointers come back
   as uint32_t (segment high, offset low). */
W2C_CALLEE(int16_t, w2c_heroFlightItemsBlocks, (uint8_t *hero));
W2C_CALLEE(uint32_t, w2c_autoUiBeingAttackedBlocks, (int16_t x, int16_t y, int16_t flag));
W2C_CALLEE(void, w2c_selectArmyGroupBlocks, (uint8_t *army));
W2C_CALLEE(void, w2c_centerViewOnLeaderBlocksaa2, (void));         /* 8611:0565 */
W2C_CALLEE(void, w2c_stackMovementModeBlocksaa2, (void));          /* 1c8c:0529 */
W2C_CALLEE(int16_t, w2c_moveHumanSelectionBlocksaa2, (int16_t x, int16_t y)); /* 1c8c:01fd */
W2C_CALLEE(uint32_t, w2c_nextComputerArmyBlocksaa2, (void));       /* 8c07:05c4 */
W2C_CALLEE(void, w2c_refreshArmyPanelBlocksaa2, (void));           /* 89e0:0356 */
W2C_CALLEE(void, w2c_refreshCommandsBlocksaa2, (void));            /* 8065:0174 */
W2C_CALLEE(void, w2c_redrawBoardBlocksaa2, (void));                /* 8611:006c */
W2C_CALLEE(int16_t, w2c_moveStackBlocksaa2, (int16_t x, int16_t y, int16_t silent)); /* 1a8b:0c4f */
W2C_CALLEE(int16_t, w2c_markSelectedArmiesDoneBlocksaa2, (void));  /* 8c07:08fb */
W2C_CALLEE(void, w2c_deselectStackBlocksaa2, (int16_t redraw, int16_t flag)); /* 1b62:08b3 */
W2C_CALLEE(int16_t, w2c_gameTurnNumberBlocks, (void));
W2C_CALLEE(int16_t, w2c_cityAtTileBlocks, (int16_t x, int16_t y)); /* 828e:044a */
W2C_CALLEE(int16_t, w2c_siteAtBlocksaa2, (int16_t x, int16_t y));   /* 828e:04b5 */
W2C_CALLEE(uint32_t, w2c_getFileStringBlocksaa2, (int16_t low, int16_t high)); /* 7ecb:0505 */
W2C_CALLEE(void, w2c_showMessageBlocksaa2, (uint32_t text));       /* 8065:168d */
W2C_CALLEE(void, w2c_mousePositionBlocksaa2, (uint32_t *position)); /* 22bf:0af4 */
W2C_CALLEE(void, w2c_citySquareRedrawBlocksaa2, (void));           /* 177b:005f */
W2C_CALLEE(int16_t, w2c_rerouteCityAssaultBlocksaa2, (int16_t city, int16_t a, int16_t b)); /* 623c:1771 */
W2C_CALLEE(void, w2c_computerConquestBlocksaa2, (int16_t city, int16_t oldOwner)); /* 5e97:0000 */
W2C_CALLEE(int16_t, w2c_fightComputerFieldArmyBlocksaa2, (int16_t x, int16_t y)); /* 1a8b:0476 */
W2C_CALLEE(int16_t, w2c_fightComputerCityBlocksaa2, (int16_t city, int16_t a, int16_t b, int16_t *x, int16_t *y)); /* 1a8b:0254 */
W2C_CALLEE(int16_t, w2c_visitRuinAfterMarchBlocks, (int16_t hero, int16_t city));

/* Layout of the shared block `sel` at ds:0x5e3e (40 bytes): eight far pointers to the selected armies, the far
   pointer at ds:0x5e5e (the hero of a city assault) and the leader far pointer at ds:0x5e62. */
#define AA2_SEL_HERO 32
#define AA2_SEL_LEADER 36

int16_t w2c_fightComputerCityBlock(int16_t city, int16_t a, int16_t b, int16_t *outX, int16_t *outY,
                                   const uint8_t *flag, const uint8_t *side, const uint8_t *cities, uint8_t *ai,
                                   uint8_t *sel, uint8_t *armies);
int16_t w2c_moveHumanSelectionBlock(int16_t x, int16_t y, uint8_t *sel, uint8_t *armies, const uint8_t *view,
                                    const uint8_t *side, uint8_t *flags, const uint8_t *cities,
                                    const uint8_t *offsets, const uint8_t *tiles, const uint8_t *classes);
int16_t w2c_marchComputerStackBlock(int16_t x, int16_t y, int16_t silent, uint8_t *sel, uint8_t *armies,
                                    const uint8_t *aim, const uint8_t *tiles, const uint8_t *classes,
                                    const uint8_t *cities, const uint8_t *side, const uint8_t *armyCount,
                                    const uint8_t *sites, uint8_t *plans);
int16_t w2c_fightComputerFieldArmyBlock(int16_t x, int16_t y, const uint8_t *flag, const uint8_t *selection);
void w2c_moveAssignedGroupsBlock(const uint8_t *leader, uint8_t *armies);
#endif
