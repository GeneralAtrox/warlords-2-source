#include "map_anim_cursor.h"

/* Tables in the order the original lays them out from DS 0x44f2. */
enum { DELAY = 0, PHASE = 21, KIND = 42, ROW_Y = 63, ROW_X = 84 };

void w2c_resetMapAnimCounter(int16_t *ticks)
{
    *ticks = 0;
}

void w2c_startMapCursorAnim(W2cCursorAnim *anim, int16_t x, int16_t y, int16_t kind, int16_t frame)
{
    anim->x = x;
    anim->y = y;
    anim->kind = kind;
    anim->frame = frame;
}

void w2c_clearAmbientMapAnims(int16_t *count, int16_t *tables)
{
    if (*count == 0)
        return;
    *count = 0;
    for (int i = W2C_AMBIENT_ROWS; i-- > 0;) {
        tables[DELAY + i] = 0;
        tables[PHASE + i] = 0;
        tables[KIND + i] = 0;
        tables[ROW_Y + i] = 0;
        tables[ROW_X + i] = 0;
    }
}

void w2c_registerAmbientMapAnim(int16_t *count, int16_t *tables, int16_t x, int16_t y, int16_t kind,
                                int16_t delay, W2cDiceFn dice, void *context)
{
    int n = *count;
    if (n >= W2C_AMBIENT_MAX)
        return;
    tables[ROW_X + n] = x;
    tables[ROW_Y + n] = y;
    tables[KIND + n] = kind;
    tables[PHASE + n] = dice(context, 1, 3, -1);
    tables[DELAY + n] = delay;
    *count = (int16_t)(n + 1);
}

int16_t w2c_isTileInTacticalViewport(const W2cViewBounds *view, int16_t x, int16_t y)
{
    return x >= view->left && x <= view->right && y >= view->top && y <= view->bottom;
}

void w2c_dirtyAllTacticalSquares(uint8_t *squares, uint8_t *picture_squares, int16_t *redraw_all)
{
    *redraw_all = 1;
    for (int i = 0; i < W2C_VIEW_SQUARES; ++i) {
        picture_squares[i * W2C_VIEW_RECORD] &= 0x1f;
        picture_squares[i * W2C_VIEW_RECORD + 1] = 0;
        squares[i * W2C_VIEW_RECORD] &= 0x1f;
        squares[i * W2C_VIEW_RECORD + 1] = 0;
    }
}
