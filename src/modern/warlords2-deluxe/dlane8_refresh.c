#include "dlane8_ui.h"

int16_t w2d_xRefresh(uint8_t *dirty)
{
    W2D_CALL(w2d_l8_paintPrims)();
    W2D_CALL(w2d_l8_paintButtons)();
    W2D_CALL(w2d_l8_paintLabels)();
    W2D_CALL(w2d_l8_paintStrvs)();
    W2D_CALL(w2d_l8_paintStres)();
    W2D_CALL(w2d_l8_paintIcons)();
    W2D_CALL(w2d_l8_paintAreas)();
    W2D_CALL(w2d_l8_paintLists)();
    W2D_CALL(w2d_l8_paintBars)();
    *dirty = 0;
    return 0;
}

int16_t w2d_refreshWholeScreen(int16_t *depth, int16_t *extent, uint8_t *dirty)
{
    if (*depth) W2D_CALL(w2d_l8_dialog)(0, 0, (int16_t)(extent[0] - 1), (int16_t)(extent[1] - 1));
    else W2D_CALL(w2d_l8_restore)(0, 0, 639, 479);
    W2D_CALL(w2d_l8_allPrims)();
    W2D_CALL(w2d_l8_allButtons)();
    W2D_CALL(w2d_l8_allLabels)();
    W2D_CALL(w2d_l8_allStrvs)();
    W2D_CALL(w2d_l8_allStres)();
    W2D_CALL(w2d_l8_allIcons)();
    W2D_CALL(w2d_l8_allAreas)();
    W2D_CALL(w2d_l8_allBars)();
    W2D_CALL(w2d_l8_allLists)();
    return w2d_xRefresh(dirty);
}

int16_t w2d_refreshScreenRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *depth, uint8_t *dirty)
{
    if (*depth) W2D_CALL(w2d_l8_dialog)(x, y, right, bottom);
    else W2D_CALL(w2d_l8_restore)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markPrims)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markButtons)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markLabels)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markStrvs)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markStres)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markIcons)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markAreas)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markBars)(x, y, right, bottom);
    W2D_CALL(w2d_l8_markLists)(x, y, right, bottom);
    /* The rectangle path marks icons but omits the icon refresh pass. */
    W2D_CALL(w2d_l8_paintPrims)();
    W2D_CALL(w2d_l8_paintButtons)();
    W2D_CALL(w2d_l8_paintLabels)();
    W2D_CALL(w2d_l8_paintStrvs)();
    W2D_CALL(w2d_l8_paintStres)();
    W2D_CALL(w2d_l8_paintAreas)();
    W2D_CALL(w2d_l8_paintLists)();
    W2D_CALL(w2d_l8_paintBars)();
    *dirty = 0;
    return 0;
}
