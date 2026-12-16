#include "lane6_combat2.h"
#include "lane6_bv_local.h"

/* The combat summaries and the military advisor dialog (67cc, WARLORD2.EXE 1.02). W3 0.10b: War3/Combat.cpp, Advisor.cpp. */

enum { VIEW_TOP = 0, VIEW_LEFT = 2, VIEW_SCROLL_X = 8, VIEW_SCROLL_Y = 10 };

/* The screen driver's blit, called through the pointer at ds:0x69c8: the picture's part in rect, drawn at
   (across, down) over the saved copy. */
static void blitPart(const int16_t *rect, int across, int down)
{
    W2C_CALL(w2c_l6BvBlit)(L6_DS(0x5731), rect[0], rect[1], rect[2], rect[3], L6_DS(0x6795), (int16_t)across,
                           (int16_t)down, L6_DS(0x56f6), rect[0], rect[1]);
}

/* The whole map plane frame, drawn when a summary has been shown. */
static void frameWholePlane(void)
{
    union {
        uint64_t whole;
        int16_t word[4];
    } plane;
    W2C_CALL(w2c_l6BvRect)(&plane.whole, 0, 0, 0x168, 0x168);
    W2C_CALL(w2c_l6BvBox)(L6_DS(0x6795), &plane.whole, 0x10, 0x1e);
}

void w2c_presentObservedCombatSummary(int16_t x, int16_t y, int16_t index, const uint8_t *view, const uint8_t *frames)
{
    int16_t rect[4];
    W2C_CALL(w2c_l6BvView)(l6_word(view, VIEW_SCROLL_X), l6_word(view, VIEW_SCROLL_Y));
    W2C_CALL(w2c_l6BvPlane)();
    W2C_CALL(w2c_l6LoadPicture)(0xb);
    for (int i = 0; i < 4; ++i) rect[i] = l6_word(frames, 8 * index + 2 * i);
    blitPart(rect, (int16_t)((x - l6_word(view, VIEW_LEFT)) * 0x28), (int16_t)((y - l6_word(view, VIEW_TOP)) * 0x28));
    frameWholePlane();
    W2C_CALL(w2c_l6BvPlaneEnd)();
}

void w2c_openMilitaryAdvisorDialog(int16_t side, int16_t target, const uint8_t *advisor, uint8_t *menu_locked)
{
    union {
        uint64_t whole;
        int16_t word[4];
    } picture;
    uint32_t corner;
    int16_t wins;
    if (l6_word(advisor, 0) == 0) return;
    W2C_CALL(w2c_l6MouseHide)();
    W2C_CALL(w2c_l6DialogOpen)(0xc);
    W2C_CALL(w2c_l6Font)(1, 0xf, 0, 3);
    W2C_CALL(w2c_l6TextCentred)(0x140, 0x43, W2C_CALL(w2c_l6Text)(0x7b, 0));
    W2C_CALL(w2c_l6UseScreen)(0x19);
    l6_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l6BvRect)(&picture.whole, 0, 0, 0x80, 0x82);
    W2C_CALL(w2c_l6BvPoint)(&corner, 0x100, 0x75);
    W2C_CALL(w2c_l6Part)(0x30, picture.word[0], picture.word[1], picture.word[2], picture.word[3], (int16_t)corner,
                         (int16_t)(corner >> 16));
    W2C_CALL(w2c_l6SetLook)(0x1a8, 1);
    wins = W2C_CALL(w2c_l6BvAdvisorSim)(side, target);
    W2C_CALL(w2c_l6Font)(2, 0xf, 0, 3);
    W2C_CALL(w2c_l6TextCentred)(0x140, 0x102, W2C_CALL(w2c_l6Text)(0x7c, -1));
    W2C_CALL(w2c_l6TextCentred)(0x140, 0x116, W2C_CALL(w2c_l6Text)(0x7d, -1));
    W2C_CALL(w2c_l6TextCentred)(0x140, 0x12a, W2C_CALL(w2c_l6Text)(0x7e, wins));
    W2C_CALL(w2c_l6MouseShow)();
}

/* How many sides in play are human: two or more of them make the summaries show only to the side to move. */
static int humanSides(const uint8_t *scn)
{
    int humans = 0;
    for (int side = 0; side < 8; ++side)
        if (l6_word(scn, 0x137 + 2 * side) != 0 && l6_word(scn, 0xd0 + 2 * side) == 0) ++humans;
    return humans;
}

/* Fits the frame of the fight to the map view's edge: the first and last column and row are cut to the tile's part. */
static void trimFrame(int16_t *rect, const uint8_t *scn, int x, int y)
{
    if (l6_word(scn, 0x177) == x) {
        rect[0] = (int16_t)(rect[0] + 0x28);
        rect[2] = (int16_t)(rect[2] - 0x30);
    }
    if (l6_word(scn, 0x17b) == x) rect[2] = (int16_t)(rect[2] - 0x30);
    if (l6_word(scn, 0x175) == y) {
        rect[1] = (int16_t)(rect[1] + 0x28);
        rect[3] = (int16_t)(rect[3] - 0x28);
    }
    if (l6_word(scn, 0x179) == y) rect[3] = (int16_t)(rect[3] - 0x28);
}

void w2c_presentPreCombatSummary(int16_t x, int16_t y, int16_t draw, const uint8_t *scn, const uint8_t *seen,
                                 const uint8_t *shown, const uint8_t *frame)
{
    int side = l6_word(scn, 0x110);
    int sideType = l6_word(scn, 0xd0 + 2 * side);
    int moving = l6_word(scn, 0x124);
    if (humanSides(scn) > 1 && moving != 0 && sideType == 1) return;
    if (moving != 0 && l6_word(shown, 0) != 0 && (seen[y * 0x70 + x] & 0x80) == 0) return;
    W2C_CALL(w2c_l6BvView)(l6_word(scn, 0x17d), l6_word(scn, 0x17f));
    W2C_CALL(w2c_l6BvPlane)();
    if (draw != 0) {
        int16_t rect[4];
        int across = (x - l6_word(scn, 0x177)) * 0x28;
        int down = (y - l6_word(scn, 0x175)) * 0x28;
        W2C_CALL(w2c_l6LoadPicture)(0xb);
        for (int i = 0; i < 4; ++i) rect[i] = l6_word(frame, 2 * i);
        trimFrame(rect, scn, x, y);
        blitPart(rect, across - (l6_word(scn, 0x177) == x ? 0 : 0x28), down - (l6_word(scn, 0x175) == y ? 0 : 0x28));
    }
    W2C_CALL(w2c_l6MouseHide)();
    frameWholePlane();
    if (sideType == 0 && draw != 0) W2C_CALL(w2c_l6BvSoundWar)();
    W2C_CALL(w2c_l6MouseShow)();
    if (draw != 0) W2C_CALL(w2c_l6BvPlaneEnd)();
}
