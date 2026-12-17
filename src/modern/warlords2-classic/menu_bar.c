#include "menu_bar.h"
#include <stdlib.h>
#include <string.h>

/* WARLORD2.EXE 1.02a 7add:0052 (build), 7add:029c (text colours),
 * 234a:0444 (drop-down), 234a:076d/0925 (frame, save and restore),
 * 234a:00e5 (menu loop), 234a:0263 (its keys), 234a:0f17 and 09f2 (XOR
 * highlights), 234a:0046 and 0ff6 (keys). */

#define TICK_MS (1000.0 / 18.2065)
enum { HIDDEN = 10000, BAR_Y = 0, TITLE_COLOR = 7, ITEM_COLOR = 15 };

typedef enum { STYLE_MEASURE = 0, STYLE_ENABLED = 1, STYLE_DISABLED = 2 } Style;

static W2cFont *w2c_setMenuBarTextStyle(W2cUi *ui, Style s)
{
    static const int colors[3][3] = {{0, 8, 8}, {0, 15, 15}, {3, 15, 15}};
    return w2c_uiFont(ui, W2C_FONT_TEXT, colors[s][0], colors[s][1], colors[s][2]);
}

static int width(W2cFont *font, const char *text) { return w2c_textWidth(font, text, (int)strlen(text)); }

static int separator(const W2cMenuItem *item) { return item->text[0] == '%'; }

void w2c_menuBuild(W2cMenuBar *bar, W2cUi *ui)
{
    memset(bar, 0, sizeof(*bar));
    W2cFont *font = w2c_setMenuBarTextStyle(ui, STYLE_ENABLED);
    bar->height = font->height;
    int x = 8;
    for (int m = 0; m < W2C_MENUS; ++m) {
        W2cMenuState *s = &bar->menus[m];
        int w = (width(font, w2c_menus[m].title) + 7) / 8 * 8;
        s->x = x;
        s->width = w + 8;
        x += w + 16;
        /* 234a:115b: every item enabled, bit 0 never. */
        int bit = 1;
        for (int i = 0; i < w2c_menus[m].count; ++i)
            if (!separator(&w2c_menus[m].items[i])) s->enabled |= 1u << bit++;
    }
    bar->end_x = x;
    bar->open = 0;
    bar->item = 1;
    bar->last_open = 0;
    bar->last_item = 1;
    bar->lit = bar->lit_item = W2C_NO_ITEM;
}

void w2c_menuFree(W2cMenuBar *bar)
{
    free(bar->saved);
    bar->saved = NULL;
}

static void w2c_drawMenuBarTitles(W2cMenuBar *bar, W2cUi *ui)
{
    for (int m = W2C_MENUS - 1; m >= 0; --m) {
        W2cFont *font = w2c_setMenuBarTextStyle(ui, bar->menus[m].enabled ? STYLE_ENABLED : STYLE_DISABLED);
        w2c_uiText(ui, font, bar->menus[m].x + 2, 1, w2c_menus[m].title);
    }
}

void w2c_menuDrawBar(W2cMenuBar *bar, W2cUi *ui)
{
    w2c_uiFill(ui, 0, 0, W2_SCREEN_WIDTH, bar->height + 2, 15);
    bar->lit = W2C_NO_ITEM;
    w2c_drawMenuBarTitles(bar, ui);
}

void w2c_menuEnable(W2cMenuBar *bar, int menu, int on)
{
    for (int m = 0; m < W2C_MENUS; ++m)
        if (menu < 0 || m == menu) bar->menus[m].enabled = on ? 0xffffffu : 0;
}

void w2c_menuEnableCommand(W2cMenuBar *bar, int command, int on)
{
    for (int m = 0; m < W2C_MENUS; ++m)
        for (int i = 0, bit = 1; i < w2c_menus[m].count; ++i) {
            if (separator(&w2c_menus[m].items[i])) continue;
            if (w2c_menus[m].items[i].command == command) {
                bar->menus[m].enabled &= ~(1u << bit);
                if (on) bar->menus[m].enabled |= 1u << bit;
            }
            ++bit;
        }
}

static int item_on(const W2cMenuBar *bar, int m, int bit)
{
    return bit >= 0 && bit < 32 && ((bar->menus[m].enabled >> bit) & 1);
}

/* 234a:0f17: XOR the old title off and the new one on. */
static void w2c_menuHighlightTitle(W2cMenuBar *bar, W2cUi *ui, int m)
{
    if (m == bar->lit) return;
    if (bar->lit != W2C_NO_ITEM)
        w2c_uiXor(ui, bar->menus[bar->lit].x, BAR_Y, bar->menus[bar->lit].width, bar->height + 1, TITLE_COLOR);
    if (m != W2C_NO_ITEM) w2c_uiXor(ui, bar->menus[m].x, BAR_Y, bar->menus[m].width, bar->height + 1, TITLE_COLOR);
    bar->lit = m;
}

static int drop_x(const W2cMenuBar *bar, int m) { return bar->menus[m].x; }
static int drop_y(const W2cMenuBar *bar) { return bar->height + 3; }

/* 234a:0444, first pass: the drop-down's size and item positions. */
static void measure(W2cMenuBar *bar, W2cUi *ui, int m)
{
    W2cMenuState *s = &bar->menus[m];
    W2cFont *font = w2c_setMenuBarTextStyle(ui, STYLE_MEASURE);
    int bit = 1, widest_shortcut = 0;
    for (int i = 0; i < 32; ++i) s->item_y[i] = HIDDEN;
    s->drop_w = 0;
    s->drop_h = 2;
    s->shortcut_x = 0;
    for (int i = 0; i < w2c_menus[m].count; ++i) {
        const W2cMenuItem *item = &w2c_menus[m].items[i];
        if (separator(item)) {
            s->drop_h += 2;
            continue;
        }
        int x = 12;     /* room for a check mark */
        s->item_y[bit] = item_on(bar, m, bit) ? s->drop_h - 1 : HIDDEN;
        ++bit;
        x += width(font, item->text);
        if (item->shortcut) {
            if (x + 5 > s->shortcut_x) s->shortcut_x = x + 5;
            x += 5;
            if (s->shortcut_x < x) s->shortcut_x = x;
            else x = s->shortcut_x;
            int w = width(font, item->shortcut);
            if (w > widest_shortcut) widest_shortcut = w;
            x += widest_shortcut;
        }
        x += 5;
        if (s->drop_w < x) s->drop_w = x;
        s->drop_h += font->height + 2;
    }
    s->drop_h += 1;
}

/* 234a:076d: save what is under it, then the white box, black border and
 * the one-pixel shadow right and below. */
static int w2c_menuDrawDropdownFrame(W2cMenuBar *bar, W2cUi *ui, int m)
{
    const W2cMenuState *s = &bar->menus[m];
    int x = drop_x(bar, m), y = drop_y(bar), w = s->drop_w, h = s->drop_h;
    free(bar->saved);
    bar->saved = malloc((size_t)w * h);
    if (!bar->saved) return 0;
    for (int r = 0; r < h; ++r) memcpy(bar->saved + r * w, ui->scene + (y + r) * W2_SCREEN_WIDTH + x, (size_t)w);
    w2c_uiFill(ui, x + 1, y, w - 3, h - 2, 15);
    w2c_uiFill(ui, x, y + h - 2, w - 2, 1, 0);
    w2c_uiFill(ui, x + 2, y + h - 1, w - 2, 1, 0);
    w2c_uiFill(ui, x, y, 1, h - 2, 0);
    w2c_uiFill(ui, x + w - 2, y, 1, h - 1, 0);
    w2c_uiFill(ui, x + w - 1, y + 1, 1, h - 1, 0);
    return 1;
}

static void w2c_menuRestoreDropdownUnder(W2cMenuBar *bar, W2cUi *ui, int m)
{
    const W2cMenuState *s = &bar->menus[m];
    int x = drop_x(bar, m), y = drop_y(bar);
    for (int r = 0; bar->saved && r < s->drop_h; ++r)
        memcpy(ui->scene + (y + r) * W2_SCREEN_WIDTH + x, bar->saved + r * s->drop_w, (size_t)s->drop_w);
    free(bar->saved);
    bar->saved = NULL;
    ui->dirty = 1;
}

static void draw_drop(W2cMenuBar *bar, W2cUi *ui, int m)
{
    measure(bar, ui, m);
    if (!w2c_menuDrawDropdownFrame(bar, ui, m)) return;
    const W2cMenuState *s = &bar->menus[m];
    int x = drop_x(bar, m), y = drop_y(bar), ty = 2, bit = 1;
    for (int i = 0; i < w2c_menus[m].count; ++i) {
        const W2cMenuItem *item = &w2c_menus[m].items[i];
        if (separator(item)) {
            w2c_uiFill(ui, x + 1, y + ty - 1, s->drop_w - 2, 1, 0);
            ty += 2;
            continue;
        }
        W2cFont *font = w2c_setMenuBarTextStyle(ui, item_on(bar, m, bit) ? STYLE_ENABLED : STYLE_DISABLED);
        ++bit;
        w2c_uiText(ui, font, x + 3, y + ty, item->text);
        if (item->shortcut) w2c_uiText(ui, font, x + s->shortcut_x, y + ty, item->shortcut);
        ty += font->height + 2;
    }
}

/* 234a:09f2: XOR the item bar under the old item off, the new one on. */
static void w2c_menuHighlightItem(W2cMenuBar *bar, W2cUi *ui, int m, int bit)
{
    if (bit == bar->lit_item) return;
    const W2cMenuState *s = &bar->menus[m];
    int x = drop_x(bar, m) + 1, y = drop_y(bar), w = s->drop_w - 3, h = bar->height + 1;
    if (bar->lit_item != W2C_NO_ITEM) w2c_uiXor(ui, x, y + s->item_y[bar->lit_item], w, h, ITEM_COLOR);
    if (bit != W2C_NO_ITEM) w2c_uiXor(ui, x, y + s->item_y[bit], w, h, ITEM_COLOR);
    bar->lit_item = bit;
}

static void open_menu(W2cMenuBar *bar, W2cUi *ui, int m)
{
    bar->lit_item = W2C_NO_ITEM;
    bar->open = m;
    w2c_menuHighlightTitle(bar, ui, m);
    draw_drop(bar, ui, m);
}

/* 234a:040b */
static void w2c_menuSwitchTitle(W2cMenuBar *bar, W2cUi *ui, int m)
{
    w2c_menuRestoreDropdownUnder(bar, ui, bar->open);
    open_menu(bar, ui, m);
}

static int w2c_menuFirstEnabledItem(const W2cMenuBar *bar, int m)
{
    for (int bit = 1; bit < 31; ++bit)
        if (item_on(bar, m, bit)) return bit;
    return W2C_NO_ITEM;
}

static int w2c_menuTitleAtPoint(const W2cMenuBar *bar, int x, int y)
{
    for (int m = W2C_MENUS - 1; m >= 0; --m)
        if (x >= bar->menus[m].x && x < bar->menus[m].x + bar->menus[m].width && y >= BAR_Y &&
            y < BAR_Y + bar->height + 2) return m;
    return W2C_NO_ITEM;
}

static int w2c_menuItemAtPoint(const W2cMenuBar *bar, int m, int x, int y)
{
    const W2cMenuState *s = &bar->menus[m];
    int dx = drop_x(bar, m), dy = drop_y(bar);
    for (int bit = 31; bit >= 0; --bit) {
        int top = dy + s->item_y[bit];
        if (s->item_y[bit] != HIDDEN && x >= dx && x < dx + s->drop_w && y >= top && y < top + bar->height + 1)
            return bit;
    }
    return W2C_NO_ITEM;
}

typedef enum { MODE_MOUSE = 1, MODE_KEYS = 2, MODE_PICK = 3, MODE_CANCEL = 4, MODE_CLOSED = 5 } Mode;

/* 234a:0263: keys while a menu is open from the keyboard. */
static Mode w2c_menuHandleOpenKey(W2cMenuBar *bar, W2cUi *ui, int key)
{
    int m = bar->open;
    switch (key) {
    case 13:
        bar->last_open = bar->open;
        bar->last_item = bar->item;
        return MODE_PICK;
    case 27:
        return MODE_CANCEL;
    case W2_KEY_UP:
        for (int bit = bar->item - 1; bar->item != W2C_NO_ITEM && bit >= 0; --bit)
            if (bar->menus[m].item_y[bit] != HIDDEN) {
                bar->item = bit;
                break;
            }
        break;
    case W2_KEY_DOWN:
        for (int bit = bar->item + 1; bar->item != W2C_NO_ITEM && bit < 31; ++bit)
            if (bar->menus[m].item_y[bit] != HIDDEN) {
                bar->item = bit;
                break;
            }
        break;
    case W2_KEY_LEFT:
    case W2_KEY_RIGHT: {
        int next = key == W2_KEY_LEFT ? m - 1 : m + 1;
        if (next < 0 || next >= W2C_MENUS) break;
        bar->item = w2c_menuFirstEnabledItem(bar, next);
        w2c_menuSwitchTitle(bar, ui, next);
        break;
    }
    default:
        break;
    }
    return MODE_KEYS;
}

/* 234a:00e5: runs an open menu; returns the picked item's key or 0. */
static int w2c_menuRunOpenDropdown(W2cMenuBar *bar, W2cUi *ui, Mode mode)
{
    int x, y;
    W2Event e;
    if (mode == MODE_MOUSE) {
        w2_screenMouse(ui->screen, &x, &y, NULL);
        bar->open = w2c_menuTitleAtPoint(bar, x, y);
    }
    if (bar->open == W2C_NO_ITEM) return 0;
    open_menu(bar, ui, bar->open);
    while (mode == MODE_KEYS) {
        /* 234a:0b9c: stay on the item if it is enabled, else the first. */
        if (!item_on(bar, bar->open, bar->item)) bar->item = w2c_menuFirstEnabledItem(bar, bar->open);
        W2EventType type = w2c_uiNextEvent(ui, &e);
        if (type == W2_EVENT_CLOSED) mode = MODE_CLOSED;
        else if (type >= W2_EVENT_LEFT_DOWN && type <= W2_EVENT_RIGHT_UP) mode = MODE_MOUSE;
        else if (type == W2_EVENT_KEY) mode = w2c_menuHandleOpenKey(bar, ui, e.key);
        if (mode == MODE_KEYS || mode == MODE_MOUSE) w2c_menuHighlightItem(bar, ui, bar->open, bar->item);
    }
    while (mode == MODE_MOUSE) {
        W2EventType type = w2c_uiNextEvent(ui, &e);
        if (type == W2_EVENT_CLOSED) mode = MODE_CLOSED;
        else if (type == W2_EVENT_LEFT_UP || type == W2_EVENT_RIGHT_UP) mode = MODE_PICK;
        /* 234a:03d7: follow the mouse across titles and items. */
        w2_screenMouse(ui->screen, &x, &y, NULL);
        int m = w2c_menuTitleAtPoint(bar, x, y);
        if (m != W2C_NO_ITEM && m != bar->open) w2c_menuSwitchTitle(bar, ui, m);
        bar->item = w2c_menuItemAtPoint(bar, bar->open, x, y);
        w2c_menuHighlightItem(bar, ui, bar->open, bar->item);
    }
    w2c_menuHighlightTitle(bar, ui, W2C_NO_ITEM);
    w2c_menuRestoreDropdownUnder(bar, ui, bar->open);
    bar->lit_item = W2C_NO_ITEM;
    if (mode == MODE_CLOSED) return -1;
    if (mode == MODE_CANCEL || bar->item == W2C_NO_ITEM) return 0;
    for (int i = 0, bit = 1; i < w2c_menus[bar->open].count; ++i) {
        const W2cMenuItem *item = &w2c_menus[bar->open].items[i];
        if (separator(item)) continue;
        if (bit++ == bar->item) return item->key;
    }
    return 0;
}

int w2c_menuMouse(W2cMenuBar *bar, W2cUi *ui)
{
    return w2c_menuRunOpenDropdown(bar, ui, MODE_MOUSE);
}

/* 234a:0ff6: a key an item stands for. */
static int w2c_menuMatchShortcutKey(W2cMenuBar *bar, W2cUi *ui, int key)
{
    for (int m = W2C_MENUS - 1; m >= 0; --m)
        for (int i = w2c_menus[m].count - 1, bit = 0; i >= 0; --i) {
            const W2cMenuItem *item = &w2c_menus[m].items[i];
            if (separator(item) || item->key != key) continue;
            for (int k = 0; k <= i; ++k) bit += !separator(&w2c_menus[m].items[k]);
            w2c_menuHighlightTitle(bar, ui, m);
            bar->lit_ms = w2_screenMillis(ui->screen);
            return item_on(bar, m, bit) ? key : 0;
        }
    w2c_menuIdle(bar, ui);
    return key;
}

int w2c_menuKey(W2cMenuBar *bar, W2cUi *ui, int *key)
{
    int m = W2C_NO_ITEM;
    if (*key != W2_KEY_F1 && *key != W2_KEY_INSERT) {
        for (int i = W2C_MENUS - 1; i >= 0 && m == W2C_NO_ITEM; --i)
            if (w2c_menus[i].alt_key == *key) m = i;
        if (m == W2C_NO_ITEM) {
            *key = w2c_menuMatchShortcutKey(bar, ui, *key);
            return 0;
        }
        bar->item = bar->last_open == m ? bar->last_item : w2c_menuFirstEnabledItem(bar, m);
        bar->open = m;
    }
    *key = w2c_menuRunOpenDropdown(bar, ui, MODE_KEYS);
    if (*key < 0) {
        *key = 0;
        return -1;
    }
    return 0;
}

void w2c_menuIdle(W2cMenuBar *bar, W2cUi *ui)
{
    if (bar->lit == W2C_NO_ITEM) return;
    double now = w2_screenMillis(ui->screen);
    if ((long)(now / TICK_MS) - (long)(bar->lit_ms / TICK_MS) >= 3) w2c_menuHighlightTitle(bar, ui, W2C_NO_ITEM);
}
