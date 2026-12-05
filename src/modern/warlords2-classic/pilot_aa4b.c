#include "pilot_aa4.h"

W2C_CALLEE_HOOK(int16_t, w2c_neutralTargetsBlocksaa4, (int16_t pass, uint8_t *reservations))
W2C_CALLEE_HOOK(void, w2c_initComputerPlayerBlocksaa4, (int16_t player))

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 57ea:0000 (ai_phase_neutral): counts, in a byte array of 100, the armies of the current side (word
   3c04:0x110 against byte +5 of the 22-byte army records, `armyCount` of them from the last down) whose group
   nibble (+0xe & 0xf) is 1 and whose group number ((+0xf >> 1) & 0x7f) is below the city count, then runs up to
   ten passes of neutral-target dispatch (57ea:00b5, original) until one returns zero. `scratch` stands for the
   stack array of the original; it ends zero. */
void w2c_dispatchNeutralExpeditionsBlock57ea0000(const uint8_t *side, const uint8_t *armyCount, const uint8_t *armies,
                                                 const uint8_t *cityCount, uint8_t *scratch)
{
    uint16_t count = word16(armyCount, 0);

    for (int i = 0; i < 100; ++i)
        scratch[i] = 0;
    while (count-- != 0) {
        const uint8_t *army = armies + (uint16_t)(count * 0x16);
        uint16_t group;
        if ((int16_t)(int8_t)army[5] != (int16_t)word16(side, 0) || (army[0xe] & 0xf) != 1)
            continue;
        group = (army[0xf] >> 1) & 0x7f;
        if (group < word16(cityCount, 0))
            scratch[group]++;
    }
    for (int16_t pass = 0; pass < 10; ++pass)
        if (W2C_CALL(w2c_neutralTargetsBlocksaa4)(pass, scratch) == 0)
            break;
    for (int i = 0; i < 100; ++i)
        scratch[i] = 0;
}

/* Initialises all eight side blocks, the last first: the far pointer at ds:0x40ee is set to the side's block
   (the lock) and ai_data_init (59bf:084d, original) runs for it. */
static void initAllSides(uint8_t ***slots, uint8_t **ai)
{
    for (int16_t side = 8; side-- > 0;) {
        *ai = *slots[side];
        W2C_CALL(w2c_initComputerPlayerBlocksaa4)(side);
    }
}

/* 1.02 5db9:04c5 (auto_str_no_room_ai_memory): the first call (ds:0x832 clear) sets the flag and makes the eight
   0x42c-byte side blocks, the last first; with `initialise` it then initialises them all (5db9:0519). */
static void ensureAiMemory(uint8_t *allocated, uint8_t ***slots, uint8_t **ai, int initialise)
{
    if (word16(allocated, 0) != 0)
        return;
    put16(allocated, 0, 1);
    for (int16_t side = 8; side-- > 0;)
        *slots[side] = w2c_blockAlloc(0x42c);
    if (initialise)
        initAllSides(slots, ai);
}

/* 1.02 5db9:0519 (ai_initialize_player_data): makes the side blocks on the first use, then locks each side's
   block (handles at ds:0x40ca, four bytes each), points ds:0x40ee at it and initialises it, the last side first. */
void w2c_initComputerPlayersBlock(uint8_t *allocated, uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3,
                                  uint8_t **h4, uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai)
{
    uint8_t **slots[8] = {h0, h1, h2, h3, h4, h5, h6, h7};

    ensureAiMemory(allocated, slots, ai, 0);
    initAllSides(slots, ai);
}

/* 1.02 5db9:09d7 (ai_record_battle): adds one battle at map square x, y to the record of the defending side,
   the owner nibble of cell byte +1 (15 means nobody). `defenderPointers` holds the far pointers (4 bytes each,
   offset first) of the defending armies, `attackerPointer` one far pointer to the attacker; all point into the
   army block at 2e1d:0x8880, so `armies` is that block and an offset is taken from its start. The first
   ds:0x42c5 defenders are counted: dead ones (flag ds:0x422c + n clear) and dead heroes (type 0x1c). In the
   side's block (5db9:056c: the cached pointer ds:0x40ee when ds:0x836 is set and the side is the current one,
   else the lock of its handle, kept at ds:0x40c2) the words at +0x3bc, +0x3cc, +0x3dc, +0x3ec, indexed by the
   attacker's side byte +5, gain the dead heroes, the dead, one, and 1 when all died; on terrain class 10 the
   words at +0x3fc and +0x40c gain one and the all-died flag. */
void w2c_recordDefenderBattleBlock(int16_t x, int16_t y, const uint8_t *defenderPointers,
                                   const uint8_t *attackerPointer, const uint8_t *armies, const uint8_t *tiles,
                                   const uint8_t *classes, const uint8_t *deadFlags, const uint8_t *defenderCount,
                                   const uint8_t *currentSide, const uint8_t *keepLock, uint8_t *allocated,
                                   uint8_t **h0, uint8_t **h1, uint8_t **h2, uint8_t **h3, uint8_t **h4,
                                   uint8_t **h5, uint8_t **h6, uint8_t **h7, uint8_t **ai, uint8_t **lockResult)
{
    uint8_t **slots[8] = {h0, h1, h2, h3, h4, h5, h6, h7};
    int16_t heroes = 0, dead = 0, defenders, attackerSide, allDied, city;
    uint16_t cell, owner, at;
    uint8_t *block;

    ensureAiMemory(allocated, slots, ai, 1);
    cell = (uint16_t)(y * 0xe0 + x * 2);
    owner = tiles[(uint16_t)(cell + 1)] & 0xf;
    if (owner == 0xf)
        return;
    city = classes[tiles[cell]] == 10;
    for (int16_t i = 0; (int8_t)defenderCount[0] > i; ++i) {
        const uint8_t *army = armies + (uint16_t)(word16(defenderPointers, (uint16_t)(i * 4)) - 0x8880);
        if (army[4] == 0x1c && deadFlags[i] == 0)
            ++heroes;
        if (deadFlags[i] == 0)
            ++dead;
    }
    attackerSide = (int8_t)armies[(uint16_t)(word16(attackerPointer, 0) - 0x8880 + 5)];
    defenders = (int8_t)defenderCount[0];
    allDied = defenders == dead;
    if (word16(keepLock, 0) != 0 && word16(currentSide, 0) == owner) {
        block = *ai;
    } else {
        block = *slots[owner];
        *lockResult = block;
    }
    at = (uint16_t)(attackerSide * 2);
    put16(block, (uint16_t)(at + 0x3bc), (uint16_t)(word16(block, (uint16_t)(at + 0x3bc)) + heroes));
    put16(block, (uint16_t)(at + 0x3cc), (uint16_t)(word16(block, (uint16_t)(at + 0x3cc)) + dead));
    put16(block, (uint16_t)(at + 0x3dc), (uint16_t)(word16(block, (uint16_t)(at + 0x3dc)) + 1));
    put16(block, (uint16_t)(at + 0x3ec), (uint16_t)(word16(block, (uint16_t)(at + 0x3ec)) + allDied));
    if (city) {
        put16(block, (uint16_t)(at + 0x3fc), (uint16_t)(word16(block, (uint16_t)(at + 0x3fc)) + 1));
        put16(block, (uint16_t)(at + 0x40c), (uint16_t)(word16(block, (uint16_t)(at + 0x40c)) + allDied));
    }
}
