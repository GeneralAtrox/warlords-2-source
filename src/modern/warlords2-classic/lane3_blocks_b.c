#include "lane3_blocks.h"

#include <string.h>

#include "army_stack_dialogs.h"
#include "block_hooks.h"
#include "map_anim_cursor.h"

/* Block forms of the Lane 3 map and army rules (comparison library only). Hooks
 * defined elsewhere: dice 7ecb:02bf (pilot_r.c), map_distance 1a8b:0acc
 * (pilot_aa3h.c), 8611:15ff (pilot_ab5.c). */
W2C_CALLEE(int16_t, w2c_diceBlocks, (int16_t count, int16_t faces, int16_t adjustment));
W2C_CALLEE(int16_t, w2c_mapDistanceBlocksaa3, (int16_t x1, int16_t y1, int16_t x2, int16_t y2));
W2C_CALLEE(int16_t, w2c_cityVisibleAb5, (int16_t mode, int16_t x, int16_t y));
W2C_CALLEE_HOOK(int16_t, w2c_armyIndexOriginal, (const uint8_t *army))

enum { ITEMS = 0xcfd, SITES = 0x811, SITE_COUNT = 0x80f, SIDE = 0x110, HIDDEN_MAP = 0x124, VIEW = 0x175 };

static int16_t word_at(const uint8_t *p)
{
    return (int16_t)(p[0] | p[1] << 8);
}

static void set_word(uint8_t *p, int16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((uint16_t)value >> 8);
}

static void words_in(int16_t *to, const uint8_t *from, int count)
{
    for (int i = 0; i < count; ++i)
        to[i] = word_at(from + 2 * i);
}

static void words_out(uint8_t *to, const int16_t *from, int count)
{
    for (int i = 0; i < count; ++i)
        set_word(to + 2 * i, from[i]);
}

void w2c_resetMapAnimCounterBlock(uint8_t *ticks)
{
    int16_t value = word_at(ticks);
    w2c_resetMapAnimCounter(&value);
    set_word(ticks, value);
}

/* anim: DS 0x124c-0x1255 (kind, counter, frame, x, y). */
void w2c_startMapCursorAnimBlock(int16_t x, int16_t y, int16_t kind, int16_t frame, uint8_t *anim)
{
    int16_t w[5];
    W2cCursorAnim a;
    words_in(w, anim, 5);
    a.kind = w[0], a.counter = w[1], a.frame = w[2], a.x = w[3], a.y = w[4];
    w2c_startMapCursorAnim(&a, x, y, kind, frame);
    w[0] = a.kind, w[1] = a.counter, w[2] = a.frame, w[3] = a.x, w[4] = a.y;
    words_out(anim, w, 5);
}

void w2c_clearAmbientMapAnimsBlock(uint8_t *count, uint8_t *tables)
{
    int16_t n = word_at(count), t[W2C_AMBIENT_WORDS];
    words_in(t, tables, W2C_AMBIENT_WORDS);
    w2c_clearAmbientMapAnims(&n, t);
    words_out(tables, t, W2C_AMBIENT_WORDS);
    set_word(count, n);
}

static int16_t dice_original(void *context, int16_t count, int16_t faces, int16_t adjustment)
{
    (void)context;
    return W2C_CALL(w2c_diceBlocks)(count, faces, adjustment);
}

void w2c_registerAmbientMapAnimBlock(int16_t x, int16_t y, int16_t kind, int16_t delay, uint8_t *count,
                                     uint8_t *tables)
{
    int16_t n = word_at(count), t[W2C_AMBIENT_WORDS];
    words_in(t, tables, W2C_AMBIENT_WORDS);
    w2c_registerAmbientMapAnim(&n, t, x, y, kind, delay, dice_original, NULL);
    words_out(tables, t, W2C_AMBIENT_WORDS);
    set_word(count, n);
}

int16_t w2c_isTileInTacticalViewportBlock(int16_t x, int16_t y, const uint8_t *view)
{
    W2cViewBounds v;
    v.top = word_at(view), v.left = word_at(view + 2), v.bottom = word_at(view + 4), v.right = word_at(view + 6);
    return w2c_isTileInTacticalViewport(&v, x, y);
}

void w2c_dirtyAllTacticalSquaresBlock(uint8_t *squares, uint8_t *pictureSquares, uint8_t *redrawAll)
{
    int16_t flag = word_at(redrawAll);
    w2c_dirtyAllTacticalSquares(squares, pictureSquares, &flag);
    set_word(redrawAll, flag);
}

int16_t w2c_countHeroCarriedItemsBlock(const uint8_t *army, const uint8_t *sc, const uint8_t *armies)
{
    (void)armies; /* 1b62:0044 reads them */
    return w2c_countHeroCarriedItems(sc + ITEMS, W2C_CALL(w2c_armyIndexOriginal)(army));
}

int16_t w2c_countTileGroundItemsBlock(const uint8_t *army, const uint8_t *sc, const uint8_t *armies)
{
    (void)armies;
    return w2c_countTileGroundItems(sc + ITEMS, W2C_CALL(w2c_armyIndexOriginal)(army));
}

static int16_t distance_original(void *context, int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    (void)context;
    return W2C_CALL(w2c_mapDistanceBlocksaa3)(x1, y1, x2, y2);
}

static int16_t visible_original(void *context, int16_t mode, int16_t x, int16_t y)
{
    (void)context;
    return W2C_CALL(w2c_cityVisibleAb5)(mode, x, y);
}

int16_t w2c_getNearestSiteAtBlock(int16_t x, int16_t y, int16_t seenOnly, const uint8_t *sc)
{
    static const W2cSiteOps ops = {NULL, distance_original, visible_original};
    W2cSiteSearch s;
    s.sites = sc + SITES;
    s.count = word_at(sc + SITE_COUNT);
    s.side = word_at(sc + SIDE);
    s.hidden_map = word_at(sc + HIDDEN_MAP);
    s.ops = &ops;
    return w2c_getNearestSiteAt(&s, x, y, seenOnly);
}

void w2c_clampPopupCoordsToMapViewBlock(uint8_t *rect, int16_t x, int16_t y)
{
    int16_t r[4];
    words_in(r, rect, 4);
    w2c_clampPopupCoordsToMapView(r, x, y);
    words_out(rect, r, 4);
}
