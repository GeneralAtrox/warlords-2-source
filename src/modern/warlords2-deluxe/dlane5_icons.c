#include "dlane5_ui.h"

/* Image references in the view occupy eleven words. The final word packs
   refresh in its low byte and the background restore flag in its high byte. */
static void mark(int16_t *icon, int state)
{
    ((uint8_t *)icon)[20] = (uint8_t)state;
}

static void setBounds(int16_t *p, int16_t width, int16_t height)
{
    p[4] = p[2];
    p[5] = p[3];
    p[6] = (int16_t)(p[4] + width - 1);
    p[7] = (int16_t)(p[5] + height - 1);
}

int16_t w2d_iconIndex(int16_t id, int16_t *count, int16_t *icons)
{
    int16_t i;
    for (i = 0; i < *count; ++i)
        if (icons[i * 11] == id)
            return i;
    return -1;
}

void w2d_xMarkIcon(int16_t id, int16_t *count, int16_t *icons, uint8_t *dirty)
{
    int16_t i = w2d_iconIndex(id, count, icons);
    if (i >= 0) {
        mark(&icons[11 * i], 1);
        *dirty = 1;
    }
}

void w2d_markAllIcons(int16_t *count, int16_t *icons, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i)
        mark(&icons[11 * i], 1);
    *dirty = 1;
}

void w2d_markIconsInRect(int16_t left, int16_t top, int16_t right, int16_t bottom, int16_t *count, int16_t *icons, uint8_t *dirty)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &icons[11 * i];
        int16_t minX = (int16_t)(left - (p[6] - p[4] + 1));
        int16_t minY = (int16_t)(top - (p[7] - p[5] + 1));
        if (p[4] >= minX && p[5] >= minY && p[4] <= right && p[5] <= bottom)
            mark(p, 1);
    }
    *dirty = 1;
}

void w2d_xSetImageData(int16_t id, int16_t image, int16_t *count, int16_t *icons, uint8_t *dirty)
{
    int16_t i = w2d_iconIndex(id, count, icons);
    if (i >= 0 && icons[11 * i + 1] != image) {
        icons[11 * i + 1] = image;
        mark(&icons[11 * i], 1);
        *dirty = 1;
    }
}

int16_t w2d_getImageData(int16_t id, int16_t *count, int16_t *icons)
{
    int16_t i = w2d_iconIndex(id, count, icons);
    return i < 0 ? 0 : icons[11 * i + 1];
}

void w2d_setIconPosition(int16_t id, int16_t x, int16_t y, int16_t *count, int16_t *icons, uint8_t *dirty)
{
    int16_t i = w2d_iconIndex(id, count, icons);
    if (i >= 0) {
        int16_t *p = &icons[11 * i];
        p[2] = x;
        p[3] = y;
        mark(p, 1);
        *dirty = 1;
    }
}

void w2d_offsetIconPosition(int16_t id, int16_t x, int16_t y, int16_t *count, int16_t *icons, uint8_t *dirty)
{
    int16_t i = w2d_iconIndex(id, count, icons);
    if (i >= 0) {
        int16_t *p = &icons[11 * i];
        p[2] = (int16_t)(p[2] + x);
        p[3] = (int16_t)(p[3] + y);
        mark(p, 1);
        *dirty = 1;
    }
}

void w2d_getIconPosition(int16_t id, int16_t *x, int16_t *y, int16_t *count, int16_t *icons)
{
    int16_t i;
    *x = -1;
    *y = -1;
    i = w2d_iconIndex(id, count, icons);
    if (i >= 0) {
        *x = icons[11 * i + 2];
        *y = icons[11 * i + 3];
    }
}

void w2d_removeIcon(int16_t id, int16_t *count, int16_t *icons)
{
    int16_t i = w2d_iconIndex(id, count, icons);
    int16_t *p;
    if (i < 0)
        return;
    p = &icons[11 * i];
    p[1] = 0;
    mark(p, 1);
    W2D_CALL(w2d_l5_drawIcon)(i);
    mark(p, 0);
    W2D_CALL(w2d_l5_invalidate)(p[4], p[5], p[6], p[7]);
    for (; i < *count - 1; ++i)
        memcpy(&icons[11 * i], icons + 11 * (i + 1), 22);
    --*count;
}

int16_t w2d_refreshIcons(int16_t *count, int16_t *icons)
{
    int16_t i;
    for (i = 0; i < *count; ++i) {
        int16_t j = i, id;
        if (!(icons[i * 11 + 10] & 255))
            continue;
        while (icons[j * 11 + 8])
            j = w2d_iconIndex(icons[j * 11 + 8], count, icons);
        id = icons[j * 11];
        while (id && (j = w2d_iconIndex(id, count, icons)) != i) {
            W2D_CALL(w2d_l5_drawIcon)(j);
            mark(icons + j * 11, 0);
            id = icons[j * 11 + 9];
        }
        j = i;
        do {
            W2D_CALL(w2d_l5_drawIcon)(j);
            mark(icons + j * 11, 0);
            id = icons[j * 11 + 9];
            if (id)
                j = w2d_iconIndex(id, count, icons);
        } while (id);
    }
    return 0;
}

void w2d_putIcon(int16_t id, int16_t image, int16_t x, int16_t y, int16_t left, int16_t top, int16_t right, int16_t bottom, int16_t prev, int16_t next, int16_t flags, int16_t *count, int16_t *icons, uint8_t *dirty)
{
    int16_t i = w2d_iconIndex(id, count, icons);
    int16_t record[11] = {id, image, x, y, left, top, right, bottom, prev, next, flags};
    if (i < 0) {
        if (*count >= 60)
            return;
        i = (*count)++;
    }
    mark(record, 1);
    memcpy(&icons[11 * i], record, sizeof record);
    *dirty = 1;
}

void w2d_initIcons(int16_t *count, int16_t *icons, int16_t *data)
{
    int i;
    for (i = 0; i < *count; ++i) {
        int16_t *p = &icons[11 * i];
        if (W2D_CALL(w2d_l5_imageData)(8, p[1], data)) {
            setBounds(p, data[4], data[5]);
            mark(p, 1);
        }
    }
}

void w2d_initIcon(int16_t id, int16_t image, int16_t x, int16_t y, int16_t *icon, int16_t *data)
{
    icon[0] = id;
    icon[1] = image;
    icon[2] = x;
    icon[3] = y;
    setBounds(icon, 1, 1);
    if (image && W2D_CALL(w2d_l5_imageData)(8, image, data))
        setBounds(icon, data[4], data[5]);
    icon[10] = 0;
}

int16_t w2d_xDrawImageData(int16_t id, int16_t x, int16_t y, uint32_t *callback, int16_t *data)
{
    if (!W2D_CALL(w2d_l5_imageData)(8, id, data))
        return 23;
    if (id) {
        if (((uint8_t *)data)[15]) {
            if (*callback)
                W2D_CALL(w2d_l5_imageFn)(id);
        } else if (((uint8_t *)data)[12]) {
            W2D_CALL(w2d_l5_trans)(data[1], data[2], data[3], data[4], data[5], x, y);
        } else {
            W2D_CALL(w2d_l5_blit)(data[1], data[2], data[3], data[4], data[5], x, y);
        }
    }
    return 0;
}

int16_t w2d_drawIcon(int16_t index, int16_t *icons, int16_t *depth, uint32_t *callback, int16_t *data)
{
    int16_t *p = &icons[11 * index];
    int16_t image = p[1], id = p[0], x = p[2], y = p[3];
    if (image && !W2D_CALL(w2d_l5_imageData)(8, image, data))
        return 23;
    if (image ? (((uint8_t *)p)[21] || x != p[4] || y != p[5]) : !p[8]) {
        if (*depth)
            W2D_CALL(w2d_l5_dialogRect)(p[4], p[5], p[6], p[7]);
        else
            W2D_CALL(w2d_l5_screenRect)(p[4], p[5], p[6], p[7]);
    }
    if (image) {
        if (((uint8_t *)data)[15]) {
            if (*callback)
                W2D_CALL(w2d_l5_imageFn)(id);
        } else if (((uint8_t *)data)[12]) {
            W2D_CALL(w2d_l5_trans)(data[1], data[2], data[3], data[4], data[5], x, y);
        } else {
            W2D_CALL(w2d_l5_blit)(data[1], data[2], data[3], data[4], data[5], x, y);
        }
        setBounds(p, data[4], data[5]);
    } else {
        setBounds(p, 1, 1);
    }
    return 0;
}
