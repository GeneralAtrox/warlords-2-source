#include "dlane8_ui.h"

void w2d_restoreScreenRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *bands)
{
    int band, menu;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (right > 639) right = 639;
    if (bottom > 479) bottom = 479;
    menu = y < W2D_CALL(w2d_l8_menuHeight)();
    for (band = 0; band < 5; ++band) {
        int top = band * 100;
        int limit = band == 4 ? 479 : top + 99;
        if (top <= y && y <= limit && bands[band]) {
            int16_t height = (int16_t)(bottom - y + 1);
            int16_t row = (int16_t)(y % 100);
            if (height > 100 - row) height = (int16_t)(100 - row);
            W2D_CALL(w2d_l8_blit)(bands[band], x, row, (int16_t)(right - x + 1), height, x, y);
            y = (int16_t)(y + height);
            if (bottom < y) break;
        }
    }
    if (menu) W2D_CALL(w2d_l8_menuBar)(1);
}

void w2d_closeSageScreen(uint8_t *active, uint32_t *callback, uint8_t *screen, int16_t *focus)
{
    if (!*active) return;
    if (*active && *callback && (screen[16] & 4)) W2D_CALL(w2d_l8_phase)(4);
    W2D_CALL(w2d_l8_commitEdit)();
    W2D_CALL(w2d_l8_cancelEdit)();
    W2D_CALL(w2d_l8_closeLists)();
    if (*active && *callback && (screen[16] & 8)) W2D_CALL(w2d_l8_phase)(8);
    *callback = 0;
    *active = 0;
    *focus = 0;
}

int16_t w2d_openSageScreen(int16_t id, uint32_t phase, uint32_t event, uint32_t draw, uint32_t ready, uint32_t close, uint8_t *active, uint32_t *callback, uint8_t *screen, int16_t *focus, int16_t *kind, uint8_t *saved, uint32_t *handlers, int16_t *offset)
{
    int16_t result;
    if (!W2D_CALL(w2d_l8_screenData)(12, id, screen)) return 20;
    if (*active && *callback && (screen[16] & 4)) W2D_CALL(w2d_l8_phase)(4);
    if (*active && *callback && (screen[16] & 8)) W2D_CALL(w2d_l8_phase)(8);
    *callback = phase;
    *active = 1;
    if (*callback && (screen[16] & 1)) W2D_CALL(w2d_l8_phase)(1);
    if (lane8Word(screen + 12)) {
        W2D_CALL(w2d_l8_loadMenu)(lane8Word(screen + 12));
        W2D_CALL(w2d_l8_selectMenu)(0);
    }
    W2D_CALL(w2d_l8_restore)(0, 0, 639, 479);
    result = W2D_CALL(w2d_l8_openView)(lane8Word(screen + 14), event, draw, ready, close);
    if (!result) {
        W2D_CALL(w2d_l8_cancelEdit)();
        *kind = 12;
        memcpy(saved, screen, 26);
        handlers[0] = phase;
        handlers[1] = event;
        handlers[2] = draw;
        handlers[3] = ready;
        handlers[4] = close;
        offset[0] = 0;
        offset[1] = 0;
        if (*active && *callback && (screen[16] & 2)) W2D_CALL(w2d_l8_phase)(2);
        *focus = 0;
    }
    return result;
}

void w2d_resumeSageScreen(int16_t *depth, uint8_t *screen, uint8_t *saved, uint32_t *handlers, uint32_t *callback, uint32_t *current, int16_t *origin)
{
    --*depth;
    memcpy(screen, saved, 26);
    *callback = handlers[0];
    current[2] = handlers[1];
    current[1] = handlers[3];
    current[0] = handlers[2];
    current[3] = handlers[4];
    origin[0] = 0;
    origin[1] = 0;
    W2D_CALL(w2d_l8_restoreView)();
    W2D_CALL(w2d_l8_notifyView)();
    if (*callback && (screen[16] & 16)) W2D_CALL(w2d_l8_phase)(16);
}
