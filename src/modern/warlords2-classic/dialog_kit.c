#include "dialog_kit.h"
#include <stdio.h>

#include "dialog_draw.h"

enum {
    BOX_DIALOG = 1, BOX_SCREEN = 5, BOX_OK = 189, BOX_CANCEL = 190, BOX_FIELD = 191,
    LIST_DIALOG = 3, LIST_SCREEN = 2, FIRST_ROW = 114, PAGE_BACK = 119, PAGE_FORWARD = 120,
    LINE_BACK = 121, LINE_FORWARD = 122, LIST_OK = 123, LIST_CANCEL = 124,
    DELETE_KEY = 0x153, KEY_181 = 0x181
};

/* DS 0x1528 (Esc) and 0x1570 (Enter): the buttons those keys press. */
static const int esc_buttons[] = {251, 292, 294, 330, 331, 333, 172, 356, 359, 368, 370, 421, 424,
                                  396, 426, 458, 469, 282, 486, 484, 483, 475, 489, 490, 495, 0};
static const int enter_buttons[] = {285, 251, 292, 294, 330, 331, 332, 172, 356, 359, 368, 370, 396,
                                    421, 424, 425, 457, 469, 282, 485, 484, 483, 474, 489, 490, 495, 0};

int w2c_dialogKey(W2cUi *ui, int key)
{
    if (key >= 'A' && key <= 'Z') return -1;
    const int *list = key == 27 ? esc_buttons : key == 13 ? enter_buttons : NULL;
    for (; list && *list; ++list) {
        const W2cButton *b = w2c_uiButton(ui, *list);
        if (b && b->active == 1 && b->look == 1) return b->id;
    }
    if (key != 27 && key != DELETE_KEY && key != KEY_181) w2c_uiDing(ui);
    return -1;
}

int w2c_dialogNextPress(W2cUi *ui, W2cMenuBar *bar)
{
    W2Event e;
    for (;;) {
        int id = -1;
        switch (w2c_uiNextEvent(ui, &e)) {
        case W2_EVENT_CLOSED: return -1;
        case W2_EVENT_NONE:
            w2c_menuIdle(bar, ui);
            w2c_uiTrackHeld(ui);
            break;
        case W2_EVENT_MOVE: w2c_uiTrackHeld(ui); break;
        case W2_EVENT_LEFT_DOWN:
            if (ui->held < 0) w2c_uiPress(ui, w2c_uiButtonAt(ui, e.x, e.y));
            break;
        case W2_EVENT_LEFT_UP:
            if (ui->held >= 0) id = w2c_uiRelease(ui);
            break;
        case W2_EVENT_RIGHT_DOWN:
            if (ui->held < 0) printf("%.1f ms: Right button: would show help\n", w2_screenMillis(ui->screen));
            break;
        case W2_EVENT_KEY: id = w2c_dialogKey(ui, e.key); break;
        default: break;
        }
        if (id >= 0) {
            w2c_uiSetLook(ui, id, 1);
            return id;
        }
    }
}

void w2c_messageBoxDraw(W2cUi *ui, const char *title, const char *const lines[4])
{
    /* DS 0x2316 + 0x10 * n: the rows for one to four lines. */
    static const int rows[4][4] = {{150}, {150, 173}, {150, 173, 196}, {140, 163, 186, 209}};
    if (!w2c_dialogOpen(ui, BOX_DIALOG)) return;
    if (title) w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE36, 15, 0, 3), 320, 92, title);
    int n = 0;
    for (int i = 0; i < 4; ++i) n += lines[i] != NULL;
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
    for (int i = 0, k = 0; i < 4; ++i)
        if (lines[i]) w2c_uiTextCentred(ui, font, 320, rows[n - 1][k++], lines[i]);
}

void w2c_messageBoxLooks(W2cUi *ui)
{
    w2c_uiSetLook(ui, BOX_OK, 1);
    w2c_uiSetLook(ui, BOX_CANCEL, 1);
    w2c_uiHide(ui, BOX_FIELD);
}

int w2c_messageBox(W2cUi *ui, W2cMenuBar *bar, const char *title, const char *const lines[4])
{
    w2c_messageBoxDraw(ui, title, lines);
    if (!w2c_uiUseScreen(ui, BOX_SCREEN)) {
        w2c_dialogClose(ui);
        return W2C_ANSWER_CLOSED;
    }
    w2c_messageBoxLooks(ui);
    int answer = W2C_ANSWER_CLOSED;
    while (answer == W2C_ANSWER_CLOSED) {
        int id = w2c_dialogNextPress(ui, bar);
        if (id < 0) break;
        if (id == BOX_OK) answer = W2C_ANSWER_YES;
        else if (id == BOX_CANCEL) answer = W2C_ANSWER_NO;
    }
    w2c_dialogClose(ui); /* 7b4c:0312 */
    return answer;
}

void w2c_listPickerRows(W2cUi *ui, const W2cPicker *p)
{
    W2cRect r = {106, 70, 180, 110};
    w2c_uiFill(ui, r.x, r.y, r.w, r.h, 3);
    w2c_drawBevel(ui, r, 4, 2);
    for (int i = 0; i < W2C_PICK_ROWS; ++i) {
        if (p->shown[i] < 0 || p->shown[i] >= p->count) continue;
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, i == p->highlight ? 15 : 2, 0, 3);
        w2c_uiText(ui, font, 112, 74 + 20 * i, p->names[p->shown[i]]);
    }
}

void w2c_listPickerDraw(W2cUi *ui, const W2cPicker *p)
{
    if (!w2c_dialogOpen(ui, LIST_DIALOG)) return;
    if (p->title) w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3), 196, 52, p->title);
    w2c_listPickerRows(ui, p);
}

void w2c_listPickerLooks(W2cUi *ui, const W2cPicker *p)
{
    for (int i = 0; i < W2C_PICK_ROWS; ++i) w2c_uiSetLook(ui, FIRST_ROW + i, 1);
    if (p->count < 6) {
        for (int id = PAGE_BACK; id <= LINE_FORWARD; ++id) w2c_uiHide(ui, id);
    } else {
        int back = p->shown[0] < 1 ? 2 : 1;
        int last = p->shown[W2C_PICK_ROWS - 1];
        int forward = last >= p->count - 1 || last < 0 ? 2 : 1;
        w2c_uiSetLook(ui, PAGE_BACK, back);
        w2c_uiSetLook(ui, LINE_BACK, back);
        w2c_uiSetLook(ui, PAGE_FORWARD, forward);
        w2c_uiSetLook(ui, LINE_FORWARD, forward);
    }
    w2c_uiSetLook(ui, LIST_OK, 1);
    w2c_uiSetLook(ui, LIST_CANCEL, 1);
}

static void redraw(W2cUi *ui, const W2cPicker *p)
{
    w2c_listPickerRows(ui, p);
    w2c_listPickerLooks(ui, p);
}

void w2c_listPickerRow(W2cUi *ui, W2cPicker *p, int row)
{
    if (p->shown[row] >= 0) {
        p->highlight = row;
        w2c_listPickerRows(ui, p);
    }
    w2c_listPickerLooks(ui, p);
}

void w2c_listPickerLineBack(W2cUi *ui, W2cPicker *p)
{
    for (int i = W2C_PICK_ROWS - 1; i > 0; --i) p->shown[i] = p->shown[i - 1];
    p->shown[0]--;
    if (++p->highlight > W2C_PICK_ROWS - 1) p->highlight = W2C_PICK_ROWS - 1;
    redraw(ui, p);
}

void w2c_listPickerLineForward(W2cUi *ui, W2cPicker *p)
{
    for (int i = 0; i < W2C_PICK_ROWS - 1; ++i) p->shown[i] = p->shown[i + 1];
    p->shown[W2C_PICK_ROWS - 1]++;
    if (--p->highlight < 0) p->highlight = 0;
    redraw(ui, p);
}

void w2c_listPickerPageBack(W2cUi *ui, W2cPicker *p)
{
    int n = p->shown[0] < W2C_PICK_ROWS ? p->shown[0] : W2C_PICK_ROWS;
    for (int i = 0; i < W2C_PICK_ROWS; ++i) p->shown[i] -= n;
    redraw(ui, p);
}

void w2c_listPickerPageForward(W2cUi *ui, W2cPicker *p)
{
    int n = p->count - p->shown[W2C_PICK_ROWS - 1] - 1;
    if (n > W2C_PICK_ROWS) n = W2C_PICK_ROWS;
    for (int i = 0; i < W2C_PICK_ROWS; ++i) p->shown[i] += n;
    redraw(ui, p);
}

int w2c_listPicker(W2cUi *ui, W2cMenuBar *bar, const char *title, const char (*names)[W2C_PICK_NAME], int count,
                   int highlight)
{
    W2cPicker p = {title, names, count, {0}, highlight};
    for (int k = 0; k < W2C_PICK_ROWS; ++k) p.shown[k] = k < count ? k : -1;
    while (p.highlight >= W2C_PICK_ROWS) {
        p.highlight--;
        for (int k = 0; k < W2C_PICK_ROWS; ++k) p.shown[k]++;
    }
    w2c_listPickerDraw(ui, &p);
    if (!w2c_uiUseScreen(ui, LIST_SCREEN)) {
        w2c_dialogClose(ui);
        return W2C_PICK_CLOSED;
    }
    w2c_listPickerLooks(ui, &p);
    for (;;) {
        int id = w2c_dialogNextPress(ui, bar);
        if (id < 0) {
            w2c_dialogClose(ui);
            return W2C_PICK_CLOSED;
        }
        if (id >= FIRST_ROW && id < FIRST_ROW + W2C_PICK_ROWS) w2c_listPickerRow(ui, &p, id - FIRST_ROW);
        else if (id == PAGE_BACK) w2c_listPickerPageBack(ui, &p);
        else if (id == PAGE_FORWARD) w2c_listPickerPageForward(ui, &p);
        else if (id == LINE_BACK) w2c_listPickerLineBack(ui, &p);
        else if (id == LINE_FORWARD) w2c_listPickerLineForward(ui, &p);
        else if (id == LIST_OK || id == LIST_CANCEL) {
            w2c_dialogClose(ui); /* 01ab, 01d4 */
            return id == LIST_OK ? p.shown[p.highlight] : W2C_PICK_CANCEL;
        }
    }
}
