#include "diplomacy_dialogs.h"
#include "lane4_calls.h"
#include <string.h>

enum { PEACE = 0, WAR = 2, PICTURE = 0x2f };

static int state(const uint8_t *scenario, int a, int b)
{
    return scenario[SCN_RELATIONS + 8 * a + b] & 3;
}

static int offer_of(const uint8_t *scenario, int a, int b)
{
    return scenario[SCN_RELATIONS + 8 * a + b] >> 2 & 3;
}

static void set_state(uint8_t *scenario, int a, int b, int value)
{
    uint8_t *relation = scenario + SCN_RELATIONS + 8 * a + b;
    *relation = (uint8_t)((*relation & ~3) | value);
}

static void set_offer(uint8_t *scenario, int a, int b, int value)
{
    uint8_t *relation = scenario + SCN_RELATIONS + 8 * a + b;
    *relation = (uint8_t)((*relation & ~12) | value << 2);
}

static int active(const uint8_t *scenario, int side)
{
    return l4_word(scenario, SCN_ACTIVE + 2 * side) != 0;
}

void w2c_openDiplomacyReportDialog(const uint8_t *diplomacy_on, uint8_t *menu_locked)
{
    if (!l4_word(diplomacy_on, 0)) return;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawReport)();
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(0x15);
    W2C_CALL(w2c_l4ReportLooks)();
    W2C_CALL(w2c_l4MemoryTrim)();
    W2C_CALL(w2c_l4MouseShow)();
}

/* The table: a 9 by 9 grid, shields along both sides and a mark per pair. */
static void draw_table(const uint8_t *scenario)
{
    W2C_CALL(w2c_l4Pen)(1);
    W2C_CALL(w2c_l4Line)(0x58, 0x8b, 0xe8);
    for (int i = 0; i < 9; ++i) W2C_CALL(w2c_l4Line)((int16_t)(0x78 + 32 * i), 0x6e, 0x105);
    W2C_CALL(w2c_l4Rule)(0x78, 0x6e, 0x100);
    for (int i = 0; i < 9; ++i) W2C_CALL(w2c_l4Rule)(0x58, (int16_t)(0x8b + 29 * i), 0x120);
    for (int16_t side = 0; side < 8; ++side) {
        if (!active(scenario, side)) continue;
        W2C_CALL(w2c_l4Shield)(side, 3, L4_SCREEN, 0x80 + 32 * side, 0x75);
        W2C_CALL(w2c_l4Shield)(side, 3, L4_SCREEN, 0x60, 0x92 + 29 * side);
    }
    for (int a = 0; a < 8; ++a)
        for (int b = 0; b < 8; ++b) {
            int16_t x = 0x180, y = a == b ? 0x1d : 0;
            if (a != b) {
                if (!active(scenario, a) || !active(scenario, b)) continue;
                int now = state(scenario, a, b);
                if (now != WAR && now != PEACE) continue;
                if (now == PEACE) x = 0x140;
            }
            W2C_CALL(w2c_l4Part)(PICTURE, x, y, 32, 29, (int16_t)(0x78 + 32 * a), (int16_t)(0x8b + 29 * b));
        }
    W2C_CALL(w2c_l4Pen)(0);
}

void w2c_drawDiplomacyReportDialog(const uint8_t *menu_locked, const uint8_t *scenario, uint8_t *work)
{
    uint8_t *sides = &work[2], *ratings = &work[18];
    uint64_t list = l4_rect(0x188, 0x6e, 0xa0, 0x106);
    if (!l4_word(menu_locked, 0)) W2C_CALL(w2c_l4DialogOpen)(11);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(0x140, 0x40, W2C_CALL(w2c_l4Text)(0x6b, 0));
    draw_table(scenario);
    W2C_CALL(w2c_l4Frame)(&list);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(0x1d8, 0x74, W2C_CALL(w2c_l4Text)(0x6d, 0));
    W2C_CALL(w2c_l4SortRatings)(work, sides, ratings);
    for (int i = 0; i < l4_word(work, 0); ++i) {
        int16_t y = (int16_t)(0x92 + 29 * i);
        W2C_CALL(w2c_l4Shield)(l4_word(sides, 2 * i), 3, L4_SCREEN, 0x190, y);
        W2C_CALL(w2c_l4TextAt)(0x1b0, y, W2C_CALL(w2c_l4Text)(0x6a, l4_word(ratings, 2 * i)));
    }
    memset(work, 0, 34);
}

void w2c_setDiplomacyReportLooks(void)
{
    W2C_CALL(w2c_l4SetLook)(0x170, 1);
    W2C_CALL(w2c_l4SetLook)(0x171, 1);
}

void w2c_closeDiplomacyReportDialog(void)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
}

void w2c_switchReportToDiplomacyOffers(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4RestoreRect)(0, 0, 0, 0);
    W2C_CALL(w2c_l4OpenOffers)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_openDiplomacyOffersDialog(const uint8_t *diplomacy_on, uint8_t *menu_locked)
{
    if (!l4_word(diplomacy_on, 0)) return;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawOffers)(0);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(0x16);
    W2C_CALL(w2c_l4OffersLooks)();
    W2C_CALL(w2c_l4MemoryTrim)();
    W2C_CALL(w2c_l4MouseShow)();
}

static void draw_offer_texts(const uint8_t *scenario)
{
    static const int16_t row_y[7] = {0xa5, 0xcd, 0xfb, 0x10f, 0x123, 0x137, 0x14b};
    int16_t side = l4_word(scenario, SCN_SIDE);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(0x140, 0x40, W2C_CALL(w2c_l4Text)(0x6c, 0));
    W2C_CALL(w2c_l4Shield)(side, 0, L4_SCREEN, 0x60, 0x6f);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4TextAtOwn)(0x90, 0x7a, scenario + SCN_NAME_BYTES * side);
    for (int16_t i = 0; i < 7; ++i) W2C_CALL(w2c_l4TextAt)(0x68, row_y[i], W2C_CALL(w2c_l4Text)(0x6e, i));
}

/* One square of a column: part of the marks picture, or an empty frame when x < 0. */
static void draw_square(int16_t x, int16_t y, int picture_x)
{
    if (picture_x >= 0) {
        W2C_CALL(w2c_l4Part)(PICTURE, (int16_t)picture_x, 0x2d, 40, 40, x, y);
        return;
    }
    uint64_t outer = l4_rect(x, y, 40, 40), inner = l4_rect(x + 1, y + 1, 38, 38);
    W2C_CALL(w2c_l4Pen)(0);
    W2C_CALL(w2c_l4Frame)(&outer);
    W2C_CALL(w2c_l4Pen)(2);
    W2C_CALL(w2c_l4Fill)(&inner);
}

void w2c_drawDiplomacyOffersDialog(int16_t only_marks, const uint8_t *menu_locked, const uint8_t *scenario)
{
    static const int16_t button_y[3] = {0xf5, 0x11d, 0x145};
    int side = l4_word(scenario, SCN_SIDE), column = 0;
    if (!l4_word(menu_locked, 0)) W2C_CALL(w2c_l4DialogOpen)(11);
    if (!only_marks) draw_offer_texts(scenario);
    for (int16_t other = 0; other < 8; ++other) {
        if (other == side) continue;
        int16_t x = (int16_t)(0x110 + 40 * column++);
        int plays = active(scenario, other);
        int theirs = state(scenario, other, side), their_offer = offer_of(scenario, other, side);
        W2C_CALL(w2c_l4Shield)(other, 0, L4_SCREEN, x, 0x6f);
        draw_square(x, 0x97, plays ? 0x50 + 0x78 * theirs : -1);
        draw_square(x, 0xbf, plays && theirs != their_offer ? 0x50 + 0x78 * their_offer : -1);
        for (int i = 0; i < 3; ++i)
            draw_square(x, button_y[i], !plays ? -1 : 0x78 * i + (offer_of(scenario, side, other) == i ? 40 : 0));
    }
}

void w2c_setDiplomacyOffersLooks(void)
{
    W2C_CALL(w2c_l4SetLook)(0x172, 1);
    W2C_CALL(w2c_l4SetLook)(0x173, 1);
    for (int16_t i = 0; i < 7; ++i)
        for (int16_t row = 0; row < 3; ++row) W2C_CALL(w2c_l4SetLook)(0x174 + i + 8 * row, 1);
}

void w2c_closeDiplomacyOffersDialog(void)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 0);
}

void w2c_switchOffersToDiplomacyReport(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4RestoreRect)(0, 0, 0, 0);
    W2C_CALL(w2c_l4OpenReport)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_setSideDiplomacyOffer(int16_t offer, int16_t column, uint8_t *scenario)
{
    int side = l4_word(scenario, SCN_SIDE);
    int human = !l4_word(scenario, SCN_COMPUTER + 2 * side);
    set_offer(scenario, side, human && side <= column ? column + 1 : column, offer & 3);
    if (!human) return;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawOffers)(1);
    W2C_CALL(w2c_l4OffersLooks)();
    W2C_CALL(w2c_l4MouseShow)();
}

/* Writes the change in the history and, for a computer side, on the panel. */
static void announce(const uint8_t *scenario, uint8_t *message, int16_t side, int16_t other, int war)
{
    W2C_CALL(w2c_l4RecordBattle)(side, war ? 9 : 10, side, other, 0, 0);
    if (!l4_word(scenario, SCN_REPORTS_ON) || !W2C_CALL(w2c_l4ComputerTurn)()) return;
    W2C_CALL(w2c_l4FormatName)(message, W2C_CALL(w2c_l4Text)(0x6f, war != 0), scenario + SCN_NAME_BYTES * other);
    W2C_CALL(w2c_l4FlashBanner)(message, 20);
}

void w2c_applyTurnDiplomacyOffers(uint8_t *scenario, uint8_t *message)
{
    int16_t side = l4_word(scenario, SCN_SIDE);
    for (int16_t other = 0; other < 8; ++other) {
        int now = state(scenario, side, other), offer = offer_of(scenario, side, other);
        if (other == side || now == offer) continue;
        if (now > offer && offer_of(scenario, other, side) > offer) continue;
        set_state(scenario, side, other, offer);
        set_state(scenario, other, side, offer);
        if (now < offer) {
            if (offer_of(scenario, other, side) < offer) set_offer(scenario, other, side, offer);
            if (offer == WAR) announce(scenario, message, side, other, 1);
        } else if (offer == PEACE) announce(scenario, message, side, other, 0);
    }
}
