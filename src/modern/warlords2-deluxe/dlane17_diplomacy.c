#include "dlane17.h"
#include "dlane16_terrain.h"

static void drawLines(int16_t color, int16_t x, int16_t y, int16_t top)
{
    W2D_CALL(w2d_l17_color)(color);
    W2D_CALL(w2d_l17_vertical)((int16_t)(x - 32), y, 233);
    for (int i = 0; i < 9; ++i)
        W2D_CALL(w2d_l17_vertical)((int16_t)(x + i * 32), top, 262);
    W2D_CALL(w2d_l17_horizontal)(x, (int16_t)(y - 29), 257);
    for (int i = 0; i < 9; ++i)
        W2D_CALL(w2d_l17_horizontal)((int16_t)(x - 32), (int16_t)(y + i * 29), 289);
}

void w2d_drawDiplomacyReport(const int16_t *opened, const int16_t *file, const int16_t *active,
    const uint8_t *relations, uint8_t *summary)
{
    uint32_t label;
    if (!*opened)
        W2D_CALL(w2d_l17_openDialog)(28, 0x4375006b, 0x43750070, 0x4375005c, 0x43750061, 0x43750066);
    W2D_CALL(w2d_l17_setLabel)(1, W2D_CALL(w2d_l17_text)(*file, 108, 0));
    drawLines(40, 60, 80, 50);
    drawLines(35, 58, 78, 49);
    drawLines(1, 59, 79, 50);
    for (int16_t i = 0; i < 8; ++i) {
        if (!active[i]) continue;
        W2D_CALL(w2d_l17_banner)(i, 2, 0, (int16_t)(67 + 32 * i), 57);
        W2D_CALL(w2d_l17_banner)(i, 2, 0, 35, (int16_t)(86 + 29 * i));
    }
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            int16_t x = (int16_t)(61 + i * 32), y = (int16_t)(81 + j * 29);
            int status = relations[8 * i + j] & 3;
            if (i == j)
                W2D_CALL(w2d_l17_blit)(181, 150, 92, 30, 26, x, y);
            else if (active[i] && active[j]) {
                if (status == 2)
                    W2D_CALL(w2d_l17_blit)(181, 179, 92, 30, 26, x, (int16_t)(y + 1));
                else if (!status)
                    W2D_CALL(w2d_l17_blit)(181, 120, 93, 30, 26, x, (int16_t)(y + 1));
            }
        }
    }
    W2D_CALL(w2d_l17_shadow)(330, 49, 492, 313, 35, 40);
    W2D_CALL(w2d_l17_color)(1);
    W2D_CALL(w2d_l17_rect)(331, 50, 491, 312);
    label = W2D_CALL(w2d_l17_text)(*file, 110, 0);
    W2D_CALL(w2d_l17_drawText)(3, 411, 56, label, 127, 35, 40, 32, 1);
    W2D_CALL(w2d_l17_dipSummary)(summary, summary + 2, summary + 18);
    for (int i = 0; i < rmWord(summary); ++i) {
        int16_t y = (int16_t)(86 + i * 29);
        W2D_CALL(w2d_l17_banner)(rmWord(summary + 2 + 2 * i), 2, 0, 339, y);
        label = W2D_CALL(w2d_l17_text)(*file, 107, rmWord(summary + 18 + 2 * i));
        W2D_CALL(w2d_l17_drawText)(3, 371, y, label, 127, 35, 40, 32, 0);
    }
    memset(summary, 0, 34);
    W2D_CALL(w2d_l17_button)(3, 0);
    W2D_CALL(w2d_l17_refresh)();
}
