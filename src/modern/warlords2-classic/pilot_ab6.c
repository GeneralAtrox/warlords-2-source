#include "pilot_ab6.h"
#include "pilot_y.h"
#include <string.h>
#include "image_bridge_g3.h"

W2C_CALLEE_HOOK(uint32_t, w2c_getStringBlocksab6, (int16_t group, int16_t index))
W2C_CALLEE_HOOK(void, w2c_showMessageBlocksab6, (uint32_t text, int16_t extra))

#define COLS 0x70

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

/* 1.02 8611:1055 (FUN_8611_1055): mask of the eight neighbours of tile (x, y) (offset words at ds:0x2efa / 0x2f0a).
   A neighbour off the map adds edge << direction; one whose seen byte lacks bit 7 (word ds:0x3254 set) or bit 5
   (clear) adds 1 << direction. */
int16_t w2c_hiddenNeighbourMaskEdgeBlock(int16_t x, int16_t y, int16_t edge, const uint8_t *flag, const uint8_t *dx,
                                         const uint8_t *dy, const uint8_t *seen)
{
    uint16_t mask = 0;
    int shift = rd(flag, 0) != 0 ? 7 : 5;
    for (int d = 0; d < 8; ++d) {
        int16_t cx = (int16_t)(x + (int16_t)rd(dx, (uint32_t)d * 2));
        int16_t cy = (int16_t)(y + (int16_t)rd(dy, (uint32_t)d * 2));
        if (cx < 0 || cy < 0 || cx >= COLS || cy >= 0x9c)
            mask |= (uint16_t)((uint16_t)edge << d);
        else if (!((seen[cy * COLS + cx] >> shift) & 1))
            mask |= (uint16_t)(1u << d);
    }
    return (int16_t)mask;
}

/* 1.02 8611:175c (FUN_8611_175c): with the hidden map on (word 3c04:0x124), looks at every city whose tile class is
   10 and ORs the four exploration-buffer bytes of its 2 x 2 tiles with the bits of the inactive sides. If all of them
   reach 0xff the hidden map is switched off, the fog cache is cleared and a message is shown (string 0x19 when a human
   side is in play, else 0xf, of group 0x12). The buffer is the locked handle ds:0x1270, left in ds:0x126c. */
void w2c_revealWorldWhenCitiesSeenBlock(uint8_t **handle, uint8_t **buffer, uint8_t *hidden, const uint8_t *types,
                                        const uint8_t *active, const uint8_t *cityCount, const uint8_t *cities,
                                        const uint8_t *tiles, const uint8_t *classes, uint8_t *cache)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cNewWorld *world;
    int16_t humans = 0;
    if (w2c_bridgeWord(hidden, 0) != 0)
        *buffer = *handle; /* the original locks the buffer only with the hidden map on */
    world = w2c_g3NewWorld(b, *handle, NULL, cache);
    w2c_g3CitiesInN(b, cities, 10); /* the block holds ten records */
    b->rules.city_count = w2c_bridgeWord(cityCount, 0);
    b->rules.hidden_map = w2c_bridgeWord(hidden, 0);
    w2c_bridgeWords8(b->turn.active, active);
    w2c_bridgeMapIn(b, tiles, W2C_MAP_HEIGHT);
    w2c_bridgeClassesIn(b, classes);
    w2c_revealWorldWhenCitiesSeen(&b->turn);
    if (w2c_bridgeWord(hidden, 0) == 0 || b->rules.hidden_map != 0)
        return;
    /* The live code reveals the world; the original also announces it (a human side picks the string). */
    w2c_bridgePut(hidden, 0, 0);
    memcpy(cache, world->viewport_dirty, sizeof(world->viewport_dirty));
    for (int i = 0; i < 8; ++i)
        humans += w2c_bridgeWord(types, 2u * (unsigned)i) == 0 && w2c_bridgeWord(active, 2u * (unsigned)i) != 0;
    uint32_t text = W2C_CALL(w2c_getStringBlocksab6)(0x12, humans > 0 ? 0x19 : 0xf);
    W2C_CALL(w2c_showMessageBlocksab6)(text, 0x12);
}
