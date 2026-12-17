#include "dlane3_anim.h"
#include "dlane3_calls.h"

enum { ANIM_KIND = 0, ANIM_FRAME = 2, ANIM_X = 4, ANIM_Y = 6 };
/* The ambient animations are five tables of 21 words, one after the other. */
enum { AMBIENT = 21, AMBIENT_DELAY = 0, AMBIENT_PHASE = 42, AMBIENT_KIND = 84, AMBIENT_Y = 126, AMBIENT_X = 168 };

void w2d_resetMapAnimCounter(uint8_t *ticks)
{
    l3_put(ticks, 0, 0);
}

void w2d_startMapCursorAnim(int16_t x, int16_t y, int16_t kind, int16_t frame, uint8_t *anim)
{
    l3_put(anim, ANIM_X, x);
    l3_put(anim, ANIM_Y, y);
    l3_put(anim, ANIM_KIND, kind);
    l3_put(anim, ANIM_FRAME, frame);
}

void w2d_stopMapCursorAnim(uint8_t *anim)
{
    if (l3_word(anim, ANIM_KIND)) W2D_CALL(w2d_l3_redrawTile)(l3_word(anim, ANIM_X), l3_word(anim, ANIM_Y));
    l3_put(anim, ANIM_KIND, 0);
}

void w2d_blinkMapCursorArmy(const uint8_t *anim, const uint8_t *army, const uint8_t *state)
{
    if (l3_word(anim, ANIM_KIND))
        for (int step = 3; step >= 0; step--) w2d_drawMapCursorArmy(anim, army, state);
}

void w2d_clearAmbientMapAnims(uint8_t *count, uint8_t *tables)
{
    if (!l3_word(count, 0)) return;
    l3_put(count, 0, 0);
    for (int k = 0; k < 5 * AMBIENT; k++) l3_put(tables, 2 * k, 0);
}

void w2d_registerAmbientMapAnim(int16_t x, int16_t y, int16_t kind, int16_t delay, uint8_t *count, uint8_t *tables)
{
    int16_t n = l3_word(count, 0);
    if (n > AMBIENT) return;
    l3_put(tables, AMBIENT_X + 2 * n, x);
    l3_put(tables, AMBIENT_Y + 2 * n, y);
    l3_put(tables, AMBIENT_KIND + 2 * n, kind);
    l3_put(tables, AMBIENT_PHASE + 2 * n, W2D_CALL(w2d_l3_dice)(1, 3, -1));
    l3_put(tables, AMBIENT_DELAY + 2 * n, delay);
    l3_put(count, 0, n + 1);
}

/* The picture in the army sheets: a boat for an army at sea, and the second hero for a hero of that kind. */
static int army_picture(const uint8_t *army, const uint8_t *state)
{
    int kind = l3_word(army, 12) & 0x1000 ? 5 : (int8_t)army[4];
    return kind == 0x1c && l3_word(state, 0x593 + 2 * (int8_t)army[10]) == 1 ? kind + 1 : kind;
}

void w2d_drawMapCursorArmy(const uint8_t *anim, const uint8_t *army, const uint8_t *state)
{
    int16_t x = l3_word(anim, ANIM_X), y = l3_word(anim, ANIM_Y);
    if (!W2D_CALL(w2d_l3_inView)(x, y)) return;
    x = (int16_t)((x - l3_word(state, 0x177)) * 40 + 24);
    y = (int16_t)((y - l3_word(state, 0x175)) * 40 + 37);
    int picture = army_picture(army, state);
    W2D_CALL(w2d_l3_sprite)(0x6f, 0x220, 0, 32, 30, x, y);
    W2D_CALL(w2d_l3_sprite)((int16_t)((int8_t)army[5] + 0x7a), (int16_t)(picture % 16 * 32),
        (int16_t)(picture / 16 * 30), 32, 29, x, y);
}

void w2d_drawArmyOnPanel(int16_t shade, int16_t x, int16_t y, const uint8_t *army, const uint8_t *state)
{
    int picture = army_picture(army, state);
    int16_t sheet = (int16_t)((int8_t)army[5] + 0x7a), left = (int16_t)(picture % 16 * 32),
            top = (int16_t)(picture / 16 * 30);
    x = (int16_t)(x * 40 + 8);
    y = (int16_t)(y * 40 + 7);
    if (shade == 0) {
        W2D_CALL(w2d_l3_sprite)(0x6f, 0x220, 0, 32, 30, x, y);
        W2D_CALL(w2d_l3_sprite)(sheet, left, top, 32, 29, x, y);
    } else {
        W2D_CALL(w2d_l3_shadedSprite)(0x6f, 0x220, 0, 32, 30, shade, x, y);
        W2D_CALL(w2d_l3_shadedSprite)(sheet, left, top, 32, 29, shade, x, y);
    }
}
