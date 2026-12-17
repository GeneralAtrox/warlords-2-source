#include "dlane25_f.h"

/* The text stream's window (Deluxe 2.2.4 segment bf0b). The record keeps its window x, y, width and height at
   0x104..0x10a; the writer's left and right edges at 0x10c/0x10e, its row at 0x114, the marks 0x110/0x112. */

enum { RECT_X = 0, RECT_Y = 2, RECT_WIDTH = 4, RECT_HEIGHT = 6 };

/* The writer back at the window's top left: row, marks, left and right edges. */
static void home_writer(uint8_t *box)
{
    const int16_t x = l25f_rd16(box, L25F_RECT + RECT_X);
    l25f_wr16(box, L25F_ROW, l25f_rd16(box, L25F_RECT + RECT_Y));
    l25f_wr16(box, L25F_MARK, -1);
    l25f_wr16(box, L25F_MARK + 2, -1);
    l25f_wr16(box, L25F_LEFT, x);
    l25f_wr16(box, L25F_RIGHT, (int16_t)(x + l25f_rd16(box, L25F_RECT + RECT_WIDTH) - 1));
}

/* 2.2.4 bf0b:049e: places a stream's window: the default window (ds:0x6cd4 x, y, width, height) becomes the
   given one and so does the stream's; the writer goes home and its word and line flags clear. */
void w2d_placeTextStream(uint8_t *box, int16_t x, int16_t y, int16_t width, int16_t height, int16_t *rect)
{
    rect[0] = x;
    rect[1] = y;
    rect[2] = width;
    rect[3] = height;
    for (unsigned k = 0; k < 4; k++)
        l25f_wr16(box, L25F_RECT + 2 * k, rect[k]);
    home_writer(box);
    box[L25F_WORD] = 0;
    box[L25F_LINE] = 0;
}

/* 2.2.4 bf0b:0512: rewinds the writer: home, column, word and line flags and the line count cleared. */
void w2d_rewindTextStream(uint8_t *box)
{
    home_writer(box);
    box[L25F_COLUMN] = 0;
    box[L25F_WORD] = 0;
    box[L25F_LINE] = 0;
    l25f_wr16(box, L25F_COUNT, 0);
}

/* 2.2.4 bf0b:0560: the same without clearing the column flag. */
void w2d_homeTextStream(uint8_t *box)
{
    home_writer(box);
    box[L25F_WORD] = 0;
    box[L25F_LINE] = 0;
    l25f_wr16(box, L25F_COUNT, 0);
}

/* 2.2.4 bf0b:05a8: the writer's row. */
int16_t w2d_textStreamRow(const uint8_t *box)
{
    return l25f_rd16(box, L25F_ROW);
}
