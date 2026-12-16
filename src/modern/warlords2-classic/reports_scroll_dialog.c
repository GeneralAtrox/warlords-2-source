#include "reports_scroll_dialog.h"
#include "lane4_calls.h"
#include <stdio.h>
#include <string.h>

enum { KIND = 0, ARMY_TYPE = 100, CITY = 200, DESTINATION = 300, COUNT = 800 };
enum { CITY_BYTES = 65, CITY_NAMES = 0x1581, LAST = 0, FIRST = 2, MORE = 0, SHOWN = 2, PAGE = 5 };

static int count_of(const uint8_t *record)
{
    return (int8_t)record[COUNT];
}

void w2c_restartReportedProduction(uint8_t **record, uint8_t *cities)
{
    W2C_CALL(w2c_l4OpenProduced)();
    for (int i = 0; i < count_of(*record); ++i) {
        int which = (int8_t)(*record)[CITY + i];
        uint8_t *city = cities + CITY_BYTES * which;
        if ((*record)[KIND + i]) city[45] = city[26 + W2C_CALL(w2c_l4CitySlot)((int16_t)which, (int8_t)city[44])];
    }
    W2C_CALL(w2c_l4CloseProduced)();
    W2C_CALL(w2c_l4RefreshOwners)();
    W2C_CALL(w2c_l4DrawTactical)();
}

static void redraw(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawProduced)(1);
    W2C_CALL(w2c_l4ReportsLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_openProductionReportTab(uint8_t **record, uint8_t *rows, uint8_t *shown)
{
    W2C_CALL(w2c_l4OpenProduced)();
    int count = count_of(*record);
    l4_put(shown, SHOWN, count < PAGE ? count : PAGE);
    l4_put(rows, FIRST, 0);
    l4_put(rows, LAST, count < PAGE ? count - 1 : PAGE - 1);
    l4_put(shown, MORE, 0);
    W2C_CALL(w2c_l4CloseProduced)();
    redraw();
}

/* Where a new army is: in its city, on its way out of one, or on its way to a city or standard. */
static void describe(char *text, const uint8_t *record, int row, const uint8_t *scenario)
{
    const char *names = (const char *)scenario + CITY_NAMES;
    int kind = record[KIND + row], to = (int8_t)record[DESTINATION + row];
    const char *from = names + CITY_BYTES * (int8_t)record[CITY + row];
    if (kind == 0) snprintf(text, 40, "... %s", to < 100 ? names + CITY_BYTES * to : "Standard");
    else snprintf(text, 40, kind == 1 ? "%s ..." : "%s", from);
}

void w2c_drawProductionReportTab(int16_t clear, uint8_t **record, const uint8_t *rows, const uint8_t *shown,
    const uint8_t *scenario, uint8_t *work)
{
    int16_t side = l4_word(scenario, SCN_SIDE);
    if (clear) W2C_CALL(w2c_l4RestoreRect)(0, 0x6e, 0x30, 0x34);
    W2C_CALL(w2c_l4Font)(2, l4_word(scenario, SCN_INK + 2 * side), l4_word(scenario, SCN_EDGE + 2 * side), 3);
    W2C_CALL(w2c_l4OpenProduced)();
    for (int i = 0; i < l4_word(shown, SHOWN); ++i) {
        int row = l4_word(rows, FIRST) + i;
        int16_t y = (int16_t)(0xb0 + 30 * i);
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        sprintf((char *)work, "%d", row + 1);
        W2C_CALL(w2c_l4TextAtOwn)(0x138, y, work);
        W2C_CALL(w2c_l4ArmySprite)((int8_t)(*record)[ARMY_TYPE + row], side, L4_SCREEN, 0x148, y - 6, 0, 0, 0, 0, 1, 0,
            0);
        describe((char *)work, *record, row, scenario);
        W2C_CALL(w2c_l4TextAtOwn)(0x170, y, work);
    }
    W2C_CALL(w2c_l4CloseProduced)();
    memset(work, 0, 40);
}

void w2c_setProductionScrollLooks(uint8_t **record, const uint8_t *rows)
{
    W2C_CALL(w2c_l4OpenProduced)();
    int count = count_of(*record);
    W2C_CALL(w2c_l4CloseProduced)();
    int16_t down = count - 1 > l4_word(rows, LAST) ? 1 : 2, up = l4_word(rows, FIRST) > 0 ? 1 : 2;
    W2C_CALL(w2c_l4RedrawLook)(0xcf, down);
    W2C_CALL(w2c_l4RedrawLook)(0xd1, down);
    W2C_CALL(w2c_l4RedrawLook)(0xce, up);
    W2C_CALL(w2c_l4RedrawLook)(0xd0, up);
}

static void move(uint8_t *rows, int by)
{
    l4_put(rows, FIRST, l4_word(rows, FIRST) + by);
    l4_put(rows, LAST, l4_word(rows, LAST) + by);
}

void w2c_scrollProductionLineUp(uint8_t *rows, uint8_t *shown)
{
    int more = l4_word(shown, MORE) + 1;
    move(rows, -1);
    l4_put(shown, MORE, more < 4 ? more : 4);
    redraw();
}

void w2c_scrollProductionLineDown(uint8_t *rows, uint8_t *shown)
{
    int more = l4_word(shown, MORE) - 1;
    move(rows, 1);
    l4_put(shown, MORE, more > 0 ? more : 0);
    redraw();
}

static void finish_page(uint8_t *rows, uint8_t *shown, int count)
{
    if (l4_word(rows, LAST) >= count - 1) l4_put(rows, LAST, count - 1);
    l4_put(shown, SHOWN, l4_word(rows, LAST) - l4_word(rows, FIRST) + 1);
    redraw();
}

void w2c_scrollProductionPageUp(uint8_t **record, uint8_t *rows, uint8_t *shown)
{
    W2C_CALL(w2c_l4OpenProduced)();
    int count = count_of(*record);
    W2C_CALL(w2c_l4CloseProduced)();
    move(rows, -PAGE);
    while (l4_word(rows, FIRST) < 0) move(rows, 1);
    finish_page(rows, shown, count);
}

void w2c_scrollProductionPageDown(uint8_t **record, uint8_t *rows, uint8_t *shown)
{
    W2C_CALL(w2c_l4OpenProduced)();
    int count = count_of(*record);
    W2C_CALL(w2c_l4CloseProduced)();
    move(rows, PAGE);
    while (l4_word(rows, LAST) >= count && l4_word(rows, FIRST) > 0) move(rows, -1);
    finish_page(rows, shown, count);
}
