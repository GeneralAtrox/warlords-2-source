#include "dlane6_ui.h"
/* View listboxes occupy 30 words. The two flags at byte offsets 40 and
   41 request a full redraw and a selection change, respectively. */
static void markList(int16_t *p)
{
    ((uint8_t *)p)[40] = 1;
}

int16_t w2d_listboxIndex(int16_t id, int16_t *count, int16_t *boxes)
{
    int16_t i;
    for (i = 0; i < *count; ++i)
        if (boxes[30 * i] == id) return i;
    return -1;
}

void w2d_markAllListboxes(int16_t *count, int16_t *boxes, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i)
        markList(&boxes[30 * i]);
    *dirty = 1;
}

void w2d_markListboxesInRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *count, int16_t *boxes, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &boxes[30 * i];
        if ((int16_t)(x - p[3]) <= p[1] && (int16_t)(y - p[4]) <= p[2] &&
            p[1] <= right && p[2] <= bottom)
            markList(p);
    }
    *dirty = 1;
}

int16_t w2d_refreshListboxes(int16_t *count, int16_t *boxes)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &boxes[30 * i];
        if ((uint8_t)p[20]) W2D_CALL(w2d_l6_drawList)(i);
        else if (p[20]) W2D_CALL(w2d_l6_repaint)(i);
        else continue;
        p[20] = 0;
        if (p[19]) {
            if (p[25] > p[7]) W2D_CALL(w2d_l6_enable)(p[19]);
            else W2D_CALL(w2d_l6_disable)(p[19]);
        }
    }
    return 0;
}

void w2d_xResetListboxData(int16_t id, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    if (i >= 0) {
        int16_t *p = &boxes[30 * i];
        p[21] = p[22] = p[23] = p[26] = -1;
        p[24] = p[25] = 0;
        markList(p);
        W2D_CALL(w2d_l6_clean)(id);
    }
}

void w2d_setListboxData(int16_t id, int16_t pos, uint8_t *text, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    if (i >= 0) {
        W2D_CALL(w2d_l6_setRow)(id, pos, text);
        markList(&boxes[30 * i]);
    }
}

void w2d_xGetListboxData(int16_t id, int16_t pos, uint8_t *text)
{
    W2D_CALL(w2d_l6_getRow)(id, pos, text);
}

void w2d_xAddListboxData(int16_t id, uint32_t text, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p;
    if (i < 0) return;
    p = &boxes[30 * i];
    if (text) {
        if (p[25] >= 1000) return;
        W2D_CALL(w2d_l6_add)(id, text);
    }
    if (p[19]) {
        W2D_CALL(w2d_l6_range)(p[19], 0, (int16_t)(p[25] - p[7]));
        W2D_CALL(w2d_l6_value)(p[19], p[23]);
        W2D_CALL(w2d_l6_page)(p[19], (int16_t)(p[7] - 1));
    }
    if (p[25] > p[7]) W2D_CALL(w2d_l6_enable)(p[19]);
    else W2D_CALL(w2d_l6_disable)(p[19]);
}

void w2d_xAddListboxData_NoUpdate(int16_t id, uint32_t text, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p;
    if (i < 0) return;
    p = &boxes[30 * i];
    if (p[25] >= 1000) return;
    if (p[24] < p[7]) {
        ++p[24];
        ++p[22];
        markList(p);
    }
    W2D_CALL(w2d_l6_append)(id, text);
    ++p[25];
    if (p[21] < 0) {
        p[21] = 0;
        p[23] = 0;
    }
}

void w2d_xAddListboxDataList(int16_t id, uint32_t *lines, int16_t length)
{
    int i;
    for (i = 0; i < length; ++i)
        W2D_CALL(w2d_l6_add)(id, lines[i]);
    W2D_CALL(w2d_l6_update)(id, 0);
}

void w2d_scrollLinkedListbox(int16_t id, int16_t pos, int16_t *count, int16_t *boxes)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &boxes[30 * i];
        if (p[19] == id) {
            W2D_CALL(w2d_l6_scroll)(p[0], pos);
            W2D_CALL(w2d_l6_refresh)();
            break;
        }
    }
}

void w2d_setListboxTop(int16_t id, int16_t pos, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p;
    if (i < 0) return;
    p = &boxes[30 * i];
    if (p[25] <= 0) return;
    if (pos > (int16_t)(p[25] - p[7])) pos = (int16_t)(p[25] - p[7]);
    if (pos < 0) pos = 0;
    if (pos >= p[25]) pos = (int16_t)(p[25] - 1);
    if (pos != p[21]) {
        int16_t end = (int16_t)(pos + p[7]);
        p[21] = pos;
        p[22] = (int16_t)((end > p[25] ? p[25] : end) - 1);
        p[24] = (int16_t)(p[22] - pos + 1);
        markList(p);
        if (p[19]) W2D_CALL(w2d_l6_value)(p[19], pos);
    }
}

void w2d_showListboxPosition(int16_t id, int16_t pos, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p;
    if (i < 0) return;
    p = &boxes[30 * i];
    if (p[25] <= 0) return;
    if (pos < 0) pos = 0;
    if (pos >= p[25]) pos = (int16_t)(p[25] - 1);
    if (pos < p[21] || pos > p[22]) {
        pos = (int16_t)(pos - (p[7] - 1));
        W2D_CALL(w2d_l6_scroll)(id, pos < 0 ? 0 : pos);
    }
}

int16_t w2d_getListboxTop(int16_t id, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    return i < 0 ? 0 : boxes[30 * i + 21];
}

void w2d_xSetListboxSelection(int16_t id, int16_t pos, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p;
    if (i < 0) return;
    p = &boxes[30 * i];
    if (p[25] <= 0) return;
    if (pos >= p[25]) pos = (int16_t)(p[25] - 1);
    if (p[23] != pos) {
        p[23] = pos;
        ((uint8_t *)p)[41] = 1;
    }
}

void w2d_setListboxWidth(int16_t id, int16_t width, int16_t *count, int16_t *boxes)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    if (i >= 0 && boxes[30 * i + 28] != width) {
        boxes[30 * i + 28] = width;
        W2D_CALL(w2d_l6_reset)(id);
    }
}

