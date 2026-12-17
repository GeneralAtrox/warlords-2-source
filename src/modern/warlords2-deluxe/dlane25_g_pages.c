#include "dlane25_g.h"
#include "dlane25_g_calls.h"

/* Paging the formatted text box of Deluxe 2.2.4 segment bf0b: a page is laid out line by line by
   bf0b:05b5 (0 more on this page, 1 the page is full, anything else the text has ended); 0512 clears the
   lines, 0560 starts a page. */

enum { LINE_MORE = 0, LINE_PAGE_FULL = 1, JUSTIFIED = 2 };

static uint16_t rd16(const uint8_t *block, unsigned at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, unsigned at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* Back to the start of the text: a file is sought to 0, held or far text has its index cleared. */
static void rewind_text(uint8_t *box)
{
    switch ((int8_t)box[L25G_SOURCE]) {
    case 0:
    case 2:
    case 3:
    case 4:
        W2D_CALL(w2d_l25_g_fileSeek)((int16_t)rd16(box, L25G_FILE), 0, 0);
        break;
    case L25G_SOURCE_HELD:
        wr16(box, L25G_HELD_INDEX, 0);
        break;
    case L25G_SOURCE_FAR:
        wr16(box, L25G_FAR_INDEX, 0);
        break;
    default:
        break;
    }
}

/* Lays out lines until bf0b:05b5 says the page is done; returns its answer. */
static int16_t finish_page(uint8_t *box)
{
    int16_t line;
    do
        line = (int8_t)W2D_CALL(w2d_l25_g_layoutLine)(box);
    while (line == LINE_MORE);
    return line;
}

/* 2.2.4 bf0b:1535: counts the pages by laying out the whole text with drawing off. */
int16_t w2d_countTextPages(uint8_t *box, uint8_t *drawing)
{
    int16_t pages = 0, line;
    rewind_text(box);
    *drawing = 0;
    W2D_CALL(w2d_l25_g_clearLines)(box);
    do {
        W2D_CALL(w2d_l25_g_startPage)(box);
        line = finish_page(box);
        ++pages;
    } while (line == LINE_PAGE_FULL);
    *drawing = 1;
    return pages;
}

/* 2.2.4 bf0b:15c5: back to page 0 and the page count (bf0b:1535) kept at 0x157 and returned. */
int16_t w2d_restartTextPages(uint8_t *box)
{
    int16_t pages;
    rewind_text(box);
    wr16(box, L25G_PAGE, 0);
    pages = W2D_CALL(w2d_l25_g_countPages)(box);
    wr16(box, L25G_PAGES, (uint16_t)pages);
    return pages;
}

/* 2.2.4 bf0b:1639: draws the current page: the pages before it are laid out with drawing off; page 0
   starts from the first font and colours, justified, with no extra spacing. */
void w2d_drawTextPage(uint8_t *box, uint8_t *drawing)
{
    rewind_text(box);
    *drawing = 0;
    W2D_CALL(w2d_l25_g_clearLines)(box);
    for (int16_t page = 0; page < (int16_t)rd16(box, L25G_PAGE); ++page) {
        W2D_CALL(w2d_l25_g_startPage)(box);
        finish_page(box);
    }
    *drawing = 1;
    if (rd16(box, L25G_PAGE) == 0) {
        box[L25G_ALIGN] = JUSTIFIED;
        box[L25G_SPACING] = 0;
        wr16(box, L25G_FONT, rd16(box, L25G_FIRST_FONT));
        for (unsigned k = 0; k < 8; k += 2)
            wr16(box, L25G_COLOURS + k, rd16(box, L25G_FIRST_COLOURS + k));
    }
    W2D_CALL(w2d_l25_g_startPage)(box);
    finish_page(box);
}

/* Clears the box (one pixel wider on the left and top) by painting it inside a dialog or restoring the
   saved screen, then draws the current page. */
static void redraw_page(uint8_t *box, const int16_t *dialogs)
{
    const int16_t x = (int16_t)rd16(box, L25G_X), y = (int16_t)rd16(box, L25G_Y);
    const int16_t right = (int16_t)(x + rd16(box, L25G_WIDTH)), bottom = (int16_t)(y + rd16(box, L25G_HEIGHT));
    if (*dialogs != 0)
        W2D_CALL(w2d_l25_g_paintRect)((int16_t)(x - 1), (int16_t)(y - 1), right, bottom);
    else
        W2D_CALL(w2d_l25_g_restoreRect)((int16_t)(x - 1), (int16_t)(y - 1), right, bottom);
    W2D_CALL(w2d_l25_g_drawPage)(box);
}

/* 2.2.4 bf0b:1733: the next page, when there is one (16-bit page + 1 below the count). */
void w2d_nextTextPage(uint8_t *box, const int16_t *dialogs)
{
    const int16_t page = (int16_t)rd16(box, L25G_PAGE);
    if ((int16_t)(page + 1) >= (int16_t)rd16(box, L25G_PAGES))
        return;
    wr16(box, L25G_PAGE, (uint16_t)(page + 1));
    redraw_page(box, dialogs);
}

/* 2.2.4 bf0b:17bc: the previous page, when the page is above 0. */
void w2d_previousTextPage(uint8_t *box, const int16_t *dialogs)
{
    const int16_t page = (int16_t)rd16(box, L25G_PAGE);
    if (page - 1 < 0)
        return;
    wr16(box, L25G_PAGE, (uint16_t)(page - 1));
    redraw_page(box, dialogs);
}
