#include "dlane6_ui.h"

int16_t w2d_menuBarEnabled(uint8_t *on)
{
    return *on;
}

void w2d_enableMenuBar(uint8_t *on)
{
    *on = 1;
}

void w2d_disableMenuBar(uint8_t *on)
{
    *on = 0;
}

int16_t w2d_menuIndex(int16_t id, int16_t *count, int16_t *ids)
{
    int16_t i;
    for (i = 0; i < *count; ++i)
        if (ids[i] == id) return i;
    return -1;
}

void w2d_disableAllMenus(int16_t *count, uint8_t *enabled)
{
    int i;
    for (i = 0; i < *count; ++i) enabled[i] = 0;
    W2D_CALL(w2d_l6_bar)(0);
}

void w2d_setMenuEnabled(int16_t id, int16_t state, int16_t *count, int16_t *ids, uint8_t *enabled)
{
    int16_t i = w2d_menuIndex(id, count, ids);
    if (i >= 0 && (int8_t)enabled[i] != state) {
        enabled[i] = (uint8_t)state;
        W2D_CALL(w2d_l6_bar)(0);
    }
}

void w2d_setMenuItemEnabled(int16_t id, int16_t state, int16_t *count, int8_t *length, int16_t *items, uint8_t *labels, uint8_t *active)
{
    int i, j;
    for (i = 0; i < *count; ++i) {
        for (j = 0; j < length[i]; ++j) {
            int index = i * 10 + j;
            if (labels[index * 24] != 255 && items[index] == id) {
                active[index] = (uint8_t)state;
                return;
            }
        }
    }
}

void w2d_setMenuTitle(int16_t id, uint8_t *text, int16_t *count, int16_t *ids, uint8_t *titles)
{
    int16_t i = w2d_menuIndex(id, count, ids);
    if (i >= 0) {
        strncpy((char *)&titles[i * 24], (char *)text, 23);
        titles[i * 24 + 23] = 0;
    }
}

void w2d_setMenuItemText(int16_t id, uint8_t *text, int16_t *count, int8_t *length, int16_t *items, uint8_t *labels)
{
    int i, j;
    for (i = 0; i < *count; ++i) {
        for (j = 0; j < length[i]; ++j) {
            int index = i * 10 + j;
            if (labels[index * 24] != 255 && items[index] == id) {
                strncpy((char *)&labels[index * 24], (char *)text, 23);
                labels[index * 24 + 23] = 0;
                return;
            }
        }
    }
}

void w2d_splitMenuShortcut(uint8_t *text, uint8_t *label, uint8_t *shortcut)
{
    int16_t i, length;
    shortcut[0] = label[0] = 0;
    length = (int16_t)strlen((char *)text);
    for (i = 0; i < length; ++i) {
        if (i < length - 3 && text[i] == ' ' && text[i + 1] == '-' && text[i + 2] == ' ') {
            strcpy((char *)shortcut, (char *)&text[i + 3]);
            break;
        }
        label[i] = text[i];
    }
    label[i] = 0;
}

int16_t w2d_getMenuAt(int16_t x, int16_t y, int16_t *id, uint8_t *on, int16_t *height, int16_t *count, int16_t *ids, uint8_t *enabled, int16_t *left, int16_t *width)
{
    int i;
    *id = -1;
    if (!*on || y < 0 || y >= *height) return 0;
    for (i = 0; i < *count; ++i) {
        if ((int16_t)(left[i] - 4) <= x && x <= (int16_t)(left[i] + width[i] + 4) && enabled[i]) {
            *id = ids[i];
            return 1;
        }
    }
    return 0;
}

int16_t w2d_getMenuItemAt(int16_t x, int16_t y, int16_t *id, uint8_t *on, int16_t *height, int16_t *count, int16_t *ids, int16_t *current, int16_t *bounds, int8_t *length, int16_t *itemY, uint8_t *active, int16_t *items)
{
    int i, j;
    *id = -1;
    if (!*on || *current < 0) return 0;
    i = w2d_menuIndex(*current, count, ids);
    if (bounds[i] > x || x > bounds[20 + i]) return 0;
    for (j = 0; j < length[i]; ++j) {
        int index = 10 * i + j;
        if ((int16_t)(itemY[index] - 1) <= y && y <= (int16_t)(itemY[index] + *height + 1) && active[index]) {
            *id = items[index];
            return 1;
        }
    }
    return 0;
}

int16_t w2d_menuBarHeight(int16_t *height, uint8_t *show, int16_t *views)
{
    return *show && *views > 0 ? (int16_t)(*height + 1) : 0;
}

int16_t w2d_menuShortcut(int16_t key, uint8_t *on, int16_t *depth, int16_t *count, uint8_t *enabled, int8_t *length, uint8_t *active, int16_t *items, uint8_t *keys)
{
    int i, j;
    if (*on && *depth == 0) {
        for (i = 0; i < *count; ++i) {
            if (!enabled[i]) continue;
            for (j = 0; j < length[i]; ++j) {
                int index = 10 * i + j;
                if (active[index] && keys[index] == key) return items[index];
            }
        }
    }
    return -1;
}

void w2d_setDisabledMenuColor(int16_t color, int16_t *disabled)
{
    *disabled = color;
}

void w2d_setMenuBarCallback(uint32_t callback, uint32_t *slot)
{
    *slot = callback;
}

int16_t w2d_getMouseCursor(int16_t *current)
{
    return *current;
}

void w2d_drawMenuBar(int16_t paint, int16_t *count, uint8_t *enabled, int16_t *height, int16_t *left, uint8_t *titles, int16_t *style, uint32_t *callback)
{
    int i;
    if (paint) {
        W2D_CALL(w2d_l6_setColor)(style[3]);
        W2D_CALL(w2d_l6_fill)(0, 0, 639, (int16_t)(*height + 1));
        if (*callback) W2D_CALL(w2d_l6_extraBar)();
    }
    for (i = 0; i < *count; ++i) {
        W2D_CALL(w2d_l6_font)(style[0], enabled[i] ? style[1] : style[5], 0, 0, 0);
        W2D_CALL(w2d_l6_left)(left[i], 1, &titles[24 * i]);
    }
}

void w2d_highlightMenuTitle(int16_t id, int16_t selected, int16_t *count, int16_t *ids, int16_t *height, int16_t *left, int16_t *width, uint8_t *titles, int16_t *style)
{
    int i = w2d_menuIndex(id, count, ids);
    W2D_CALL(w2d_l6_setColor)(selected ? style[4] : style[3]);
    W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_fill)((int16_t)(left[i] - 4), 0, (int16_t)(left[i] + width[i] + 4), (int16_t)(*height + 1));
    W2D_CALL(w2d_l6_font)(style[0], selected ? style[2] : style[1], 0, 0, 0);
    W2D_CALL(w2d_l6_left)(left[i], 1, &titles[i * 24]);
    W2D_CALL(w2d_l6_show)();
}

