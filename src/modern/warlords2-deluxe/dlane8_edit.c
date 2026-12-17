#include "dlane8_ui.h"

int16_t w2d_streIndex(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i;
    if (!id) return -1;
    for (i = 0; i < *count; ++i)
        if (lane8Word(items + 95 * i) == id) return i;
    return -1;
}

void w2d_markStre(int16_t id, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_streIndex(id, count, items);
    if (i >= 0) {
        items[95 * i + 80] = 1;
        *dirty = 1;
    }
}

void w2d_invalidateStres(int16_t *count, uint8_t *items)
{
    int i;
    for (i = 0; i < *count; ++i)
        items[95 * i + 80] = 1;
}

void w2d_markAllStres(int16_t *count, uint8_t *items, uint8_t *dirty)
{
    w2d_invalidateStres(count, items);
    *dirty = 1;
}

void w2d_markStresInRect(int16_t x, int16_t y, int16_t right, int16_t bottom, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 95 * i;
        int16_t left = lane8Word(p + 2), top = lane8Word(p + 4);
        int width = lane8Word(p + 6) - left + 1;
        int height = lane8Word(p + 8) - top + 1;
        if ((int16_t)(x - width) <= left && (int16_t)(y - height) <= top &&
            left <= right && top <= bottom)
            p[80] = 1;
    }
    *dirty = 1;
}

int16_t w2d_refreshStres(int16_t *count, uint8_t *items)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 95 * i;
        if (p[80]) {
            W2D_CALL(w2d_l8_drawStre)(i);
            p[80] = 0;
        }
    }
    return 0;
}

void w2d_enableStre(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_streIndex(id, count, items);
    if (i >= 0) items[95 * i + 94] = 1;
}

void w2d_disableStre(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_streIndex(id, count, items);
    if (i >= 0) items[95 * i + 94] = 0;
}

void w2d_xSetStreMaxChars(int16_t id, int16_t limit, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_streIndex(id, count, items);
    if (i >= 0) lane8Store(items + 95 * i + 84, limit);
}

uint32_t w2d_streTextAddress(int16_t id, int16_t *count, uint8_t *items)
{
    int16_t i = w2d_streIndex(id, count, items);
    if (i < 0) return 0;
    return 0x3e972a72u + (uint32_t)i * 95u;
}

void w2d_xSetStre(int16_t id, uint8_t *text, int16_t *count, uint8_t *items, uint8_t *dirty)
{
    int16_t i = w2d_streIndex(id, count, items);
    if (i >= 0) {
        uint8_t *p = items + 95 * i;
        if (strcmp((char *)p + 20, (char *)text)) {
            strcpy((char *)p + 20, (char *)text);
            p[80] = 1;
            *dirty = 1;
        }
    }
}

int16_t w2d_streAt(int16_t x, int16_t y, int16_t *count, uint8_t *items)
{
    int i;
    for (i = 0; i < *count; ++i) {
        uint8_t *p = items + 95 * i;
        if (p[94] && lane8Word(p + 2) <= x && x <= lane8Word(p + 6) &&
            lane8Word(p + 4) <= y && y <= lane8Word(p + 8))
            return lane8Word(p);
    }
    return 0;
}

int16_t w2d_activeStre(int16_t *active)
{
    return *active;
}

void w2d_requestVesaMode(uint8_t *mode)
{
    *mode = 1;
}

void w2d_xActivateStre(int16_t id, int16_t *count, uint8_t *items, int16_t *active, uint8_t *backup)
{
    int16_t i;
    uint8_t *p;
    if (*active == id) return;
    if (*active) {
        W2D_CALL(w2d_l8_commitEdit)();
        i = w2d_streIndex(*active, count, items);
        if (i >= 0) {
            items[95 * i + 81] = 0;
            W2D_CALL(w2d_l8_markEdit)(*active);
        }
    }
    i = w2d_streIndex(id, count, items);
    if (i < 0) return;
    *active = id;
    p = items + 95 * i;
    p[81] = 1;
    lane8Store(p + 82, (int16_t)strlen((char *)p + 20));
    strcpy((char *)backup, (char *)p + 20);
    W2D_CALL(w2d_l8_markEdit)(id);
    W2D_CALL(w2d_l8_refreshEdit)();
}

void w2d_cancelStre(int16_t *count, uint8_t *items, int16_t *active, uint8_t *backup)
{
    if (*active) {
        int16_t i = w2d_streIndex(*active, count, items);
        if (i >= 0) {
            items[95 * i + 81] = 0;
            strcpy((char *)items + 95 * i + 20, (char *)backup);
            W2D_CALL(w2d_l8_markEdit)(*active);
            W2D_CALL(w2d_l8_refreshEdit)();
        }
        *active = 0;
    }
}

void w2d_blinkStreCursor(int16_t *active, uint8_t *suspended, int16_t *visible, uint32_t *last, int16_t *cursor)
{
    uint32_t now;
    if (!*active || *suspended) return;
    now = W2D_CALL(w2d_l8_ticks)();
    if ((int32_t)(*last + 4u) < (int32_t)now || (int32_t)now < (int32_t)*last) {
        *last = now;
        *visible = (int16_t)!*visible;
        W2D_CALL(w2d_l8_color)(cursor[*visible]);
        W2D_CALL(w2d_l8_fillRect)(cursor[5], cursor[4], (int16_t)(cursor[5] + cursor[3] - 1),
                  (int16_t)(cursor[4] + cursor[2] - 1));
    }
}

void w2d_finishStre(int16_t *count, uint8_t *items, int16_t *active, int16_t *mouse, uint8_t *keys, uint8_t *text, int16_t *event)
{
    int16_t i;
    uint8_t *p;
    int32_t id;
    uint32_t now;
    if (!*active) return;
    i = w2d_streIndex(*active, count, items);
    if (i < 0) {
        *active = 0;
        return;
    }
    p = items + 95 * i;
    p[81] = 0;
    W2D_CALL(w2d_l8_markEdit)(*active);
    W2D_CALL(w2d_l8_refreshEdit)();
    *active = 0;
    now = W2D_CALL(w2d_l8_ticks)();
    id = lane8Word(p);
    event[0] = 14;
    memcpy(event + 1, &id, 4);
    memcpy(event + 5, &now, 4);
    event[7] = mouse[0];
    event[8] = mouse[1];
    event[9] = lane8Modifiers(*keys);
    W2D_CALL(w2d_l8_post)(event);
    strcpy((char *)text, (char *)p + 20);
}

void w2d_commitStre(int16_t *count, uint8_t *items, int16_t *active, int16_t *mouse, uint8_t *keys, uint8_t *text, int16_t *event, uint8_t *backup, uint32_t *handler)
{
    int16_t i;
    uint8_t *p;
    int32_t id;
    uint32_t now;
    if (!*active) return;
    i = w2d_streIndex(*active, count, items);
    if (i < 0) {
        *active = 0;
        return;
    }
    p = items + 95 * i;
    now = W2D_CALL(w2d_l8_ticks)();
    id = lane8Word(p);
    event[0] = 14;
    memcpy(event + 1, &id, 4);
    memcpy(event + 5, &now, 4);
    event[7] = mouse[0];
    event[8] = mouse[1];
    event[9] = lane8Modifiers(*keys);
    strcpy((char *)text, (char *)p + 20);
    strcpy((char *)backup, (char *)p + 20);
    if (*handler) W2D_CALL(w2d_l8_editNotify)(event);
}

void w2d_drawStre(int16_t index, uint8_t *items, uint8_t *prefix, int16_t *cursor)
{
    uint8_t *p = items + 95 * index;
    int16_t x = lane8Word(p + 2), y = lane8Word(p + 4);
    int16_t right = lane8Word(p + 6), bottom = lane8Word(p + 8);
    int16_t font = lane8Word(p + 10);
    W2D_CALL(w2d_l8_color)(lane8Word(p + 86));
    W2D_CALL(w2d_l8_fillRect)((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(right - 1), (int16_t)(bottom - 1));
    W2D_CALL(w2d_l8_color)(lane8Word(p + 88));
    W2D_CALL(w2d_l8_outline)(x, y, right, bottom);
    W2D_CALL(w2d_l8_text)(font, (int16_t)(x + 4), (int16_t)(y + 2), p + 20, lane8Word(p + 12),
          lane8Word(p + 14), lane8Word(p + 16), lane8Word(p + 18), 0);
    if (p[81]) {
        uint16_t pos = (uint16_t)lane8Word(p + 82);
        int16_t width;
        strncpy((char *)prefix, (char *)p + 20, pos);
        prefix[pos] = 0;
        width = W2D_CALL(w2d_l8_width)(prefix, font);
        cursor[2] = W2D_CALL(w2d_l8_height)(prefix, font);
        cursor[5] = (int16_t)(x + width + 5);
        cursor[4] = (int16_t)(y + 2);
        cursor[3] = 4;
        cursor[1] = lane8Word(p + 90);
        cursor[0] = lane8Word(p + 92);
        W2D_CALL(w2d_l8_color)(cursor[1]);
        W2D_CALL(w2d_l8_fillRect)(cursor[5], cursor[4], (int16_t)(cursor[5] + 3), (int16_t)(cursor[4] + cursor[2] - 1));
    }
}

uint8_t w2d_streKey(int16_t key, int16_t *active, uint8_t *backup, int16_t *count, uint8_t *items)
{
    int16_t i, pos;
    uint8_t *p;
    char *text;
    size_t len;
    if (*active <= 0) return 0;
    i = w2d_streIndex(*active, count, items);
    if (i < 0) return 0;
    p = items + 95 * i;
    text = (char *)p + 20;
    pos = lane8Word(p + 82);
    len = strlen(text);
    switch (key) {
    case 203: if (pos > 0) --pos; break;
    case 205: if (len > (uint16_t)pos) ++pos; break;
    case 199: pos = 0; break;
    case 207: pos = (int16_t)len; break;
    case 8:
        if (pos <= 0) goto refresh;
        --pos;
        /* fall through */
    case 211:
        if ((uint16_t)pos < len) memmove(text + pos, text + pos + 1, len - (uint16_t)pos);
        break;
    case 27:
        p[81] = 0;
        strcpy(text, (char *)backup);
        W2D_CALL(w2d_l8_markEdit)(*active);
        *active = 0;
        goto refresh;
    case 13:
        W2D_CALL(w2d_l8_finishEdit)();
        goto refresh;
    default:
        if (key < 32 || key > 126 || pos >= lane8Word(p + 84)) return 0;
        if (len != (uint16_t)pos) text[pos++] = (char)key;
        else if (W2D_CALL(w2d_l8_width)(p + 20, lane8Word(p + 10)) <
                 (int16_t)(lane8Word(p + 6) - lane8Word(p + 2) - 16)) {
            text[pos++] = (char)key;
            text[pos] = 0;
        }
        break;
    }
    lane8Store(p + 82, pos);
    W2D_CALL(w2d_l8_markEdit)(*active);
    refresh:
    W2D_CALL(w2d_l8_refreshEdit)();
    return 1;
}
