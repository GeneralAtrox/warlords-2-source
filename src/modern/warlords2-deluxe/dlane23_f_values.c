#include "dlane23_f.h"

/* The statistics report's values and bar graph (Deluxe 2.2.4, segment a619). Values per side: armies owned,
   cities (ds:0x8274, counted by 81e1:0428), gold, or the winning score. The scale (report +0x3e) is the largest
   value rounded up to even; a bar is the value scaled to 240 pixels. */

enum { ALIVE = 0x137, ARMY_COUNT = 0x181, GOLD = 0x185, SIDE_RECORD = 20 };
enum { CITY_COUNT = 0x157b, CITY_TABLE = 0x157d, CITY_RECORD = 65, CITY_WORTH = 20, CITY_OWNER = 21,
    CITY_FACTOR = 42 };
enum { ARMY_RECORD = 22, ARMY_OWNER = 5, BONUS = 0, CITY_COUNTS = 8 };
enum { GOLD_CAP = 10000, SCORE_MIN = 1, SCORE_MAX = 500, SCORE_SCALE = 100 };
enum { BAR_LEFT = 0xff, BAR_HEIGHT = 8, BAR_PIECE = 8, BAR_WIDTH = 240, BAR_PICTURES = 0x76 };
enum { SHADOW_LIGHT = 0x23, SHADOW_DARK = 0x28, FONT = 3 };

static int16_t value_of(const uint8_t *sides, int16_t side)
{
    return l23f_rd16(sides, L23F_VALUES + 2 * (unsigned)side);
}

static void set_value(uint8_t *sides, int16_t side, int16_t value)
{
    l23f_wr16(sides, L23F_VALUES + 2 * (unsigned)side, value);
}

/* The scale is the largest value (at least the current scale), rounded up to even; answers the viewer's value. */
static int16_t scale_to_largest(uint8_t *report, const uint8_t *sides, int16_t viewer)
{
    int16_t scale = l23f_rd16(report, L23F_SCALE);
    for (int16_t side = 0; side < L23F_SIDES; ++side) {
        if (value_of(sides, side) > scale)
            scale = value_of(sides, side);
    }
    if (scale & 1)
        ++scale;
    l23f_wr16(report, L23F_SCALE, scale);
    return value_of(sides, viewer);
}

static void count_armies(uint8_t *sides, const uint8_t *game, const uint8_t *armies)
{
    int16_t army = l23f_rd16(game, ARMY_COUNT);
    while (army-- != 0) {
        const int8_t owner = (int8_t)armies[(uint16_t)(ARMY_RECORD * army) + ARMY_OWNER];
        if (owner < L23F_SIDES && owner >= 0)
            set_value(sides, owner, (int16_t)(value_of(sides, owner) + 1));
    }
}

/* A side's winning score: its cities' worth (byte +20 times word +42 of each), an eighth of its gold (at most
   10000) and its bonus (ds:0x8264), over a tenth of all cities (at least 1), clamped to 1..500. */
static int16_t winning_score(const uint8_t *game, const int16_t *values, int16_t side)
{
    int16_t worth = 0;
    for (int16_t city = 0; city < l23f_rd16(game, CITY_COUNT); ++city) {
        const uint8_t *record = game + CITY_TABLE + (uint16_t)(CITY_RECORD * city);
        if (record[CITY_OWNER] == (uint8_t)side)
            worth = (int16_t)(worth + (int8_t)record[CITY_WORTH] * l23f_rd16(record, CITY_FACTOR));
    }
    int16_t gold = l23f_rd16(game, GOLD + SIDE_RECORD * (unsigned)side);
    if (gold > GOLD_CAP)
        gold = GOLD_CAP;
    const int16_t score = (int16_t)(gold / 8 + values[BONUS + side] + worth);
    int16_t share = (int16_t)(l23f_rd16(game, CITY_COUNT) / 10);
    if (share < 1)
        share = 1;
    int16_t result = (int16_t)(score / share);
    if (result > SCORE_MAX)
        result = SCORE_MAX;
    if (result < SCORE_MIN)
        result = SCORE_MIN;
    return result;
}

/* The winning page: every side's score, answering how many sides lead the viewer; the bars show a fifth of the
   scores on a fixed scale of 100. (The original also takes the largest fifth into the scale first; the fixed
   scale overwrites it.) */
static int16_t winning_page(uint8_t *report, uint8_t *sides, const uint8_t *game, const int16_t *values,
    int16_t viewer)
{
    W2D_CALL(w2d_l23_f_treasury)();
    W2D_CALL(w2d_l23_f_upkeep)();
    for (int16_t side = 0; side < L23F_SIDES; ++side)
        set_value(sides, side, winning_score(game, values, side));
    int16_t leaders = 0;
    for (int16_t side = 0; side < L23F_SIDES; ++side) {
        if (value_of(sides, side) > value_of(sides, viewer))
            ++leaders;
    }
    for (int16_t side = 0; side < L23F_SIDES; ++side)
        set_value(sides, side, (int16_t)(value_of(sides, side) / 5));
    l23f_wr16(report, L23F_SCALE, SCORE_SCALE);
    return leaders;
}

/* 2.2.4 a619:034f: the values of the shown page (report +0). Hides the sides no longer in the game, then counts
   armies, cities or gold per side (answering the viewer's, ds:0x783b), the new units (answering their count) or
   the winning scores (answering how many sides lead the viewer). */
int16_t w2d_countStatsReport(uint8_t *report, uint8_t *sides, const uint8_t *game, const uint8_t *armies,
    const int16_t *values, const int16_t *viewer)
{
    l23f_wr16(report, L23F_SCALE, 0);
    for (int16_t side = 0; side < L23F_SIDES; ++side) {
        sides[L23F_HIDDEN + side] = l23f_rd16(game, ALIVE + 2 * (unsigned)side) ? 0 : 1;
        set_value(sides, side, 0);
    }
    W2D_CALL(w2d_l23_f_countCities)();
    switch ((uint16_t)l23f_rd16(report, L23F_PAGE)) {
    case L23F_ARMIES:
        count_armies(sides, game, armies);
        return scale_to_largest(report, sides, *viewer);
    case L23F_CITIES:
        for (int16_t side = 0; side < L23F_SIDES; ++side)
            set_value(sides, side, values[CITY_COUNTS + side]);
        return scale_to_largest(report, sides, *viewer);
    case L23F_GOLD:
        for (int16_t side = 0; side < L23F_SIDES; ++side)
            set_value(sides, side, l23f_rd16(game, GOLD + SIDE_RECORD * (unsigned)side));
        return scale_to_largest(report, sides, *viewer);
    case L23F_UNITS:
        return W2D_CALL(w2d_l23_f_unitCount)();
    case L23F_WINNING:
        return winning_page(report, sides, game, values, *viewer);
    default:
        return 0;
    }
}

/* 2.2.4 a619:0962: the winning scores (a fifth of each side's score) for the history, keeping the shown page. */
void w2d_winningScores(int16_t *scores, uint8_t *report, const uint8_t *sides)
{
    const int16_t shown = l23f_rd16(report, L23F_PAGE);
    l23f_wr16(report, L23F_PAGE, L23F_WINNING);
    W2D_CALL(w2d_l23_f_countReport)();
    for (int16_t side = 0; side < L23F_SIDES; ++side)
        scores[side] = value_of(sides, side);
    l23f_wr16(report, L23F_PAGE, shown);
}

/* One side's bar: whole 8-pixel pieces of its picture, then the rest, each followed by the bar's shadow box. */
static void draw_bar(const uint8_t *report, uint8_t *sides, int16_t side)
{
    const int16_t row = l23f_rd16(report, L23F_ROWS + 2 * (unsigned)side);
    const int16_t picture_x = l23f_rd16(report, L23F_PICTURES + 4 * (unsigned)side);
    const int16_t picture_y = l23f_rd16(report, L23F_PICTURES + 4 * (unsigned)side + 2);
    const int16_t scale = l23f_rd16(report, L23F_SCALE);
    int16_t length = 1;
    if (scale > 0) {
        if (value_of(sides, side) < 0)
            set_value(sides, side, 0);
        length = (int16_t)((int32_t)value_of(sides, side) * BAR_WIDTH / scale);
    }
    if (length < 1)
        length = 1;
    const int16_t whole = (int16_t)(length / BAR_PIECE), rest = (int16_t)(length % BAR_PIECE);
    int16_t piece = 0, done = 0;
    while (!done) {
        const int16_t x = (int16_t)(BAR_LEFT + piece * BAR_PIECE);
        if (piece == whole) {
            done = 1;
            if (rest > 0)
                W2D_CALL(w2d_l23_f_blit)(BAR_PICTURES, picture_x, picture_y, rest, BAR_HEIGHT, x, row);
        } else {
            W2D_CALL(w2d_l23_f_blit)(BAR_PICTURES, picture_x, picture_y, BAR_PIECE, BAR_HEIGHT, x, row);
            ++piece;
        }
        W2D_CALL(w2d_l23_f_shadow)(BAR_LEFT - 1, (int16_t)(row - 1), (int16_t)(BAR_LEFT + length),
            (int16_t)(row + BAR_HEIGHT), SHADOW_LIGHT, SHADOW_DARK);
    }
}

/* The axis under the bars with five ticks, drawn twice: a dark copy one pixel right and down, then the light one. */
static void draw_axis(int16_t colour, int16_t shift)
{
    W2D_CALL(w2d_l23_f_setColor)(colour);
    W2D_CALL(w2d_l23_f_hline)((int16_t)(BAR_LEFT - shift), (int16_t)(0x95 - shift), BAR_WIDTH);
    for (int16_t tick = 0; tick < 5; ++tick) {
        const int16_t minor = tick & 1;
        W2D_CALL(w2d_l23_f_vline)((int16_t)(BAR_LEFT + 0x3c * tick - shift), (int16_t)((minor ? 0x91 : 0x8f) - shift),
            minor ? 4 : 6);
    }
}

static void draw_label(const uint8_t *report, unsigned place, const uint8_t *text, int16_t align)
{
    W2D_CALL(w2d_l23_f_drawText)(FONT, l23f_rd16(report, L23F_TEXT + place), l23f_rd16(report, L23F_TEXT + place + 2),
        text, 0x7f, SHADOW_LIGHT, SHADOW_DARK, 0x20, align);
}

/* 2.2.4 a619:06a7: the new-units page shows its list; the others draw a bar per shown side, the axis and the
   scale, half the scale and 0 under it. text is the original's 10-byte stack buffer, zero its "0" (ds:0x278b). */
void w2d_drawStatsReportBars(const uint8_t *report, uint8_t *sides, uint8_t *text, const uint8_t *zero)
{
    if (l23f_rd16(report, L23F_PAGE) == L23F_UNITS) {
        W2D_CALL(w2d_l23_f_unitsList)();
        return;
    }
    for (int16_t side = 0; side < L23F_SIDES; ++side) {
        if (!sides[L23F_HIDDEN + side])
            draw_bar(report, sides, side);
    }
    draw_axis(SHADOW_DARK, 0);
    draw_axis(1, 1);
    const int16_t scale = l23f_rd16(report, L23F_SCALE);
    W2D_CALL(w2d_l23_f_format)(text, L23F_DATA(0x2785), scale);
    draw_label(report, 8, text, 2);
    W2D_CALL(w2d_l23_f_format)(text, L23F_DATA(0x2788), (int16_t)(scale / 2));
    draw_label(report, 4, text, 1);
    draw_label(report, 0, zero, 0);
}
