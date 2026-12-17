#include "dlane23_f.h"

/* The statistics report dialog's handlers (Deluxe 2.2.4, segment a619). The dialog is view 0x16; the view
   identifier answers 0x18 while it is on top. The word 3e97:0x12 (flag) is the map view's flag, set while the
   new-units page shows its own list instead of the bar graph. */

enum { THUNKS = 0x44a6, EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_SCROLL = 0xf, EVENT_HELP = 0x12 };
enum { KEY_CAPTURE = 0xf1, BUTTON_CLOSE = 1, BUTTON_FIRST_PAGE = 2, PAGES = 5, HELD = 10, UP = 0 };
enum { PHASE_STAGE = 2, PHASE_REDRAW = 16, SCROLL_BAR = 1, SCROLL_PAGE = 4 };
enum { TITLE = 0x4a, SUBTITLE = 0x4b, MESSAGES = 0x4c };

static void clear_graph(void)
{
    W2D_CALL(w2d_l23_f_paintRect)(0x1dc, 0x7e, 0x1eb, 0x113);
}

/* 2.2.4 a619:0000: shows a page. Leaving the new-units page clears the graph area, entering it marks its scroll
   bar; the dialog is then redrawn. */
void w2d_showStatsReportPage(int16_t page, int16_t *current, int16_t *flag)
{
    *flag = page == L23F_UNITS;
    if (page != L23F_UNITS && *current == L23F_UNITS)
        clear_graph();
    else if (page == L23F_UNITS)
        W2D_CALL(w2d_l23_f_markScroll)(SCROLL_BAR);
    *current = page;
    W2D_CALL(w2d_l23_f_openReport)(1);
    W2D_CALL(w2d_l23_f_notifyView)();
}

/* The page's message: group MESSAGES + page, the singular text when the count is one. */
static void count_message(uint8_t *text, int16_t strings, int16_t group, int16_t count)
{
    if (count == 1)
        W2D_CALL(w2d_l23_f_format)(text, W2D_CALL(w2d_l23_f_stringText)(strings, group, 0), count);
    else
        W2D_CALL(w2d_l23_f_format)(text, W2D_CALL(w2d_l23_f_stringText)(strings, group, 1), count);
}

static void page_message(int16_t page, int16_t strings, int16_t count, uint8_t *text)
{
    switch ((uint16_t)page) {
    case L23F_ARMIES:
        W2D_CALL(w2d_l23_f_mapBegin)(1, 1, 0, 0);
        W2D_CALL(w2d_l23_f_mapArmies)(0, 0, -1, -1, 0, 1);
        W2D_CALL(w2d_l23_f_mapShow)(0, 0);
        count_message(text, strings, MESSAGES + L23F_ARMIES, count);
        break;
    case L23F_CITIES:
        W2D_CALL(w2d_l23_f_mapBegin)(1, 1, 0, 0);
        count_message(text, strings, MESSAGES + L23F_CITIES, count);
        break;
    case L23F_GOLD:
        W2D_CALL(w2d_l23_f_mapBegin)(1, 1, 0, 0);
        W2D_CALL(w2d_l23_f_treasury)();
        W2D_CALL(w2d_l23_f_upkeep)();
        W2D_CALL(w2d_l23_f_format)(text, W2D_CALL(w2d_l23_f_stringText)(strings, MESSAGES + L23F_GOLD, 0), count);
        break;
    case L23F_UNITS:
        W2D_CALL(w2d_l23_f_mapBegin)(0, 1, 0, 0);
        W2D_CALL(w2d_l23_f_showCities)(0, 0, -1);
        W2D_CALL(w2d_l23_f_format)(text,
            W2D_CALL(w2d_l23_f_stringText)(strings, MESSAGES + L23F_UNITS, count == 1 ? 1 : 0), count);
        W2D_CALL(w2d_l23_f_scrollRange)(SCROLL_BAR, 0, (int16_t)(count - 5));
        W2D_CALL(w2d_l23_f_scrollPage)(SCROLL_BAR, SCROLL_PAGE);
        if (count <= 5)
            W2D_CALL(w2d_l23_f_scrollOff)(SCROLL_BAR);
        break;
    case L23F_WINNING:
        /* The winning message is chosen by the count (the place among the sides); it has no argument. */
        W2D_CALL(w2d_l23_f_mapBegin)(1, 1, 0, 0);
        W2D_CALL(w2d_l23_f_format)(text, W2D_CALL(w2d_l23_f_stringText)(strings, MESSAGES + L23F_WINNING, count), 0);
        break;
    default:
        break;
    }
}

/* 2.2.4 a619:005e: opens the dialog (when asked and no other dialog is open; otherwise only clears its area),
   then sets the titles, counts (a619:034f), draws the bars (a619:06a7), the small map and the message for the
   page. text is the original's 80-byte stack buffer and textFar its DOS address, which xSetStrv receives. */
void w2d_openStatsReport(int16_t open, const int16_t *dialogs, const int16_t *page, const int16_t *strings,
    int16_t *flag, uint8_t *text, uint32_t textFar)
{
    if ((uint8_t)open) {
        if (*dialogs > 0) {
            W2D_CALL(w2d_l23_f_paintRect)(0xf5, 0x7c, 0x1f4, 0x113);
        } else {
            W2D_CALL(w2d_l23_f_openDialog)(L23F_VIEW, L23F_FAR(THUNKS, 0x4d), L23F_FAR(THUNKS, 0x52),
                L23F_FAR(THUNKS, 0x3e), L23F_FAR(THUNKS, 0x43), L23F_FAR(THUNKS, 0x48));
            *flag = *page == L23F_UNITS;
            if (*page != L23F_UNITS)
                clear_graph();
        }
    }
    W2D_CALL(w2d_l23_f_setStrv)(1, W2D_CALL(w2d_l23_f_stringText)(*strings, TITLE, *page));
    W2D_CALL(w2d_l23_f_setStrv)(2, W2D_CALL(w2d_l23_f_stringText)(*strings, SUBTITLE, *page));
    const int16_t count = W2D_CALL(w2d_l23_f_countReport)();
    W2D_CALL(w2d_l23_f_drawBars)();
    text[0] = 0;
    page_message(*page, *strings, count, text);
    W2D_CALL(w2d_l23_f_setStrv)(3, textFar);
}

/* 2.2.4 a619:031c: a page button shows its page. */
void w2d_statsReportPageButton(int16_t page)
{
    W2D_CALL(w2d_l23_f_showPage)(page);
}

/* 2.2.4 a619:032b: closes the dialog and redraws the status bar. */
void w2d_closeStatsReport(int16_t *flag)
{
    *flag = 1;
    W2D_CALL(w2d_l23_f_closeDialog)();
    W2D_CALL(w2d_l23_f_redrawMain)(0, 1, 0);
}

/* 2.2.4 a619:09a2: the page buttons 2-6, the shown page's held down, and the close button. */
void w2d_statsReportLegal(const int16_t *page)
{
    for (int16_t i = 0; i < PAGES; ++i)
        W2D_CALL(w2d_l23_f_setButton)((int16_t)(i + BUTTON_FIRST_PAGE), *page == i ? HELD : UP);
    W2D_CALL(w2d_l23_f_setButton)(BUTTON_CLOSE, UP);
    W2D_CALL(w2d_l23_f_refresh)();
}

/* 2.2.4 a619:09e0: a key saves the screen picture, a button closes or shows a page, the scroll bar scrolls the
   new-units list, help shows the dialog's help. Always 0. */
int16_t w2d_statsReportEvent(const int16_t *event)
{
    const int16_t message = event[1];
    switch (event[0]) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l23_f_capture)();
        break;
    case EVENT_BUTTON:
        if (message == BUTTON_CLOSE)
            W2D_CALL(w2d_l23_f_closeReport)();
        else if (message >= BUTTON_FIRST_PAGE && message < BUTTON_FIRST_PAGE + PAGES)
            W2D_CALL(w2d_l23_f_pageButton)((int16_t)(message - BUTTON_FIRST_PAGE));
        break;
    case EVENT_SCROLL:
        W2D_CALL(w2d_l23_f_unitScroll)(event[3]);
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l23_f_viewHelp)(L23F_VIEW, (const uint8_t *)event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 a619:0a85: the pointer cursor. */
void w2d_statsReportCursor(void)
{
    W2D_CALL(w2d_l23_f_setCursor)(1);
}

/* 2.2.4 a619:0a92: the dialog's second stage, and a redraw when it comes back to the top. */
void w2d_statsReportPrePost(int16_t phase)
{
    if (phase == PHASE_STAGE) {
        W2D_CALL(w2d_l23_f_dialogStage)(L23F_VIEW);
    } else if (phase == PHASE_REDRAW) {
        W2D_CALL(w2d_l23_f_openReport)(1);
        W2D_CALL(w2d_l23_f_notifyView)();
    }
}

/* 2.2.4 a619:0ae5: the draw handler does nothing (the dialog is drawn by a619:005e). */
void w2d_statsReportDraw(void)
{
}

/* 2.2.4 a619:0aea: a side's gold changed; the gold and winning pages are redrawn when the report is on top. */
void w2d_notifyStatsReportGold(const int16_t *page)
{
    if (W2D_CALL(w2d_l23_f_viewId)() == L23F_TOP_VIEW && (*page == L23F_GOLD || *page == L23F_WINNING))
        W2D_CALL(w2d_l23_f_openReport)(1);
}

/* 2.2.4 a619:0b10: a city changed; the report on top is redrawn (the gold and new-units pages only redraw
   their small map). */
void w2d_notifyStatsReportCity(const int16_t *page)
{
    if (W2D_CALL(w2d_l23_f_viewId)() != L23F_TOP_VIEW)
        return;
    switch ((uint16_t)*page) {
    case L23F_ARMIES:
    case L23F_CITIES:
    case L23F_WINNING:
        W2D_CALL(w2d_l23_f_openReport)(1);
        break;
    case L23F_GOLD:
        W2D_CALL(w2d_l23_f_mapBegin)(1, 1, 0, 0);
        break;
    case L23F_UNITS:
        W2D_CALL(w2d_l23_f_mapBegin)(0, 1, 0, 0);
        W2D_CALL(w2d_l23_f_showCities)(0, 0, -1);
        break;
    default:
        break;
    }
}
