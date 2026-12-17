#include <stdio.h>

#include "dlane9_local.h"

enum {
    REPORTS = 256, REPORT_SIZE = 50, USED = 0, DEFENDER_WON = 1, ATTACKER = 3, DEFENDER = 4, UNITS = 6,
    REPORT_X = 0x16, REPORT_Y = 0x18, ARMIES_LOST = 0x1a, HEROES_LOST = 0x1c, ATTACKER_NAME = 0x1e
};
enum { SHOWN, COUNT, ORDINAL };
/* Texts in the data segment */
enum {
    NO_FIGHTS = 0x1b9c, NO_REPORT = 0x1ba9, NO_LINE3 = 0x1bb0, NO_LINE4 = 0x1bb1, NO_PAGE = 0x1bb2, ATTACKED = 0x1bb9,
    NEAR_CITY = 0x1bce, IN_CITY = 0x1bde, NO_ARMIES = 0x1bec, EMPTY_HEROES = 0x1c22, EMPTY_ARMIES = 0x1c43,
    WERE_KILLED = 0x1c63, PAGE_OF = 0x1c70
};
enum { CITIES = 0x1581 };                         /* the first city's name in the game's block */

/* With both armies and heroes lost, the original words the third line but never sets it, so the line keeps its old
 * text above "were killed." */
static void draw_losses(const uint8_t *report, uint8_t *line)
{
    const int16_t armies = l9_word(report, ARMIES_LOST), heroes = l9_word(report, HEROES_LOST);
    if (armies == 0 && heroes == 0) {
        W2D_CALL(w2d_l9_formatText)(3, L9_DATA(NO_ARMIES));
        W2D_CALL(w2d_l9_formatText)(4, L9_DATA(EMPTY_HEROES));
    } else if (armies == 0) {
        sprintf((char *)line, "%d hero%s killed.", heroes, heroes == 1 ? " was" : "es were");
        W2D_CALL(w2d_l9_formatLine)(3, line);
        W2D_CALL(w2d_l9_formatText)(4, L9_DATA(EMPTY_HEROES));
    } else if (heroes == 0) {
        sprintf((char *)line, "%d arm%s killed.", armies, armies == 1 ? "y was" : "ies were");
        W2D_CALL(w2d_l9_formatLine)(3, line);
        W2D_CALL(w2d_l9_formatText)(4, L9_DATA(EMPTY_ARMIES));
    } else {
        sprintf((char *)line, "%d arm%s & %d hero%s", armies, armies == 1 ? "y" : "ies", heroes,
            heroes == 1 ? "" : "es");
        W2D_CALL(w2d_l9_formatText)(4, L9_DATA(WERE_KILLED));
    }
}

static void draw_attackers(const uint8_t *report)
{
    const int16_t side = (int8_t)report[ATTACKER];
    W2D_CALL(w2d_l9_drawShield)(side, 4, 0, 0xf9, 0x4b);
    W2D_CALL(w2d_l9_drawShield)(side, 4, 0, 0x1a7, 0x4b);
    for (int16_t i = 0; i < 8; i++) {
        const int16_t unit = l9_word(report, UNITS + 2 * i);
        W2D_CALL(w2d_l9_drawArmy)(unit < 0 ? -1 : unit, unit < 0 ? 15 : side, 0, (int16_t)(0x11e + i % 4 * 32),
            (int16_t)(0x39 + i / 4 * 31), 0, 0, 0, 0, 1, 0, 0);
    }
}

static void draw_place(const uint8_t *report, uint8_t *outcome)
{
    const int16_t x = l9_word(report, REPORT_X), y = l9_word(report, REPORT_Y);
    W2D_CALL(w2d_l9_formatName)(1, L9_DATA(ATTACKED), (uint8_t *)report + ATTACKER_NAME);
    strcpy((char *)outcome, report[DEFENDER_WON] ? "lost" : "won");
    int16_t city = W2D_CALL(w2d_l9_cityAt)(x, y);
    uint32_t format = L9_DATA(IN_CITY);
    if (city < 0) {
        city = W2D_CALL(w2d_l9_nearestCity)(x, y, 14, 1);
        format = L9_DATA(NEAR_CITY);
    }
    W2D_CALL(w2d_l9_formatPlace)(2, format, L9_GAME(CITIES + city * CITY_SIZE), outcome);
}

/* Draws the report page[0] shows, its place on the map and which of the side's reports it is.
 * report, outcome and line are the original's scratch texts. */
void w2d_drawFrpt(int16_t *page, const uint8_t *reports, const int16_t *side, uint8_t *report, uint8_t *outcome,
    uint8_t *line)
{
    if (page[SHOWN] >= 0) memcpy(report, reports + page[SHOWN] * REPORT_SIZE, REPORT_SIZE);
    W2D_CALL(w2d_l9_drawStrategicMap)(1, 1, 0, 0);
    if (page[SHOWN] < 0) {
        static const uint16_t texts[5] = {NO_FIGHTS, NO_REPORT, NO_LINE3, NO_LINE4, NO_PAGE};
        for (int16_t i = 0; i < 5; i++)
            W2D_CALL(w2d_l9_setText)((int16_t)(i + 1), L9_DATA(texts[i]));
        page[COUNT] = page[ORDINAL] = 0;
        return;
    }
    W2D_CALL(w2d_l9_drawFrptIcons)();
    draw_attackers(report);
    draw_place(report, outcome);
    draw_losses(report, line);
    int16_t count = 0, ordinal = -1;
    for (int16_t i = 0; i < REPORTS; i++) {
        const uint8_t *other = reports + i * REPORT_SIZE;
        if (!other[USED] || (int8_t)other[DEFENDER] != *side) continue;
        if (page[SHOWN] == i) ordinal = count;
        count++;
    }
    page[COUNT] = count;
    page[ORDINAL] = ordinal;
    W2D_CALL(w2d_l9_formatPage)(5, L9_DATA(PAGE_OF), (int16_t)(ordinal + 1), count);
    W2D_CALL(w2d_l9_refresh)();
}

/* A fight's sign centred on map square x, y, kept inside the map. */
static void draw_icon(int16_t x, int16_t y, int16_t size, int16_t sx, int16_t sy)
{
    int16_t left = (int16_t)(2 * x - size / 2), top = (int16_t)(2 * y - size / 2);
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (left > 224 - size) left = (int16_t)(224 - size);
    if (top > 312 - size) top = (int16_t)(312 - size);
    W2D_CALL(w2d_l9_sprite)(200, sx, sy, size, size, (int16_t)(left + 20), (int16_t)(top + 20));
}

/* Marks the side's fights on the map, small signs first, then a large one for the report that is shown. */
void w2d_drawFrptIcons(const uint8_t *reports, const int16_t *side, const int16_t *shown)
{
    const uint8_t *chosen = NULL;
    for (int16_t i = 0; i < REPORTS; i++) {
        const uint8_t *report = reports + i * REPORT_SIZE;
        if (!report[USED] || (int8_t)report[DEFENDER] != *side) continue;
        if (*shown == i) chosen = report;
        else draw_icon(l9_word(report, REPORT_X), l9_word(report, REPORT_Y), 14,
            report[DEFENDER_WON] ? 0x111 : 0x120, 1);
    }
    if (chosen)
        draw_icon(l9_word(chosen, REPORT_X), l9_word(chosen, REPORT_Y), 22, chosen[DEFENDER_WON] ? 0x111 : 0x128, 16);
}
