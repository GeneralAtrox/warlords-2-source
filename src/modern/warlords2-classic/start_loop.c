#include "start_loop.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MENUBUTT = 0x2b, BUTTON = 4, START_SCREEN = 1, MENU_AREA = 3 };

static uint8_t *read_all(const char *install, const char *relative, size_t *size)
{
    char path[600];
    w2c_installPath(path, sizeof(path), install, relative);
    FILE *f = fopen(path, "rb");
    long n = 0;
    uint8_t *data = NULL;
    if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) >= 0 && !fseek(f, 0, SEEK_SET) &&
        (data = malloc((size_t)n + 1)) != NULL && fread(data, 1, (size_t)n, f) != (size_t)n) {
        free(data);
        data = NULL;
    }
    if (f) fclose(f);
    *size = data ? (size_t)n : 0;
    return data;
}

void w2c_udbLoad(W2cUi *ui, W2cShortcuts *shortcuts)
{
    size_t cur_size = 0, dat_size = 0;
    uint8_t *cur = read_all(ui->install, "UDB/UDB.CUR", &cur_size);
    if (!cur) return;
    for (int i = 0; i < W2C_SHORTCUTS && (size_t)(2 * i + 1) < cur_size; ++i)
        shortcuts->ids[i] = (int16_t)(cur[2 * i] | cur[2 * i + 1] << 8);
    free(cur);
    uint8_t *dat = read_all(ui->install, "UDB/UDB.DAT", &dat_size);
    for (int i = 0; i < W2C_SHORTCUTS; ++i) w2c_udbIndex(dat, dat_size, shortcuts->ids[i], &shortcuts->index[i]);
    free(dat);
}

/* 1997:00a2: a rectangle of one picture into another. */
static void copy_picture(W2cImage *to, int dx, int dy, const W2cImage *from, const int16_t r[4])
{
    if (!to || !to->pixels || !from || !from->pixels) return;
    for (int y = 0; y < r[3]; ++y) {
        int sy = r[1] + y, ty = dy + y;
        if (sy < 0 || sy >= from->height || ty < 0 || ty >= to->height) continue;
        for (int x = 0; x < r[2]; ++x) {
            int sx = r[0] + x, tx = dx + x;
            if (sx >= 0 && sx < from->width && tx >= 0 && tx < to->width)
                to->pixels[(size_t)ty * to->width + tx] = from->pixels[(size_t)sy * from->width + sx];
        }
    }
}

static void rect_at(const uint8_t *p, int16_t r[4])
{
    for (int k = 0; k < 4; ++k) r[k] = (int16_t)(p[2 * k] | p[2 * k + 1] << 8);
}

void w2c_udbCompose(W2cUi *ui, const W2cShortcuts *shortcuts)
{
    static const int16_t blank_large[4] = {256, 84, 64, 29}, blank_small[4] = {256, 84, 32, 29}; /* DS 0x49e, 0x4a6 */
    static const int large_at[W2C_SHORTCUTS][2] = {{32, 28}, {96, 28}, {32, 56}, {96, 56}};      /* DS 0x4ae */
    static const int small_at[W2C_SHORTCUTS][2] = {{32, 0}, {64, 0}, {96, 0}, {128, 0}};         /* DS 0x4be */
    const W2cImage *from = w2c_uiPicture(ui, MENUBUTT);
    W2cImage *to = w2c_uiPicture(ui, BUTTON) ? &ui->pictures[BUTTON] : NULL;
    size_t dat_size = 0;
    uint8_t *dat = NULL, record[W2C_UDB_RECORD] = {0};
    for (int i = 0; i < W2C_SHORTCUTS; ++i) {
        int16_t large[4], small[4];
        if (!shortcuts->ids[i]) {
            memcpy(large, blank_large, sizeof(large));
            memcpy(small, blank_small, sizeof(small));
        } else {
            if (!dat) dat = read_all(ui->install, "UDB/UDB.DAT", &dat_size);
            w2c_udbRecord(dat, dat_size, shortcuts->ids[i], record);
            rect_at(record + 0x34, large);
            rect_at(record + 0x3c, small);
        }
        copy_picture(to, large_at[i][0], large_at[i][1], from, large);
        copy_picture(to, small_at[i][0], small_at[i][1], from, small);
    }
    free(dat);
    ui->dirty = 1;
}

void w2c_udbApply(W2cUi *ui, W2cShortcuts *shortcuts)
{
    w2c_udbLoad(ui, shortcuts);
    w2c_udbCompose(ui, shortcuts);
}

int w2c_startLoop(W2cUi *ui, W2cNewGame *game, const W2cMenuBar *bar)
{
    int16_t rect[4];
    for (int i = 0; i < W2C_SIDES; ++i) {
        game->scenario_data[0x137 + 2 * i] = 0;
        game->scenario_data[0x138 + 2 * i] = 0;
    }
    w2c_udbApply(ui, &ui->shortcuts);
    if (!w2c_uiUseScreen(ui, START_SCREEN)) return 0;
    w2c_menuAreaRect((int16_t)bar->end_x, (int16_t)bar->height, rect);
    w2c_uiAreaRect(ui, MENU_AREA, rect);
    w2c_uiEnableArea(ui, MENU_AREA);
    return 1;
}
