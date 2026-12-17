#include "dlane8_ui.h"

#include <stdio.h>

/* A saved rectangle begins with x, y, w, h, strip count and two
   five-word arrays of strip widths and heights. */
static int16_t regionCursor(int16_t *header, int16_t *origin)
{
    int16_t hide;
    int16_t left = (int16_t)(header[0] - origin[0]);
    int16_t top = (int16_t)(header[1] - origin[1]);
    hide = W2D_CALL(w2d_l8_overlap)((int16_t)(left - 1), (int16_t)(top - 1),
                    (int16_t)(left + header[2] + 1), (int16_t)(top + header[3] + 1));
    if (hide) W2D_CALL(w2d_l8_hide)();
    return hide;
}

int16_t w2d_saveScreenRegion(int16_t x, int16_t y, int16_t width, int16_t height, int16_t *depth, int16_t *handles, int16_t *origin, uint8_t *frame, int16_t *header, uint8_t *name)
{
    int16_t file = -1, shared, hide;
    int disk, step, i;
    if (width <= 0 || height <= 0) return 0;
    shared = W2D_CALL(w2d_l8_shared)();
    disk = *depth > 0 || !handles[0];
    step = width * height > 64000 ? 64000 / width : height;
    header[0] = x;
    header[1] = y;
    header[2] = width;
    header[3] = height;
    header[4] = (int16_t)((height - 1) / step + 1);
    if (disk) {
        sprintf((char *)name, "_svreg%d_.tmp", *depth);
        file = W2D_CALL(w2d_l8_open)(name, 0x8302);
        if (file < 0) return 7;
    }
    for (i = 0; i < header[4]; ++i) {
        header[5 + i] = width;
        header[10 + i] = (int16_t)(i + 1 == header[4] ? height - i * step : step);
    }
    if (disk) W2D_CALL(w2d_l8_write)(file, (uint8_t *)header, 30);
    else {
        W2D_CALL(w2d_l8_lock)(handles[0]);
        memcpy(frame, header, 30);
    }
    hide = regionCursor(header, origin);
    if (disk) W2D_CALL(w2d_l8_lock)(shared);
    for (i = 0; i < header[4]; ++i) {
        int16_t rows = header[10 + i];
        uint8_t *data = frame + (!disk && i == 0 ? 30 : 0);
        if (!disk) W2D_CALL(w2d_l8_lock)(handles[i]);
        W2D_CALL(w2d_l8_screenMove)(x, (int16_t)(y + i * step + rows - 1));
        W2D_CALL(w2d_l8_capture)(data, width, rows);
        if (disk) W2D_CALL(w2d_l8_write)(file, frame, (uint16_t)(width * rows));
    }
    if (disk) W2D_CALL(w2d_l8_close)(file);
    if (hide) W2D_CALL(w2d_l8_show)();
    ++*depth;
    return 0;
}

int16_t w2d_restoreScreenRegion(int16_t *depth, int16_t *handles, int16_t *origin, uint8_t *frame, int16_t *header, uint8_t *name)
{
    int16_t shared = 0, file = -1, hide, y;
    int disk, i;
    if (*depth <= 0) return 0;
    --*depth;
    disk = *depth > 0 || !handles[0];
    if (disk) {
        shared = W2D_CALL(w2d_l8_shared)();
        sprintf((char *)name, "_svreg%d_.tmp", *depth);
        file = W2D_CALL(w2d_l8_open)(name, 0x8001);
        if (file < 0) return 5;
        W2D_CALL(w2d_l8_read)(file, (uint8_t *)header, 30);
    } else {
        W2D_CALL(w2d_l8_lock)(handles[0]);
        memcpy(header, frame, 30);
    }
    hide = regionCursor(header, origin);
    y = header[1];
    if (disk) W2D_CALL(w2d_l8_lock)(shared);
    for (i = 0; i < header[4]; ++i) {
        int16_t width = header[5 + i], rows = header[10 + i];
        uint8_t *data = frame + (!disk && i == 0 ? 30 : 0);
        W2D_CALL(w2d_l8_screenMove)(header[0], (int16_t)(y + rows - 1));
        if (disk) W2D_CALL(w2d_l8_read)(file, frame, (int16_t)(width * rows));
        else W2D_CALL(w2d_l8_lock)(handles[i]);
        W2D_CALL(w2d_l8_display)(data, width, rows);
        y = (int16_t)(y + rows);
    }
    if (disk) W2D_CALL(w2d_l8_close)(file);
    if (hide) W2D_CALL(w2d_l8_show)();
    return 0;
}
