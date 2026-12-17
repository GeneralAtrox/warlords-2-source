#include "dlane22_b.h"

/* The voice comment dialog (0x31) of Deluxe 2.2.4, segment ae5a. Its handlers are reached through the overlay
   thunks of segment 44f7: 0052 event, 0057 legal, 005c cursor, 0061 pre/post, 0066 draw. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define HANDLER(offset) FAR(0x44f7, offset)

enum { DIALOG = 0x31, CURSOR_POINTER = 1, EVENT_KEY = 5, KEY_CAPTURE = 0xf1 };
enum { KIND_TURN_START = 5, TOP_STANDING = 40, BAND = 5, MOUTH_TICKS = 40 };
enum { SIDE = 0x110, ARMY_COUNT = 0x181, BAND_MODE = 0x100, BAND_LEVEL = 0x108, SIDE_GOLD = 0x185, SIDE_RECORD = 20 };
enum { MODE_ROSE = 1, MODE_FELL = 2, ARMY_SIZE = 22, ARMY_TYPE = 4, ARMY_OWNER = 5, HERO = 0x1c };
enum { POOR = 100, RICH = 0xaf0, MANY_HEROES = 5 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

/* One of `sides` consecutive samples from `first`. */
static int16_t pick(int16_t sides, int16_t first)
{
    return (int16_t)(W2D_CALL(w2d_l22_b_dice)(1, sides, -1) + first);
}

/* Standing fell below the band (table ae5a:07b6, keyed by the new band + 5); band 25 says nothing. */
static int fellComment(int16_t key, int16_t *speech)
{
    int16_t first;

    switch (key) {
    case 5: first = 0x12; break;
    case 10: first = 0x13; break;
    case 15: first = 0x14; break;
    case 20: first = 0x15; break;
    case 25: first = 0x16; break;
    case 30: return 0;
    default: first = 0x17; break;
    }
    *speech = pick(1, first);
    return 1;
}

/* Standing rose past the band (table ae5a:079a, keyed by the new band). */
static int roseComment(int16_t key, int16_t *speech)
{
    switch (key) {
    case 10: *speech = pick(1, 0x20); break;
    case 15: *speech = pick(1, 0x21); break;
    case 20: *speech = pick(1, 0x22); break;
    case 25: *speech = pick(1, 0x23); break;
    case 30: *speech = pick(1, 0x24); break;
    case 35: *speech = pick(1, 0x25); break;
    default: *speech = pick(2, 0x1e); break;
    }
    return 1;
}

/* Every seventh turn: gold first, then heroes, else a one-in-three remark. */
static int turnComment(const uint8_t *game, int16_t side, int16_t heroes, int16_t *speech)
{
    int16_t gold;

    if (W2D_CALL(w2d_l22_b_turn)() % 7 != 0)
        return 0;
    gold = rd16(game, (uint16_t)(SIDE_GOLD + SIDE_RECORD * side));
    if (gold < POOR)
        *speech = pick(1, 0xc);
    else if (gold > RICH)
        *speech = pick(2, 0xd);
    else if (heroes <= 0)
        *speech = pick(1, 0x10);
    else if (heroes >= MANY_HEROES)
        *speech = pick(1, 0x11);
    else if (W2D_CALL(w2d_l22_b_dice)(1, 3, 0) == 1)
        *speech = pick(4, 0x18);
    else
        return 0;
    return 1;
}

/* Kind 5: the current side's standing (below 40) against its band, else the seventh-turn remarks. */
static int turnStartComment(uint8_t *game, const uint8_t *standing, const uint8_t *armies, int16_t *speech)
{
    int16_t side = rd16(game, SIDE);
    int16_t level = rd16(standing, (uint16_t)(2 * side));
    uint16_t army = (uint16_t)rd16(game, ARMY_COUNT);
    uint8_t *mode = game + (uint16_t)(BAND_MODE + side);
    uint8_t *band = game + (uint16_t)(BAND_LEVEL + side);
    int16_t heroes = 0;
    int16_t step;

    if (level >= TOP_STANDING)
        return 0;
    while (army-- != 0) {
        const uint8_t *record = armies + (uint16_t)(army * ARMY_SIZE);
        if (record[ARMY_TYPE] == HERO && (int8_t)record[ARMY_OWNER] == side)
            heroes++;
    }
    step = (int16_t)(level / BAND * BAND);
    if ((int8_t)*band > level) {
        *mode = MODE_FELL;
        *band = (uint8_t)step;
        return fellComment((int16_t)(step + BAND), speech);
    }
    if ((int8_t)*band + BAND <= level) {
        *mode = MODE_ROSE;
        *band = (uint8_t)step;
        return roseComment(step, speech);
    }
    return turnComment(game, side, heroes, speech);
}

/* 2.2.4 ae5a:01db: speaks a comment in dialog 0x31 and moves the speaker's mouth every 40 ticks while it plays. */
void w2d_playVoiceComment(int16_t kind, const uint8_t *voicesOff, const uint8_t *voiceReady, uint8_t *game,
                          const uint8_t *standing, const uint8_t *armies)
{
    static const int16_t mouth[4] = {0x4e, 0x7d, 0x4e, 0x1f};
    int16_t speech = 0;
    int16_t ticks;
    int16_t frame;

    if (*voicesOff != 0 || *voiceReady == 0)
        return;
    if (kind == KIND_TURN_START) {
        if (!turnStartComment(game, standing, armies, &speech))
            return;
        if (W2D_CALL(w2d_l22_b_turn)() == 1)
            return;
    }
    W2D_CALL(w2d_l22_b_refresh)();
    W2D_CALL(w2d_l22_b_openDialog)(DIALOG, HANDLER(0x61), HANDLER(0x66), HANDLER(0x52), HANDLER(0x57), HANDLER(0x5c));
    switch (kind) {
    case 1: W2D_CALL(w2d_l22_b_playDigi)(pick(1, 0xb)); break;
    case 2: W2D_CALL(w2d_l22_b_playDigi)(pick(1, 0xf)); break;
    case 4: W2D_CALL(w2d_l22_b_playDigi)(pick(1, 0x1d)); break;
    case KIND_TURN_START: W2D_CALL(w2d_l22_b_playDigi)(speech); break;
    default: break;
    }
    ticks = W2D_CALL(w2d_l22_b_dice)(1, 30, 10);
    while (W2D_CALL(w2d_l22_b_isDigiOn)()) {
        W2D_CALL(w2d_l22_b_wait)(1);
        W2D_CALL(w2d_l22_b_poll)();
        ticks++;
        if (ticks > MOUTH_TICKS) {
            ticks = 0;
            for (frame = 0; frame < 4; frame++) {
                W2D_CALL(w2d_l22_b_blit)(0x64, 0, mouth[frame], 0x9b, 0x2f, 0x4e, 0xf6);
                W2D_CALL(w2d_l22_b_wait)(2);
                W2D_CALL(w2d_l22_b_poll)();
            }
        }
    }
    W2D_CALL(w2d_l22_b_wait)(10);
    W2D_CALL(w2d_l22_b_closeDialog)();
}

/* 2.2.4 ae5a:08c5. */
void w2d_voiceCommentLegal(void)
{
    W2D_CALL(w2d_l22_b_refresh)();
}

/* 2.2.4 ae5a:08cf: key 0xf1 captures the screen; the answer is always 0. */
int16_t w2d_voiceCommentEvent(const int16_t *event)
{
    int16_t message = event[1];

    if (event[0] == EVENT_KEY && message == KEY_CAPTURE)
        W2D_CALL(w2d_l22_b_screenCapture)();
    return 0;
}

/* 2.2.4 ae5a:0900. */
void w2d_voiceCommentCursor(void)
{
    W2D_CALL(w2d_l22_b_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 ae5a:090d: the pre/post handler is empty. */
void w2d_voiceCommentPrePost(void)
{
}

/* 2.2.4 ae5a:0912: the draw handler is empty. */
void w2d_voiceCommentDraw(void)
{
}
