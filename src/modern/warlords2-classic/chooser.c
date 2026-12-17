#include "chooser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* WARLORD2.EXE 1.02a 7f6f:058d and 0725 (open), 54b4:0000 and 06b8 (the
 * dialog box, 1.02 54f6:0000 and 069c), 09a6 (the crystal ball), 0d55 (the
 * list), 0a96 (button looks), 0b50 (row), 0bb0, 0c21, 0c91, 0ced (arrows),
 * 0b8e (OK), 0ba0 (Cancel), 0963 (close), 17c0:0064 and 03ef (keys). */

enum {
    CHOOSER_SCREEN = 29, NEWSCEN_PICTURE = 59, MAX_SCENARIOS = 30, ROWS = 7,
    UP = 470, DOWN = 471, PAGE_UP = 472, PAGE_DOWN = 473, OK = 474, CANCEL = 475, FIRST_ROW = 476,
    DELETE_KEY = 0x153, KEY_181 = 0x181
};
/* Dialog 0x13 (DS 06a8 + 0x13 * 8, 0638 + 0x13 * 4) and its picture. */
enum { BOX_X = 80, BOX_Y = 45, BOX_W = 480, BOX_H = 360 };
enum { BALL_X = 288, BALL_Y = 100, BALL_W = 256, BALL_H = 212, INFO_X = 416 };
enum { LIST_X = 112, LIST_Y = 153, LIST_W = 136, LIST_H = 140, ROW_H = 20 };

typedef struct {
    int x, y, w, h;
    uint8_t *pixels;
} Saved;

typedef struct {
    W2cUi *ui;
    W2cMenuBar *bar;
    W2cNewGame *game;
    W2cScenario records[MAX_SCENARIOS];
    int count;              /* DS 5d12 */
    int rows[ROWS];         /* DS 5d14: the scenario on each row, -1 for none */
    int row;                /* DS 5d18: the highlighted row */
    int current;            /* DS 2a6d: the scenario shown in the ball */
    Saved under, ball;
    int result;             /* -1 while open */
} Chooser;

/* DS 2a6f: the top row the list was last cleared for. Kept from one opening
 * to the next as in the original, so a list whose top has not changed is
 * drawn over the dialog picture without clearing it first. */
static int last_top = -1;

static void default_frame(W2cUi *ui, int id);

static int save(W2cUi *ui, Saved *s, int x, int y, int w, int h)
{
    s->x = x, s->y = y, s->w = w, s->h = h;
    s->pixels = malloc((size_t)w * h);
    if (!s->pixels) return 0;
    for (int r = 0; r < h; ++r) memcpy(s->pixels + r * w, ui->scene + (y + r) * W2_SCREEN_WIDTH + x, (size_t)w);
    return 1;
}

static void put_back(W2cUi *ui, const Saved *s)
{
    if (!s->pixels) return;
    for (int r = 0; r < s->h; ++r)
        memcpy(ui->scene + (s->y + r) * W2_SCREEN_WIDTH + s->x, s->pixels + r * s->w, (size_t)s->w);
    ui->dirty = 1;
}

static void drop(Saved *s)
{
    free(s->pixels);
    s->pixels = NULL;
}

/* 54b4:0000 for dialog 0x13: saves the screen under the box and its
 * shadow, draws NEWSCEN.PCK and a black frame with a two-pixel shadow
 * (2163:01bf, 212f:02bb and 02f2). */
static int w2c_openScenarioChooserBox(Chooser *c)
{
    W2cUi *ui = c->ui;
    const W2cImage *picture = w2c_uiPicture(ui, NEWSCEN_PICTURE);
    if (!picture || !save(ui, &c->under, BOX_X - 16, BOX_Y - 1, BOX_W + 32, BOX_H + 4)) return 0;
    w2c_uiBlit(ui, picture, 0, 0, BOX_W, BOX_H, BOX_X, BOX_Y);
    int x = BOX_X - 1, y = BOX_Y - 1, w = BOX_W + 2, h = BOX_H + 2;
    w2c_uiFill(ui, x, y, w, 1, 0);
    w2c_uiFill(ui, x, y + h - 1, w, 1, 0);
    w2c_uiFill(ui, x, y, 1, h, 0);
    w2c_uiFill(ui, x + w - 1, y, 1, h, 0);
    w2c_uiFill(ui, x + 2, y + h, w, 2, 0);
    w2c_uiFill(ui, x + w, y + 2, 2, h, 0);
    return 1;
}

/* 0d55: the seven rows, the highlighted one white, the others colour 5. */
static void w2c_drawScenarioChooserList(Chooser *c)
{
    W2cUi *ui = c->ui;
    if (c->rows[0] != last_top) w2c_uiFill(ui, LIST_X, LIST_Y, LIST_W, LIST_H, 0);
    last_top = c->rows[0];
    for (int i = 0; i < ROWS; ++i) {
        if (c->rows[i] < 0) continue;
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, i == c->row ? 15 : 5, 0, 3);
        w2c_uiText(ui, font, LIST_X, LIST_Y + i * ROW_H, c->records[c->rows[i]].name);
    }
}

/* 09a6: the ball cleared, then the scenario's name, description, cities,
 * ruins and players. */
static void w2c_drawScenarioChooserInfo(Chooser *c, int list_too)
{
    W2cUi *ui = c->ui;
    const W2cScenario *r = &c->records[c->current];
    char number[8];
    if (!list_too) w2c_drawScenarioChooserList(c);
    put_back(ui, &c->ball);
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 5, 0, 3);
    w2c_uiTextCentred(ui, font, INFO_X, 101, r->name);
    w2c_uiTextCentred(ui, font, INFO_X, 174, r->description);
    snprintf(number, sizeof(number), "%d", r->cities);       /* 7ecb:0103, right edge */
    w2c_uiText(ui, font, 368 - w2c_textWidth(font, number, (int)strlen(number)), 234, number);
    snprintf(number, sizeof(number), "%d", r->ruins);
    w2c_uiText(ui, font, 472, 234, number);
    snprintf(number, sizeof(number), "%d", r->players);
    w2c_uiTextCentred(ui, font, INFO_X, 254, number);
}

/* 0a96: the arrows greyed at the ends of the list. */
static void w2c_setScenarioChooserLooks(Chooser *c)
{
    W2cUi *ui = c->ui;
    int up = c->rows[0] <= 0 ? 2 : 1;
    int down = c->rows[6] >= c->count - 1 || c->rows[6] < 0 ? 2 : 1;
    for (int i = 0; i < ROWS; ++i) w2c_uiSetLook(ui, FIRST_ROW + i, 1);
    w2c_uiSetLook(ui, PAGE_UP, up);
    w2c_uiSetLook(ui, UP, up);
    w2c_uiSetLook(ui, DOWN, down);
    w2c_uiSetLook(ui, PAGE_DOWN, down);
    w2c_uiSetLook(ui, OK, 1);
    w2c_uiSetLook(ui, CANCEL, 1);
    default_frame(ui, OK);
}

/* 1a16:0001 while a dialog is up: the Enter button (DS 1570 list) gets a
 * black two-line frame with cut corners, 2 and 3 pixels out. */
static void default_frame(W2cUi *ui, int id)
{
    const W2cButton *b = w2c_uiButton(ui, id);
    if (!b || !b->active) return;
    int x = b->x - 2, y = b->y - 2, w = b->w + 3, h = b->h + 3;
    for (int pass = 0; pass < 2; ++pass, --x, --y, w += 2, h += 2) {
        w2c_uiFill(ui, x + 1, y, w - 2, 1, 0);
        w2c_uiFill(ui, x + w - 1, y, 1, 2, 0);
        w2c_uiFill(ui, x + w - 1, y + 1, 2, 1, 0);
        w2c_uiFill(ui, x + w, y + 1, 1, h - 2, 0);
        w2c_uiFill(ui, x + w - 1, y + h - 1, 2, 1, 0);
        w2c_uiFill(ui, x + w - 1, y + h - 1, 1, 2, 0);
        w2c_uiFill(ui, x + 1, y + h, w - 2, 1, 0);
        w2c_uiFill(ui, x + 1, y + h - 1, 1, 2, 0);
        w2c_uiFill(ui, x, y + h - 1, 2, 1, 0);
        w2c_uiFill(ui, x, y + 1, 1, h - 2, 0);
        w2c_uiFill(ui, x, y + 1, 2, 1, 0);
        w2c_uiFill(ui, x + 1, y, 1, 2, 0);
    }
}

/* 0bb0 (470): the list moves down a row; the highlight stays on its
 * scenario unless that falls off the bottom. */
static void w2c_chooserScrollLineUp(Chooser *c)
{
    for (int i = ROWS - 1; i > 0; --i) c->rows[i] = c->rows[i - 1];
    c->rows[0]--;
    if (++c->row >= ROWS) {
        c->row = ROWS - 1;
        c->current = c->rows[ROWS - 1];
        w2c_drawScenarioChooserInfo(c, 1);
    }
}

/* 0c21 (471): the list moves up a row. */
static void w2c_chooserScrollLineDown(Chooser *c)
{
    for (int i = 0; i < ROWS - 1; ++i) c->rows[i] = c->rows[i + 1];
    c->rows[ROWS - 1]++;
    if (--c->row < 0) {
        c->row = 0;
        c->current = c->rows[0];
        w2c_drawScenarioChooserInfo(c, 1);
    }
}

/* 0c91 (472) and 0ced (473): a page of up to seven rows; the highlighted
 * row keeps its place and shows the scenario now on it. */
static void scroll_page(Chooser *c, int down)
{
    int n = down ? c->count - c->rows[ROWS - 1] - 1 : c->rows[0];
    if (n > ROWS) n = ROWS;
    for (int i = 0; i < ROWS; ++i) c->rows[i] += down ? n : -n;
    c->current = c->rows[c->row];
    w2c_drawScenarioChooserInfo(c, 1);
}

static void w2c_chooserPageUp(Chooser *c) { scroll_page(c, 0); }
static void w2c_chooserPageDown(Chooser *c) { scroll_page(c, 1); }

/* 0963 then 067c: the dialog closed (54b4:06b8 puts the screen back); OK
 * keeps the scenario in the ball. */
static void finish(Chooser *c, int picked)
{
    put_back(c->ui, &c->under);
    if (picked >= 0) {
        c->game->scenario = picked;
        c->game->record = c->records[picked];
        c->game->random_map = 0;
    }
    c->result = W2C_SCREEN_DONE;
}

static void act(Chooser *c, int id)
{
    if (id < 0) return;
    w2c_uiSetLook(c->ui, id, 1);
    if (id == OK) finish(c, c->current);
    else if (id == CANCEL) finish(c, -1);
    else if (id >= FIRST_ROW && id < FIRST_ROW + ROWS) {   /* 0b50 */
        int i = id - FIRST_ROW;
        if (c->rows[i] < 0) return;
        c->row = i;
        w2c_drawScenarioChooserList(c);
        c->current = c->rows[i];
        w2c_drawScenarioChooserInfo(c, 1);
        w2c_setScenarioChooserLooks(c);
        return;
    } else if (id == UP) w2c_chooserScrollLineUp(c);
    else if (id == DOWN) w2c_chooserScrollLineDown(c);
    else if (id == PAGE_UP) w2c_chooserPageUp(c);
    else if (id == PAGE_DOWN) w2c_chooserPageDown(c);
    else return;
    if (c->result < 0) {
        w2c_drawScenarioChooserList(c);
        w2c_setScenarioChooserLooks(c);
    }
}

/* 17c0:0064 while a dialog is up (DS 167e set): no menu keys; Esc and
 * Enter press Cancel and OK when they are normal, capitals are ignored and
 * every other key dings (17c0:03ef). */
static void key(Chooser *c, int k)
{
    W2cButton *b = NULL;
    if (k >= 'A' && k <= 'Z') return;
    if (k == 27) b = w2c_uiButton(c->ui, CANCEL);
    else if (k == 13) b = w2c_uiButton(c->ui, OK);
    if (b && b->look == 1) act(c, b->id);
    else if (k != 27 && k != DELETE_KEY && k != KEY_181) w2c_uiDing(c->ui);
}

static W2cScreenResult run(Chooser *c)
{
    W2cUi *ui = c->ui;
    W2Event e;
    while (c->result < 0) {
        switch (w2c_uiNextEvent(ui, &e)) {
        case W2_EVENT_CLOSED: return W2C_SCREEN_CLOSED;
        case W2_EVENT_NONE:
            w2c_menuIdle(c->bar, ui);
            w2c_uiTrackHeld(ui);
            break;
        case W2_EVENT_MOVE: w2c_uiTrackHeld(ui); break;
        case W2_EVENT_LEFT_DOWN:
            if (ui->held < 0) w2c_uiPress(ui, w2c_uiButtonAt(ui, e.x, e.y));
            break;
        case W2_EVENT_LEFT_UP:
            if (ui->held >= 0) act(c, w2c_uiRelease(ui));
            break;
        case W2_EVENT_RIGHT_DOWN:
            if (ui->held < 0) printf("%.1f ms: Right button: would show help\n", w2_screenMillis(ui->screen));
            break;
        case W2_EVENT_KEY: key(c, e.key); break;
        default: break;
        }
    }
    return (W2cScreenResult)c->result;
}

W2cScreenResult w2c_runChooser(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game)
{
    static Chooser c;
    memset(&c, 0, sizeof(c));
    c.ui = ui;
    c.bar = bar;
    c.game = game;
    c.result = -1;
    while (c.count < MAX_SCENARIOS && w2c_readScenario(ui->install, c.count, &c.records[c.count])) ++c.count;
    if (!c.count || game->scenario < 0 || game->scenario >= c.count) return W2C_SCREEN_MISSING;
    if (!w2c_openScenarioChooserBox(&c)) return W2C_SCREEN_MISSING;
    if (!save(ui, &c.ball, BALL_X, BALL_Y, BALL_W, BALL_H) || !w2c_uiUseScreen(ui, CHOOSER_SCREEN)) {
        drop(&c.under);
        return W2C_SCREEN_MISSING;
    }
    c.row = game->scenario;
    for (int i = 0; i < ROWS; ++i) c.rows[i] = i < c.count ? i : -1;
    while (c.row >= ROWS) {
        c.row--;
        for (int i = 0; i < ROWS; ++i) c.rows[i]++;
    }
    c.current = game->scenario;
    w2c_drawScenarioChooserInfo(&c, 0);
    w2c_setScenarioChooserLooks(&c);
    W2cScreenResult result = run(&c);
    drop(&c.ball);
    drop(&c.under);
    return result;
}
