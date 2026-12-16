#include "computer_turn_full.h"

#include "in_game_lanes.h"

/* Lane 2: the computer players' memory (5db9:04c5, 056c, 05e6), the current side's workspace refresh (59bf:0c92),
   saving the workspaces (623c:0da9) and the turn's interrupt key (5db9:045e). W2cAiMemory is in the header.
   Memory handles follow block_hooks.h: a lock is reading the handle's block, an unlock (5db9:05b9, 5db9:063d,
   mem_unlock) has no native effect and no statement. */

W2C_CALLEE_HOOK(void, w2c_initAllComputerPlayersL2, (void))
W2C_CALLEE_HOOK(void, w2c_fatalErrorL2, (const char *text))
W2C_CALLEE_HOOK(int16_t, w2c_writeFileL2, (int16_t fd, const uint8_t *buffer, uint16_t count))
W2C_CALLEE_HOOK(void, w2c_openSidesDialogL2, (int16_t fromGame))

static uint16_t word16(const uint8_t *block)
{
    return (uint16_t)(block[0] | block[1] << 8);
}

static void put16(uint8_t *block, uint16_t value)
{
    block[0] = (uint8_t)value;
    block[1] = (uint8_t)(value >> 8);
}

/* 1.02 5db9:04c5 (auto_str_no_room_ai_memory): sets ds:0x832 and makes the eight side workspaces, the last side
   first, each 0x42c bytes; a failed allocation is the fatal error "No room AI memory" (79de:0000). With
   `initialise` all sides are then initialised (5db9:0519). Its callers test ds:0x832 first. */
void w2c_allocSideAiWorkspaces(const W2cAiMemory *m, int16_t initialise)
{
    put16(m->allocated, 1);
    for (int16_t side = 8; side-- > 0;) {
        *m->side[side] = w2c_blockAlloc(0x42c);
        if (*m->side[side] == NULL)
            W2C_CALL(w2c_fatalErrorL2)("No room AI memory");
    }
    if (initialise != 0)
        W2C_CALL(w2c_initAllComputerPlayersL2)();
}

/* 1.02 5db9:056c: side `side`'s workspace. The workspaces are made (and initialised) on first use. While a computer
   turn keeps the current side locked (ds:0x836) that side's is the pointer at ds:0x40ee; any other is locked from
   its handle and the pointer kept at ds:0x40c2. */
uint8_t *w2c_lockSideAiWorkspace(const W2cAiMemory *m, int16_t side)
{
    if (word16(m->allocated) == 0)
        w2c_allocSideAiWorkspaces(m, 1);
    if (word16(m->keepLock) != 0 && (int16_t)word16(m->currentSide) == side)
        return *m->ai;
    *m->lockResult = *m->side[side];
    return *m->lockResult;
}

/* 1.02 5db9:05e6 (auto_str_no_room_ai_data): makes the shared block (0x4b0 bytes, handle ds:0x40c6) on first use,
   setting ds:0x834 ("No room AI Data memory" when that fails), and unless a computer turn keeps it locked
   (ds:0x836) locks it into ds:0x40ea. */
void w2c_allocSharedAiScratch(const W2cAiMemory *m)
{
    if (word16(m->sharedAllocated) == 0) {
        *m->sharedHandle = w2c_blockAlloc(0x4b0);
        if (*m->sharedHandle == NULL)
            W2C_CALL(w2c_fatalErrorL2)("No room AI Data memory");
        put16(m->sharedAllocated, 1);
    }
    if (word16(m->keepLock) == 0)
        *m->shared = *m->sharedHandle;
}

/* 1.02 59bf:0c92: points ds:0x40ee at the current side's workspace (5db9:056c), runs the empty 59bf:0cc3
   (w2c_doNothingA) and unlocks the workspace again (5db9:05b9). */
void w2c_refreshCurrentSideAiWorkspace(const W2cAiMemory *m)
{
    *m->ai = w2c_lockSideAiWorkspace(m, (int16_t)word16(m->currentSide));
}

/* 1.02 623c:0da9 (save_ai_data): writes the eight side workspaces (0x42c bytes each, side 0 first, each locked by
   5db9:056c) and then the shared block (0x4b0 bytes, locked by 5db9:05e6, through ds:0x40ea) to the open file `fd`
   with write (170b:004e). The mirror of load_ai_data 623c:0dff (w2c_readSavedOpponentsBlock). */
void w2c_saveSideAiWorkspacesTo(const W2cAiMemory *m, int16_t fd)
{
    for (int16_t side = 0; side < 8; ++side)
        W2C_CALL(w2c_writeFileL2)(fd, w2c_lockSideAiWorkspace(m, side), 0x42c);
    w2c_allocSharedAiScratch(m);
    W2C_CALL(w2c_writeFileL2)(fd, *m->shared, 0x4b0);
}

/* 1.02 5db9:045e: at the end of a computer turn, a Shift (bits 0, 1) or Alt (bit 3) held in the BIOS keyboard flags
   (0000:0417) opens the sides dialog from the game (64d2:0000 with 0). */
void w2c_pollAiTurnInterruptHotkey(const uint8_t *keyboardFlags)
{
    if ((keyboardFlags[0] & 3) != 0 || (keyboardFlags[0] & 8) != 0)
        W2C_CALL(w2c_openSidesDialogL2)(0);
}

void w2c_allocSideAiWorkspacesBlock(int16_t initialise, uint8_t *allocated, uint8_t **h0, uint8_t **h1,
                                    uint8_t **h2, uint8_t **h3, uint8_t **h4, uint8_t **h5, uint8_t **h6,
                                    uint8_t **h7)
{
    const W2cAiMemory m = {allocated, NULL, NULL, NULL, {h0, h1, h2, h3, h4, h5, h6, h7}, NULL, NULL, NULL, NULL};
    w2c_allocSideAiWorkspaces(&m, initialise);
}

void w2c_lockSideAiWorkspaceBlock(int16_t side, uint8_t *allocated, uint8_t *keepLock, uint8_t *currentSide,
                                  uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4,
                                  uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai, uint8_t **lockResult)
{
    const W2cAiMemory m = {allocated, NULL, keepLock, currentSide, {h0, h1, h2, h3, h4, h5, h6, h7},
                           NULL, NULL, ai, lockResult};
    (void)w2c_lockSideAiWorkspace(&m, side);
}

void w2c_allocSharedAiScratchBlock(uint8_t *sharedAllocated, uint8_t *keepLock, uint8_t **sharedHandle,
                                   uint8_t **shared)
{
    const W2cAiMemory m = {NULL, sharedAllocated, keepLock, NULL, {NULL}, sharedHandle, shared, NULL, NULL};
    w2c_allocSharedAiScratch(&m);
}

void w2c_refreshCurrentSideAiWorkspaceBlock(uint8_t *allocated, uint8_t *keepLock, uint8_t *currentSide,
                                            uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4,
                                            uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai,
                                            uint8_t **lockResult)
{
    const W2cAiMemory m = {allocated, NULL, keepLock, currentSide, {h0, h1, h2, h3, h4, h5, h6, h7},
                           NULL, NULL, ai, lockResult};
    w2c_refreshCurrentSideAiWorkspace(&m);
}

void w2c_saveSideAiWorkspacesToBlock(int16_t fd, uint8_t *allocated, uint8_t *sharedAllocated, uint8_t *keepLock,
                                   uint8_t *currentSide, uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3,
                                   uint8_t **h4, uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **sharedHandle,
                                   uint8_t **shared, uint8_t **ai, uint8_t **lockResult)
{
    const W2cAiMemory m = {allocated, sharedAllocated, keepLock, currentSide, {h0, h1, h2, h3, h4, h5, h6, h7},
                           sharedHandle, shared, ai, lockResult};
    w2c_saveSideAiWorkspacesTo(&m, fd);
}

/* The native AI memory of game builds (w2c_bindAiWorkspaces). */
static uint8_t nativeFlags[4][2];
static uint8_t *nativeSides[8], *nativeShared, *nativeAi, *nativeLocked, *nativeSharedPointer;
static void (*nativeInitialise)(void);
static const W2cAiMemory nativeMemory = {
    nativeFlags[0], nativeFlags[1], nativeFlags[2], nativeFlags[3],
    {&nativeSides[0], &nativeSides[1], &nativeSides[2], &nativeSides[3], &nativeSides[4], &nativeSides[5],
     &nativeSides[6], &nativeSides[7]},
    &nativeShared, &nativeSharedPointer, &nativeAi, &nativeLocked};

void w2c_bindAiWorkspaces(uint8_t *const sides[8], uint8_t *shared, int16_t currentSide, void (*initialise)(void))
{
    for (int i = 0; i < 8; ++i)
        nativeSides[i] = sides[i];
    nativeShared = shared;
    nativeAi = sides[currentSide & 7];
    put16(nativeFlags[0], 1);
    put16(nativeFlags[1], 1);
    put16(nativeFlags[2], 0);
    put16(nativeFlags[3], (uint16_t)currentSide);
    nativeInitialise = initialise;
}

const W2cAiMemory *w2c_nativeAiMemory(void)
{
    return &nativeMemory;
}

#ifndef W2C_COMPARE
#include <io.h>
#include <stdio.h>
#include <stdlib.h>

/* Game-build callees: 5db9:0519 is the game's own initialisation (bound above), 170b:004e the C library's write,
   64d2:0000 Lane 4's sides dialog. The original's fatal error ends the program with its message. */
void w2c_initAllComputerPlayersL2(void)
{
    if (nativeInitialise != NULL)
        nativeInitialise();
}

void w2c_fatalErrorL2(const char *text)
{
    fprintf(stderr, "%s\n", text);
    exit(1);
}

int16_t w2c_writeFileL2(int16_t fd, const uint8_t *buffer, uint16_t count)
{
    return (int16_t)_write(fd, buffer, count);
}

void w2c_openSidesDialogL2(int16_t fromGame)
{
    w2c_openInGameSidesDialog(fromGame);
}
#endif

#ifdef W2C_LANE2_IMPL
void w2c_saveSideAiWorkspaces(int fd)
{
    w2c_saveSideAiWorkspacesTo(&nativeMemory, (int16_t)fd);
}
#endif
