#include "dlane6_ui.h"
/* A locked 16K page starts with next handle, first row, last row and
   number of rows written. The window address survives remapping. */
static void initPage(int16_t *page, int16_t first, int16_t last)
{
    page[0] = 0;
    page[1] = first;
    page[2] = last;
    page[3] = 0;
}

static void writeRow(int16_t *page, int16_t index, int16_t width, uint8_t *text)
{
    char *data = (char *)&page[4];
    strncpy(&data[index * (width + 1)], (char *)text, (uint16_t)width);
    /* Both DOS writers terminate at width relative to the first slot. */
    data[width] = 0;
}

void w2d_initListboxes(int16_t *count, int16_t *boxes, int16_t *page)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &boxes[30 * i];
        p[27] = W2D_CALL(w2d_l6_alloc)(16384);
        p[28] = 32;
        p[29] = 496;
        W2D_CALL(w2d_l6_lock)(p[27]);
        initPage(page, 0, (int16_t)(p[29] - 1));
        W2D_CALL(w2d_l6_unlock)(p[27]);
        W2D_CALL(w2d_l6_reset)(p[0]);
    }
}

void w2d_freeListboxes(int16_t *count, int16_t *boxes, int16_t *page)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t handle = boxes[30 * i + 27];
        while (handle) {
            int16_t next;
            W2D_CALL(w2d_l6_lock)(handle);
            next = page[0];
            W2D_CALL(w2d_l6_unlock)(handle);
            W2D_CALL(w2d_l6_release)(handle);
            handle = next;
        }
    }
}

void w2d_cleanListboxBlocks(int16_t id, int16_t *count, int16_t *boxes, int16_t *page)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p, handle;
    if (i < 0) return;
    p = &boxes[30 * i];
    W2D_CALL(w2d_l6_lock)(p[27]);
    handle = page[0];
    W2D_CALL(w2d_l6_unlock)(p[27]);
    while (handle) {
        int16_t next;
        W2D_CALL(w2d_l6_lock)(handle);
        next = page[0];
        W2D_CALL(w2d_l6_unlock)(handle);
        W2D_CALL(w2d_l6_release)(handle);
        handle = next;
    }
    p[29] = (int16_t)(16000 / (p[28] + 1));
    W2D_CALL(w2d_l6_lock)(p[27]);
    initPage(page, 0, (int16_t)(p[29] - 1));
    W2D_CALL(w2d_l6_unlock)(p[27]);
}

void w2d_appendListboxBlockRow(int16_t id, uint8_t *text, int16_t *count, int16_t *boxes, int16_t *page)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p, handle;
    if (i < 0) return;
    p = &boxes[30 * i];
    handle = p[27];
    if (!handle) return;
    for (;;) {
        int16_t next;
        W2D_CALL(w2d_l6_lock)(handle);
        if (p[25] <= page[2]) break;
        next = page[0];
        if (!next) {
            int16_t last = page[2];
            W2D_CALL(w2d_l6_unlock)(handle);
            next = W2D_CALL(w2d_l6_alloc)(16384);
            W2D_CALL(w2d_l6_lock)(next);
            initPage(page, (int16_t)(last + 1), (int16_t)(last + p[29]));
        }
        W2D_CALL(w2d_l6_unlock)(handle);
        handle = next;
    }
    writeRow(page, page[3], p[28], text);
    ++page[3];
    W2D_CALL(w2d_l6_unlock)(handle);
}

void w2d_writeListboxBlockRow(int16_t id, int16_t pos, uint8_t *text, int16_t *count, int16_t *boxes, int16_t *page)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p, handle, row;
    if (i < 0) return;
    p = &boxes[30 * i];
    handle = p[27];
    if (!handle) return;
    for (;;) {
        int16_t next;
        W2D_CALL(w2d_l6_lock)(handle);
        if (pos <= page[2]) break;
        next = page[0];
        if (!next) return;
        W2D_CALL(w2d_l6_unlock)(handle);
        handle = next;
    }
    row = (int16_t)(pos - page[1]);
    writeRow(page, row, p[28], text);
    W2D_CALL(w2d_l6_unlock)(handle);
}

void w2d_readListboxBlockRow(int16_t id, int16_t pos, uint8_t *text, int16_t *count, int16_t *boxes, int16_t *page)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t *p, handle, row;
    if (i < 0) return;
    p = &boxes[30 * i];
    handle = p[27];
    if (!handle) return;
    for (;;) {
        int16_t next;
        W2D_CALL(w2d_l6_lock)(handle);
        if (pos <= page[2]) break;
        next = page[0];
        if (!next) return;
        W2D_CALL(w2d_l6_unlock)(handle);
        handle = next;
    }
    row = (int16_t)(pos - page[1]);
    strcpy((char *)text, (char *)&page[4] + row * (p[28] + 1));
    W2D_CALL(w2d_l6_unlock)(handle);
}

void w2d_sortListbox(int16_t id, int16_t start, int16_t length, int16_t *count, int16_t *boxes, uint8_t *a, uint8_t *b)
{
    int16_t i = w2d_listboxIndex(id, count, boxes);
    int16_t k;
    if (i < 0) return;
    if (start < 0) start = 0;
    if (length < 0) length = (int16_t)(boxes[30 * i + 25] - start);
    for (k = (int16_t)(start + 1); k < (int16_t)(start + length); ++k) {
        int16_t j = k;
        while (j > start) {
            W2D_CALL(w2d_l6_getRow)(id, j, a);
            W2D_CALL(w2d_l6_getRow)(id, (int16_t)(j - 1), b);
            if (W2D_CALL(w2d_l6_compare)(a, b) >= 0) break;
            W2D_CALL(w2d_l6_setRow)(id, j, b);
            W2D_CALL(w2d_l6_setRow)(id, (int16_t)(j - 1), a);
            --j;
        }
    }
}

