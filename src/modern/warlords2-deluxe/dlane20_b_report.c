#include "dlane20_b.h"

/* The new units report of Deluxe 2.2.4 segment 9eb8. The production pass (9eb8:0014) lists each army it delivered
   or built; at the start of a turn the list shows one row per army: its picture and where it came from or went. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))

enum { REPORT_OFFSET = 0x94f0, DATA_SEGMENT = 0x4573, STATE_SEGMENT = 0x3ba8 };
enum { TYPES = 100, CITIES = 200, OTHER_CITIES = 300, COUNT = 800 };
enum { ARRIVED = 0, SENT_ON = 1, ARRIVED_TEXT = 0x2474, SENT_ON_TEXT = 0x247b };
enum { CITY_NAMES = 0x1581, CITY_SIZE = 0x41 };
enum { SHOWN_ROWS = 5, MAX_SCROLLS = 4, ROW_HEIGHT = 30 };
enum { PICTURE_X = 0x109, PICTURE_Y = 0x7d, TEXT_X = 0x131, TEXT_Y = 0x83, TEXT_FONT = 3 };

static uint32_t city_name(int8_t city)
{
    return FAR(STATE_SEGMENT, CITY_NAMES + CITY_SIZE * city);
}

static int16_t lesser(int16_t a, int16_t b)
{
    return a < b ? a : b;
}

/* 2.2.4 9eb8:0000. */
void w2d_clearNewUnitsReport(uint8_t *report)
{
    W2D_CALL(w2d_l20_b_pointReport)();
    report[COUNT] = 0;
}

/* 2.2.4 9eb8:08f5: the report pointer ds:0x9811 := ds:0x94f0. */
void w2d_pointNewUnitsReport(uint8_t *pointer)
{
    pointer[0] = REPORT_OFFSET & 0xff;
    pointer[1] = REPORT_OFFSET >> 8;
    pointer[2] = DATA_SEGMENT & 0xff;
    pointer[3] = DATA_SEGMENT >> 8;
}

/* 2.2.4 9eb8:0904: empty, the pair of 9eb8:08f5. */
void w2d_releaseNewUnitsReport(void)
{
}

/* 2.2.4 9eb8:0909. */
int16_t w2d_newUnitsReportCount(const uint8_t *report)
{
    int16_t count;

    W2D_CALL(w2d_l20_b_pointReport)();
    count = (int8_t)report[COUNT];
    W2D_CALL(w2d_l20_b_releaseReport)();
    return count;
}

/* 2.2.4 9eb8:092b: at most five rows show, from the first entry. */
void w2d_openNewUnitsReportList(const uint8_t *report, int16_t *rows, int16_t *first, int16_t *last,
                                int16_t *scrolls)
{
    int16_t count;

    W2D_CALL(w2d_l20_b_pointReport)();
    count = (int8_t)report[COUNT];
    *rows = lesser(count, SHOWN_ROWS);
    *first = 0;
    *last = lesser((int16_t)(count - 1), SHOWN_ROWS - 1);
    *scrolls = 0;
    W2D_CALL(w2d_l20_b_releaseReport)();
    W2D_CALL(w2d_l20_b_drawReport)();
    W2D_CALL(w2d_l20_b_notifyView)();
}

/* 2.2.4 9eb8:098f: an arrival names the city it came from, an army sent on the city it left, a new army its city. */
void w2d_drawNewUnitsReportRows(const uint8_t *report, const int16_t *rows,
                                const int16_t *first, const int16_t *side, uint8_t *text, uint32_t text_far)
{
    int16_t row;

    W2D_CALL(w2d_l20_b_pointReport)();
    W2D_CALL(w2d_l20_b_paintRect)(0xf5, 0x7c, 0x1db, 0x113);
    for (row = 0; row < *rows; row++) {
        const uint16_t entry = (uint16_t)(*first + row);
        const int16_t y = (int16_t)(row * ROW_HEIGHT);

        W2D_CALL(w2d_l20_b_drawArmy)((int8_t)report[TYPES + entry], *side, 0, PICTURE_X, (int16_t)(y + PICTURE_Y), 0,
                                     0, 0, 0, 1, 0, 0);
        if (report[entry] == ARRIVED)
            W2D_CALL(w2d_l20_b_format)(text, FAR(DATA_SEGMENT, ARRIVED_TEXT),
                                       city_name((int8_t)report[OTHER_CITIES + entry]));
        else if (report[entry] == SENT_ON)
            W2D_CALL(w2d_l20_b_format)(text, FAR(DATA_SEGMENT, SENT_ON_TEXT), city_name((int8_t)report[CITIES + entry]));
        else
            W2D_CALL(w2d_l20_b_copy)(text, city_name((int8_t)report[CITIES + entry]));
        W2D_CALL(w2d_l20_b_drawText)(TEXT_FONT, TEXT_X, (int16_t)(y + TEXT_Y), text_far, 0x7f, 0x23, 0x28, 0x20, 0);
    }
    W2D_CALL(w2d_l20_b_releaseReport)();
}

/* 2.2.4 9eb8:0ac4: a new first entry moves the last one with it and counts a scroll. */
void w2d_scrollNewUnitsReport(int16_t position, int16_t *first, int16_t *last, int16_t *scrolls)
{
    if (position == *first)
        return;
    *last = (int16_t)(*last + (int16_t)(position - *first));
    *first = position;
    *scrolls = lesser((int16_t)(*scrolls + 1), MAX_SCROLLS);
    W2D_CALL(w2d_l20_b_drawReport)();
    W2D_CALL(w2d_l20_b_notifyView)();
}
