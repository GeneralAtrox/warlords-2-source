#include "dlane6_ui.h"

int16_t w2d_loadMenuBar(int16_t id, uint8_t *on, int16_t *height, int16_t *left, int16_t *width, int16_t *disabled, int16_t *header, int16_t *style, int16_t *count, uint8_t *titles, uint8_t *labels, int8_t *length, int16_t *items, int16_t *itemX, int16_t *itemY, int16_t *bounds, uint8_t *label, uint8_t *key)
{
    int i, j;
    if (W2D_CALL(w2d_l6_resource)(9, id, header) == 0) return 19;
    *on = 1;
    style[5] = *disabled;
    *height = (int16_t)(W2D_CALL(w2d_l6_fontHeight)(0, style[0]) + 2);
    left[0] = 8;
    width[0] = W2D_CALL(w2d_l6_measure)(titles, style[0]);
    for (i = 1; i < *count; ++i) {
        left[i] = (int16_t)(left[i - 1] + width[i - 1] + 16);
        width[i] = W2D_CALL(w2d_l6_measure)(&titles[i * 24], style[0]);
    }
    for (i = 0; i < *count; ++i) {
        int16_t widest = 0;
        for (j = 0; j < length[i]; ++j) {
            int k = i * 10 + j;
            int16_t extent;
            w2d_splitMenuShortcut(&labels[24 * k], label, key);
            extent = W2D_CALL(w2d_l6_measure)(label, style[0]);
            if (key[0]) extent += 30;
            if (extent > widest) widest = extent;
            itemX[k] = (int16_t)(left[i] - (items[k] ? 0 : 4));
            itemY[k] = (int16_t)(*height + j * (*height + 2) + 4 + (items[k] ? 0 : *height / 2));
        }
        bounds[i] = (int16_t)(left[i] - 4);
        bounds[20 + i] = (int16_t)(left[i] + widest + 12);
        bounds[10 + i] = (int16_t)(*height + 2);
        bounds[30 + i] = (int16_t)(bounds[10 + i] + length[i] * (*height + 2) + 3);
    }
    return 0;
}

void w2d_highlightMenuItem(int16_t id, int16_t selected, int16_t *count, int16_t *ids, int16_t *style, int16_t *bounds, int8_t *length, int16_t *items, uint8_t *active, int16_t *itemX, int16_t *itemY, uint8_t *labels, int16_t *height, int16_t *current, uint8_t *label, uint8_t *key)
{
    int i = w2d_menuIndex(*current, count, ids);
    int j;
    for (j = 0; j < length[i]; ++j) {
        int k = i * 10 + j;
        if (items[k] != id) continue;
        W2D_CALL(w2d_l6_hide)();
        W2D_CALL(w2d_l6_setColor)(selected ? style[4] : style[3]);
        W2D_CALL(w2d_l6_fill)((int16_t)(bounds[i] + 1), (int16_t)(itemY[k] - 1),
              (int16_t)(bounds[20 + i] - 2), (int16_t)(itemY[k] + *height + 1));
        W2D_CALL(w2d_l6_font)(style[0], selected ? style[2] : active[k] ? style[1] : style[5], 0, 0, 0);
        w2d_splitMenuShortcut(&labels[24 * k], label, key);
        W2D_CALL(w2d_l6_left)(itemX[k], itemY[k], label);
        if (key[0]) W2D_CALL(w2d_l6_right)((int16_t)(bounds[20 + i] - 6), itemY[k], key);
        W2D_CALL(w2d_l6_show)();
        return;
    }
}

void w2d_drawMenuPopup(int16_t id, int16_t open, int16_t *count, int16_t *ids, int16_t *style, int16_t *bounds, int8_t *length, int16_t *items, uint8_t *active, int16_t *itemX, int16_t *itemY, uint8_t *labels, int16_t *block, uint32_t *pixels, uint8_t *label, uint8_t *key)
{
    int i = w2d_menuIndex(id, count, ids), j;
    int16_t x = bounds[i], y = bounds[i + 10], right = bounds[i + 20], bottom = bounds[i + 30];
    int16_t w = (int16_t)(right - x + 1), h = (int16_t)(bottom - y + 1);
    int16_t hide;
    if (open) *block = W2D_CALL(w2d_l6_buffer)();
    hide = W2D_CALL(w2d_l6_overlap)((int16_t)(x - 1), (int16_t)(y - 1), (int16_t)(right + 1), (int16_t)(bottom + 1));
    W2D_CALL(w2d_l6_moveTo)(x, bottom);
    if (hide) W2D_CALL(w2d_l6_hide)();
    W2D_CALL(w2d_l6_map)(*block);
    if (open) W2D_CALL(w2d_l6_capture)(*pixels, w, h);
    else W2D_CALL(w2d_l6_restore)(*pixels, w, h);
    if (hide) W2D_CALL(w2d_l6_show)();
    if (!open) return;
    W2D_CALL(w2d_l6_setColor)(style[3]);
    W2D_CALL(w2d_l6_fill)(x, y, (int16_t)(right - 1), (int16_t)(bottom - 1));
    W2D_CALL(w2d_l6_setColor)(style[1]);
    W2D_CALL(w2d_l6_rect)(x, y, (int16_t)(right - 1), (int16_t)(bottom - 1));
    W2D_CALL(w2d_l6_line)((int16_t)(x + 1), bottom, right, bottom);
    W2D_CALL(w2d_l6_line)(right, (int16_t)(y + 1), right, bottom);
    for (j = 0; j < length[i]; ++j) {
        int k = i * 10 + j;
        if (!items[k]) {
            W2D_CALL(w2d_l6_setColor)(style[1]);
            W2D_CALL(w2d_l6_line)(x, itemY[k], (int16_t)(right - 1), itemY[k]);
        } else {
            W2D_CALL(w2d_l6_font)(style[0], active[k] ? style[1] : style[5], 0, 0, 0);
            w2d_splitMenuShortcut(&labels[24 * k], label, key);
            W2D_CALL(w2d_l6_left)(itemX[k], itemY[k], label);
            if (key[0]) W2D_CALL(w2d_l6_right)((int16_t)(right - 6), itemY[k], key);
        }
    }
}

int16_t w2d_trackMenu(int16_t id, int16_t button, int16_t *current, uint8_t *tracking, int16_t *xy, int16_t *events, int16_t *sample)
{
    int16_t choice = -1, done = 0;
    int16_t *title = &sample[3], *item = &sample[4];
    uint32_t previous;
    unsigned polls = 0;
    *tracking = 1;
    current[0] = id;
    current[1] = -1;
    W2D_CALL(w2d_l6_title)(id, 1);
    W2D_CALL(w2d_l6_popup)(current[0], 1);
    previous = W2D_CALL(w2d_l6_mask)();
    W2D_CALL(w2d_l6_setMask)(button == 1 ? 0x84 : 0x90);
    W2D_CALL(w2d_l6_flush)();
    while (!done) {
        uint32_t entry;
        int16_t type;
        W2D_CALL(w2d_l6_poll)();
        entry = W2D_CALL(w2d_l6_nextEvent)();
        /* DS:a662 holds twenty 22-byte events. */
        type = entry ? events[((uint16_t)entry - 0xa662) / 2] : 0;
        if ((type == 2 || type == 4) && polls >= 3) {
            done = 1;
            if (W2D_CALL(w2d_l6_itemAt)(xy[0], xy[1], item)) choice = *item;
        } else if (W2D_CALL(w2d_l6_titleAt)(xy[0], xy[1], title)) {
            if (*title != current[0]) {
                if (current[1] >= 0) W2D_CALL(w2d_l6_item)(current[1], 0);
                current[1] = -1;
                W2D_CALL(w2d_l6_title)(current[0], 0);
                W2D_CALL(w2d_l6_popup)(current[0], 0);
                current[0] = *title;
                W2D_CALL(w2d_l6_title)(current[0], 1);
                W2D_CALL(w2d_l6_popup)(current[0], 1);
            }
            if (current[1] != -1) {
                W2D_CALL(w2d_l6_item)(current[1], 0);
                current[1] = -1;
            }
        } else if (W2D_CALL(w2d_l6_itemAt)(xy[0], xy[1], item)) {
            if (*item != current[1]) {
                if (current[1] >= 0) W2D_CALL(w2d_l6_item)(current[1], 0);
                current[1] = *item;
                W2D_CALL(w2d_l6_item)(*item, 1);
            }
        } else {
            *item = -1;
            if (current[1] != -1) {
                W2D_CALL(w2d_l6_item)(current[1], 0);
                current[1] = *item;
            }
        }
        ++polls;
        W2D_CALL(w2d_l6_mouse)(&sample[2], &sample[1], &sample[0]);
        if (!done && !sample[0]) {
            done = 1;
            if (W2D_CALL(w2d_l6_itemAt)(xy[0], xy[1], item)) choice = *item;
        }
    }
    W2D_CALL(w2d_l6_setMask)(previous);
    W2D_CALL(w2d_l6_popup)(current[0], 0);
    W2D_CALL(w2d_l6_title)(current[0], 0);
    *tracking = 0;
    return choice;
}

