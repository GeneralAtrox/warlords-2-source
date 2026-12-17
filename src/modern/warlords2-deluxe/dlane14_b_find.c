#include "dlane14_b.h"

#include "deluxe.h"

enum { ANY_SIDE = 14, FAR_AWAY = 1000, SAME_SQUARE = 255, CURSOR_KIND_1 = 1, CURSOR_KIND_2 = 2 };

/* 2.2.4 81e1:0ef3: the direction from (x1, y1) to (x2, y2), 0-7 clockwise from north, by the same comparisons as
   lordsDirection (6e89:10d3). This copy answers 0 for the same square, where lordsDirection answers 255. */
int16_t w2d_stratDirectionBlocks(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int16_t direction = w2d_lordsDirection(x1, y1, x2, y2);
    return direction == SAME_SQUARE ? 0 : direction;
}

/* 2.2.4 81e1:0e91: the receiver of comm command 0x05 stops the map cursor animation. */
void w2d_clearPathOverlay(void)
{
    W2D_CALL(w2d_l14_bStopCursorAnim)();
}

static void start_cursor(int16_t x, int16_t y, int16_t kind, const uint8_t *state, const uint8_t *frames)
{
    int16_t side = b14_rd16(state, B14_SIDE);
    W2D_CALL(w2d_l14_bStartCursorAnim)(x, y, kind, b14_rd16(frames, 2u * (uint16_t)side));
    W2D_CALL(w2d_l14_bBlinkCursorArmy)();
}

/* 2.2.4 81e1:0e9b: the cursor animation of kind 1 on (x, y), in the frame of the side to move (frames ds:0x1a78). */
void w2d_startCursorAnimKind1(int16_t x, int16_t y, const uint8_t *state, const uint8_t *frames)
{
    start_cursor(x, y, CURSOR_KIND_1, state, frames);
}

/* 2.2.4 81e1:0ec7: the same with kind 2. */
void w2d_startCursorAnimKind2(int16_t x, int16_t y, const uint8_t *state, const uint8_t *frames)
{
    start_cursor(x, y, CURSOR_KIND_2, state, frames);
}

/* 2.2.4 81e1:0538 (War3 Aiutil.cpp:314 findClosestCity): the city nearest (x, y) of the side, or of any side for 14;
   -1 when none is nearer than 1000. With the hidden map on and seen_only set, a city whose 2x2 area the side has not
   seen is passed over. */
int16_t w2d_findNearestCity(int16_t x, int16_t y, int16_t side, int16_t seen_only, const uint8_t *state)
{
    int16_t best = -1, nearest = FAR_AWAY;
    int16_t count = b14_rd16(state, B14_CITY_COUNT);
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *city = state + B14_CITIES + B14_CITY_SIZE * i;
        int16_t cx = b14_rd16(city, 0), cy = b14_rd16(city, 2);
        if (b14_rd16(state, B14_HIDDEN) && seen_only && !W2D_CALL(w2d_l14_bSeenArea)(cx, cy, 2, 2))
            continue;
        int16_t distance = w2d_lordsDistance(x, y, cx, cy);
        if (distance < nearest && (side == ANY_SIDE || (int8_t)city[B14_CITY_OWNER] == side)) {
            nearest = distance;
            best = i;
        }
    }
    return best;
}

/* 2.2.4 81e1:0609: the nearest city of the side in ds:0x783b, seen or not. */
int16_t w2d_findNearestOwnCity(int16_t x, int16_t y, const uint8_t *state, const uint8_t *player)
{
    return w2d_findNearestCity(x, y, b14_rd16(player, 0), 0, state);
}

/* 2.2.4 81e1:0623 (Classic 828e:06fd, w2c_getNearestSiteAt): the ruin nearest (x, y) among those the side to move
   knows, -1 when none is nearer than 1000. With the hidden map on and seen_only set, a ruin whose square the side has
   not seen is passed over. */
int16_t w2d_findNearestKnownRuin(int16_t x, int16_t y, int16_t seen_only, const uint8_t *state)
{
    int16_t best = -1, nearest = FAR_AWAY;
    int16_t count = b14_rd16(state, B14_RUIN_COUNT);
    uint16_t bit = (uint16_t)(1u << (state[B14_SIDE] & 0x1f));
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *ruin = state + B14_RUINS + B14_RUIN_SIZE * i;
        int16_t rx = b14_rd16(ruin, 0), ry = b14_rd16(ruin, 2);
        if (!((uint16_t)b14_rd16(ruin, B14_RUIN_KNOWN) & bit))
            continue;
        if (b14_rd16(state, B14_HIDDEN) && seen_only && !W2D_CALL(w2d_l14_bSeenArea)(rx, ry, 1, 1))
            continue;
        int16_t distance = w2d_lordsDistance(x, y, rx, ry);
        if (distance < nearest) {
            nearest = distance;
            best = i;
        }
    }
    return best;
}
