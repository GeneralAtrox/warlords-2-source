#include "dlane25_b.h"

/* The overview map's view box (Deluxe 2.2.4, segment b980): the 9 x 9 squares the tactical map shows, framed on the
   overview map (two pixels a square from (400, 30)). The overview picture is kept in three pictures, 0x9e, 0x9f and
   0xa0, which the box's background is copied back from. */

enum { LEVELS = 0xd0, ALIVE = 0x137, ORDER = 0x163, HOME = 0x189, SIDE_SIZE = 0x14, SIDES = 8 };
enum { VIEW_TOP = 0x175, VIEW_LEFT = 0x177, VIEW_BOTTOM = 0x179, VIEW_RIGHT = 0x17b, FOCUS_X = 0x17d, FOCUS_Y = 0x17f };
enum { MARGIN = 4, LAST_LEFT = 0x67, LAST_TOP = 0x93, SPAN = 8, STEP = 8, BOX_WIDTH = 0x12, BOX_HEIGHT = 0x13 };
enum { MAP_X = 0x190, MAP_Y = 0x1e, FRAME = 0x12, FRAME_COLOUR = 0xff };
enum { PICTURE_TOP = 0x9e, PICTURE_MIDDLE = 0x9f, PICTURE_BOTTOM = 0xa0, BAND_ROW = 0xe };
enum { MIDDLE_ROW = 0x56, BOTTOM_ROW = 0xba, MIDDLE_Y = 0x82, BOTTOM_Y = 0xe6 };
enum { TOP_END = 0x29, TOP_SPLIT = 0x32, MIDDLE_END = 0x5b, MIDDLE_SPLIT = 0x64 };

/* The view's first square for a centre square: four before it, within 0..last. */
static int16_t view_origin(int16_t centre, int16_t last)
{
    const int origin = centre - MARGIN;
    if (origin <= 0)
        return 0;
    return origin < last ? (int16_t)origin : last;
}

/* One step of the box's slide: at most eight squares toward the target (16-bit differences). */
static int16_t step_toward(int16_t from, int16_t to)
{
    if (from <= to) {
        const int16_t gap = (int16_t)(to - from);
        return (int16_t)(from + (gap < STEP ? gap : STEP));
    }
    const int16_t gap = (int16_t)(from - to);
    return (int16_t)(from - (gap < STEP ? gap : STEP));
}

static const uint8_t *side_home(const uint8_t *game, int16_t side)
{
    return game + (uint16_t)(HOME + SIDE_SIZE * side);
}

/* 2.2.4 b980:0000: sets up the box from the view origin (0x177, 0x175) with its size. The first time (placed clear)
   it moves the box to the home square of the first side in the turn order that is alive and human (else the
   first side's), four squares in from it and kept on the map, and sets placed; after that it only sets ready. */
void w2d_initOverviewBox(const uint8_t *game, int16_t *box, uint8_t *placed, uint8_t *ready)
{
    box[L25B_BOX_LEFT] = l25b_rd16(game, VIEW_LEFT);
    box[L25B_BOX_TOP] = l25b_rd16(game, VIEW_TOP);
    box[L25B_BOX_WIDTH] = BOX_WIDTH;
    box[L25B_BOX_HEIGHT] = BOX_HEIGHT;
    if (*placed) {
        *ready = 1;
        return;
    }
    const uint8_t *home = side_home(game, l25b_rd16(game, ORDER));
    for (int16_t i = 0; i < SIDES; ++i) {
        const int16_t side = l25b_rd16(game, (uint16_t)(ORDER + 2 * i));
        if (l25b_rd16(game, (uint16_t)(ALIVE + 2 * side)) && !l25b_rd16(game, (uint16_t)(LEVELS + 2 * side))) {
            home = side_home(game, side);
            break;
        }
    }
    const int16_t left = view_origin(l25b_rd16(home, 0), LAST_LEFT);
    const int16_t top = view_origin(l25b_rd16(home, 2), LAST_TOP);
    *placed = 1;
    box[L25B_BOX_LEFT] = left;
    box[L25B_BOX_TOP] = top;
}

/* 2.2.4 b980:0136: sets the box up if it is not ready, then clears placed and ready. */
void w2d_resetOverviewBox(uint8_t *placed, uint8_t *ready)
{
    if (!*ready)
        W2D_CALL(w2d_l25_b_initBox)();
    *placed = 0;
    *ready = 0;
}

/* 2.2.4 b980:0152: centres the view on (x, y). A shown box slides there in steps of up to eight squares, erased at
   its old place (b980:0397) and drawn at the new one (b980:052f); a hidden box keeps its place. Then the focus is
   (x, y) and the view runs from four squares before it, kept on the map, for eight squares. */
void w2d_centreOverviewMap(int16_t x, int16_t y, uint8_t *game, int16_t *box, const uint8_t *shown,
    const uint8_t *ready)
{
    if (!*ready)
        W2D_CALL(w2d_l25_b_initBox)();
    int16_t left = box[L25B_BOX_LEFT];
    int16_t top = box[L25B_BOX_TOP];
    const int16_t to_left = view_origin(x, LAST_LEFT);
    const int16_t to_top = view_origin(y, LAST_TOP);
    if (*shown) {
        while (left != to_left || top != to_top) {
            left = step_toward(left, to_left);
            top = step_toward(top, to_top);
            W2D_CALL(w2d_l25_b_eraseBox)(box[L25B_BOX_LEFT], box[L25B_BOX_TOP]);
            box[L25B_BOX_LEFT] = left;
            box[L25B_BOX_TOP] = top;
            W2D_CALL(w2d_l25_b_drawBox)(left, top);
        }
    }
    l25b_wr16(game, FOCUS_X, x);
    l25b_wr16(game, FOCUS_Y, y);
    l25b_wr16(game, VIEW_TOP, to_top);
    l25b_wr16(game, VIEW_LEFT, to_left);
    l25b_wr16(game, VIEW_RIGHT, (int16_t)(to_left + SPAN));
    l25b_wr16(game, VIEW_BOTTOM, (int16_t)(to_top + SPAN));
}

/* 2.2.4 b980:0332: sets the box up if it is not ready, then erases it where it is shown. */
void w2d_eraseShownOverviewBox(const int16_t *box, const uint8_t *shown, const uint8_t *ready)
{
    if (!*ready)
        W2D_CALL(w2d_l25_b_initBox)();
    if (*shown)
        W2D_CALL(w2d_l25_b_eraseBox)(box[L25B_BOX_LEFT], box[L25B_BOX_TOP]);
}

/* 2.2.4 b980:035b: with the graphics up (ds:0xad), sets the box up if it is not ready, draws it and marks it
   shown. */
void w2d_showOverviewBox(const uint8_t *graphics, const int16_t *box, uint8_t *shown, const uint8_t *ready)
{
    if (!*graphics)
        return;
    if (!*ready)
        W2D_CALL(w2d_l25_b_initBox)();
    W2D_CALL(w2d_l25_b_drawBox)(box[L25B_BOX_LEFT], box[L25B_BOX_TOP]);
    *shown = 1;
}

/* 2.2.4 b980:038d: the box is no longer shown (nothing is drawn). */
void w2d_clearOverviewBoxShown(uint8_t *shown)
{
    *shown = 0;
}

/* 2.2.4 b980:0397: copies the overview map back under the box at (x, y), when no dialog is open (ds:0x37e2 <= 0)
   and the main screen is shown (ds:0x1e22). The map's doubled rows are in three pictures: 0x9e from row 0, 0x9f
   from row 0x56 (y 0x32..0x5a) and 0xa0 from row 0xba; a box across a picture's end takes rows from both. */
void w2d_eraseOverviewBox(int16_t x, int16_t y, const int16_t *dialogs, const uint8_t *screen)
{
    if (*dialogs > 0 || !*screen)
        return;
    const int16_t from_x = (int16_t)(x * 2);
    const int16_t to_x = (int16_t)(from_x + MAP_X);
    const int16_t row = (int16_t)(y * 2);
    const int16_t to_y = (int16_t)(row + MAP_Y);
    if (y < TOP_END)
        W2D_CALL(w2d_l25_b_blit)(PICTURE_TOP, from_x, row, BOX_WIDTH, BOX_HEIGHT, to_x, to_y);
    if (y >= TOP_END && y < TOP_SPLIT) {
        const int16_t rows = (int16_t)((TOP_SPLIT - y) * 2);
        W2D_CALL(w2d_l25_b_blit)(PICTURE_TOP, from_x, row, BOX_WIDTH, rows, to_x, to_y);
        W2D_CALL(w2d_l25_b_blit)(PICTURE_MIDDLE, from_x, BAND_ROW, BOX_WIDTH, (int16_t)(BOX_HEIGHT - rows), to_x,
            MIDDLE_Y);
    }
    if (y >= TOP_SPLIT && y < MIDDLE_END)
        W2D_CALL(w2d_l25_b_blit)(PICTURE_MIDDLE, from_x, (int16_t)(row - MIDDLE_ROW), BOX_WIDTH, BOX_HEIGHT, to_x,
            to_y);
    if (y >= MIDDLE_END && y < MIDDLE_SPLIT) {
        const int16_t rows = (int16_t)((MIDDLE_SPLIT - y) * 2);
        W2D_CALL(w2d_l25_b_blit)(PICTURE_MIDDLE, from_x, (int16_t)(row - MIDDLE_ROW), BOX_WIDTH, rows, to_x, to_y);
        W2D_CALL(w2d_l25_b_blit)(PICTURE_BOTTOM, from_x, BAND_ROW, BOX_WIDTH, (int16_t)(BOX_HEIGHT - rows), to_x,
            BOTTOM_Y);
    }
    if (y >= MIDDLE_SPLIT)
        W2D_CALL(w2d_l25_b_blit)(PICTURE_BOTTOM, from_x, (int16_t)(row - BOTTOM_ROW), BOX_WIDTH, BOX_HEIGHT, to_x,
            to_y);
}

/* 2.2.4 b980:052f: draws the box at (x, y) as a two-pixel frame 18 pixels square in colour 0xff, when no dialog is
   open (ds:0x37e2 is 0) and the main screen is shown (ds:0x1e22): top, bottom, then left and right sides. */
void w2d_drawOverviewBox(int16_t x, int16_t y, const int16_t *dialogs, const uint8_t *screen)
{
    static const int16_t edges[4] = {0, 1, 0x10, 0x11};
    const int16_t left = (int16_t)(x * 2 + MAP_X);
    const int16_t top = (int16_t)(y * 2 + MAP_Y);
    if (*dialogs != 0 || !*screen)
        return;
    W2D_CALL(w2d_l25_b_setColor)(FRAME_COLOUR);
    for (int i = 0; i < 4; ++i)
        W2D_CALL(w2d_l25_b_hline)(left, (int16_t)(top + edges[i]), FRAME);
    for (int i = 0; i < 4; ++i)
        W2D_CALL(w2d_l25_b_vline)((int16_t)(left + edges[i]), top, FRAME);
}
