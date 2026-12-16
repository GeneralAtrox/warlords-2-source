#ifndef WARLORDS2_CLASSIC_COMPUTER_TURN_FULL_H
#define WARLORDS2_CLASSIC_COMPUTER_TURN_FULL_H

#include <stdint.h>

#include "block_hooks.h"

/* The computer players' memory in 1.02 (segment 5db9 and its callers): eight per-side AI workspaces of 0x42c bytes
   (W2cAIPlayer's layout) and one shared block of 0x4b0 bytes (the city neighbour table: six neighbour bytes per
   city, their costs 600 bytes on). Each field is the original global as a block (block_hooks.h): a handle global
   holds the block, a far-pointer global the pointer. */
typedef struct {
    uint8_t *allocated;        /* ds:0x832, the side workspaces exist */
    uint8_t *sharedAllocated;  /* ds:0x834, the shared block exists */
    uint8_t *keepLock;         /* ds:0x836, set while a computer turn runs: the current side stays at ds:0x40ee */
    uint8_t *currentSide;      /* 3c04:0x110 */
    uint8_t **side[8];         /* handles ds:0x40ca + 4 * side */
    uint8_t **sharedHandle;    /* handle ds:0x40c6 */
    uint8_t **shared;          /* far pointer ds:0x40ea */
    uint8_t **ai;              /* far pointer ds:0x40ee, the current side's workspace */
    uint8_t **lockResult;      /* far pointer ds:0x40c2, the last side workspace locked by 5db9:056c */
} W2cAiMemory;

/* Callees outside these files (W2C_CALL; game builds: adapters in computer_turn_full.c). */
W2C_CALLEE(void, w2c_initAllComputerPlayersL2, (void));                          /* 5db9:0519 */
W2C_CALLEE(void, w2c_fatalErrorL2, (const char *text));                          /* 79de:0000 */
W2C_CALLEE(int16_t, w2c_writeFileL2, (int16_t fd, const uint8_t *buffer, uint16_t count)); /* 170b:004e */
W2C_CALLEE(void, w2c_openSidesDialogL2, (int16_t fromGame));                     /* 64d2:0000 */

void w2c_allocSideAiWorkspaces(const W2cAiMemory *m, int16_t initialise);        /* 5db9:04c5 */
uint8_t *w2c_lockSideAiWorkspace(const W2cAiMemory *m, int16_t side);            /* 5db9:056c */
void w2c_allocSharedAiScratch(const W2cAiMemory *m);                             /* 5db9:05e6 */
void w2c_refreshCurrentSideAiWorkspace(const W2cAiMemory *m);                    /* 59bf:0c92 */
void w2c_saveSideAiWorkspacesTo(const W2cAiMemory *m, int16_t fd);               /* 623c:0da9 */
void w2c_pollAiTurnInterruptHotkey(const uint8_t *keyboardFlags);                /* 5db9:045e */

/* Spec forms: the globals one by one, in the order of W2cAiMemory. */
void w2c_allocSideAiWorkspacesBlock(int16_t initialise, uint8_t *allocated, uint8_t **h0, uint8_t **h1,
                                    uint8_t **h2, uint8_t **h3, uint8_t **h4, uint8_t **h5, uint8_t **h6,
                                    uint8_t **h7);
void w2c_lockSideAiWorkspaceBlock(int16_t side, uint8_t *allocated, uint8_t *keepLock, uint8_t *currentSide,
                                  uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4,
                                  uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai, uint8_t **lockResult);
void w2c_allocSharedAiScratchBlock(uint8_t *sharedAllocated, uint8_t *keepLock, uint8_t **sharedHandle,
                                   uint8_t **shared);
void w2c_refreshCurrentSideAiWorkspaceBlock(uint8_t *allocated, uint8_t *keepLock, uint8_t *currentSide,
                                            uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4,
                                            uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai,
                                            uint8_t **lockResult);
void w2c_saveSideAiWorkspacesToBlock(int16_t fd, uint8_t *allocated, uint8_t *sharedAllocated, uint8_t *keepLock,
                                   uint8_t *currentSide, uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3,
                                   uint8_t **h4, uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **sharedHandle,
                                   uint8_t **shared, uint8_t **ai, uint8_t **lockResult);

/* computer_rebuild.c: the whole computer turn (5db9:0000) and its rebuilding phase (5db9:0af2, 0bd1), the observed
   focus (623c:170c) and the neighbour lookup (5db9:0656). */
typedef struct {
    W2cAiMemory memory;        /* ds:0x832/0x834/0x836, 3c04:0x110, handles and pointers (lockResult unused) */
    uint8_t *diplomacy;        /* 3c04:0x153b, nine bytes a side */
    uint8_t *sideTypes;        /* 3c04:0xd0, a word a side (0 human) */
    const uint8_t *searchOn;   /* 3c04:0x124 */
    const uint8_t *keyboard;   /* 0000:0417, the BIOS keyboard flags */
    uint8_t *message;          /* ds:0x5c88 */
    const uint8_t *beginFormat;/* ds:0x838, "Begin player %d" */
} W2cAiTurnBlocks;

/* 5db9:0000 (ai_turn): one computer side-turn for the current side. Before the call: the side at 3c04:0x110,
   ds:0x836 clear, the handles (or ds:0x832 clear), and every phase callee bound (computer_rebuild.c lists them). */
void w2c_runComputerTurn(const W2cAiTurnBlocks *t);
void w2c_runComputerTurnBlock(uint8_t *allocated, uint8_t *sharedAllocated, uint8_t *keepLock, uint8_t *currentSide,
                              uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4, uint8_t **h5,
                              uint8_t **h6, uint8_t **h7, uint8_t **sharedHandle, uint8_t **shared, uint8_t **ai,
                              uint8_t *diplomacy, uint8_t *sideTypes, const uint8_t *searchOn,
                              const uint8_t *keyboard, uint8_t *message, const uint8_t *beginFormat);
void w2c_aiCityBuildAndUpgradePhase(const uint8_t *side, const uint8_t *sides, uint8_t *cities, uint8_t *ai);
int16_t w2c_aiBuyCityProductionType(int16_t type, int16_t city, const uint8_t *side, const uint8_t *sides,
                                    uint8_t *cities, uint8_t *ai);
void w2c_showObservedAiFocus(const uint8_t *text, int16_t x, int16_t y, const uint8_t *side,
                             const uint8_t *sideTypes, uint8_t *focus);
int16_t w2c_cityNeighbourListLockedBlock(int16_t city, uint16_t key, uint8_t *neighbours, uint8_t *costs,
                                         uint8_t *sharedAllocated, uint8_t *keepLock, uint8_t **sharedHandle,
                                         uint8_t **shared);

/* Game builds: the native AI memory. The game binds its eight side workspaces (W2cComputer.player, 0x42c bytes
   each) and its shared neighbour block (0x4b0 bytes); `initialise` stands for 5db9:0519 when a workspace has to
   be made first (never, once bound). w2c_saveSideAiWorkspaces (in_game_lanes.h) writes them. */
void w2c_bindAiWorkspaces(uint8_t *const sides[8], uint8_t *shared, int16_t currentSide,
                          void (*initialise)(void));
const W2cAiMemory *w2c_nativeAiMemory(void);

#endif
