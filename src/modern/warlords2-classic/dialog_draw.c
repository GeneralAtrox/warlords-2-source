#include "dialog_draw.h"
#include <stdlib.h>
#include <string.h>

/* WARLORD2.EXE 1.02a DS 0x6a8: each dialog's rectangle; DS 0x638 holds the
 * same corner as where its picture goes. */
static const W2cRect dialogs[28] = {
    {80, 60, 480, 320},  {160, 90, 320, 200}, {80, 60, 480, 312},  {96, 50, 200, 200},
    {120, 50, 400, 360}, {144, 179, 352, 64}, {160, 60, 320, 312}, {160, 90, 320, 200},
    {160, 60, 320, 312}, {160, 60, 320, 280}, {32, 60, 576, 312},  {80, 60, 480, 350},
    {176, 60, 288, 300}, {192, 90, 272, 268}, {256, 40, 352, 340}, {32, 40, 352, 340},
    {160, 90, 320, 200}, {160, 90, 320, 200}, {160, 90, 320, 200}, {80, 45, 480, 360},
    {136, 40, 368, 390}, {136, 40, 368, 390}, {136, 40, 368, 390}, {160, 55, 336, 347},
    {160, 90, 320, 200}, {160, 90, 320, 200}, {160, 90, 320, 200}, {160, 90, 320, 200}};

typedef struct {
    int dialog;
    W2cRect saved;
    uint8_t *pixels;
} Open;

static Open open_dialogs[W2C_DIALOG_DEPTH];
static int open_count; /* DS 0x636 */

/* 54b4:0000's picture choice; 25 is MARBLE.PCK. */
static int open_picture(int dialog)
{
    static const int pictures[][2] = {{7, 0x20},     {9, 0x2c},     {0x10, 0x38}, {0x11, 0x39}, {0x12, 0x3a},
                                      {0x13, 0x3b},  {0x14, 0x0c},  {0x0d, 0x45},  {0x17, 0x46},  {0x15, 0x0e}, {0x16, 0x0d}, {0x18, 0x40},
                                      {0x19, 0x41},  {0x1a, 0x42},  {0x1b, 0x43}};
    for (size_t i = 0; i < sizeof(pictures) / sizeof(pictures[0]); ++i)
        if (pictures[i][0] == dialog) return pictures[i][1];
    return 0x19;
}

/* 54b4:0727's own choice: it knows fewer dialogs than 54b4:0000. */
static int restore_picture(int dialog)
{
    return dialog == 7 ? 0x20 : 0x19;
}

static W2cRect clipped(W2cRect r)
{
    if (r.x < 0) { r.w += r.x; r.x = 0; }
    if (r.y < 0) { r.h += r.y; r.y = 0; }
    if (r.x + r.w > W2_SCREEN_WIDTH) r.w = W2_SCREEN_WIDTH - r.x;
    if (r.y + r.h > W2_SCREEN_HEIGHT) r.h = W2_SCREEN_HEIGHT - r.y;
    if (r.w < 0) r.w = 0;
    if (r.h < 0) r.h = 0;
    return r;
}

int w2c_dialogOpen(W2cUi *ui, int dialog)
{
    if (open_count >= W2C_DIALOG_DEPTH || dialog < 0 || dialog >= 28 || dialog == 2 || dialog == 6) return 0;
    W2cRect d = dialogs[dialog];
    Open *o = &open_dialogs[open_count];
    o->dialog = dialog;
    o->saved = clipped((W2cRect){d.x - 16, d.y - 1, d.w + 32, d.h + 4});
    o->pixels = malloc((size_t)o->saved.w * (size_t)o->saved.h + 1);
    if (!o->pixels) return 0;
    for (int r = 0; r < o->saved.h; ++r)
        memcpy(o->pixels + (size_t)r * o->saved.w, ui->scene + (o->saved.y + r) * W2_SCREEN_WIDTH + o->saved.x,
               (size_t)o->saved.w);
    ++open_count;
    if (dialog == 13 || dialog == 23) { /* 1997:027e, keyed; no frame */
        w2c_setupPictureKeyed(ui, open_picture(dialog), 0, 0, d.w, d.h, d.x, d.y);
        return 1;
    }
    w2c_uiBlit(ui, w2c_uiPicture(ui, open_picture(dialog)), 0, 0, d.w, d.h, d.x, d.y);
    W2cRect f = {d.x - 1, d.y - 1, d.w + 2, d.h + 2};
    w2c_drawOutline(ui, f.x, f.y, f.w, f.h, 0);
    w2c_drawHline(ui, f.x + 2, f.y + f.h, f.w, 0);
    w2c_drawHline(ui, f.x + 2, f.y + f.h + 1, f.w, 0);
    w2c_drawVline(ui, f.x + f.w, f.y + 2, f.h, 0);
    w2c_drawVline(ui, f.x + f.w + 1, f.y + 2, f.h, 0);
    return 1;
}

void w2c_dialogClose(W2cUi *ui)
{
    if (open_count <= 0) return;
    Open *o = &open_dialogs[--open_count];
    for (int r = 0; r < o->saved.h; ++r)
        memcpy(ui->scene + (o->saved.y + r) * W2_SCREEN_WIDTH + o->saved.x, o->pixels + (size_t)r * o->saved.w,
               (size_t)o->saved.w);
    free(o->pixels);
    o->pixels = NULL;
    ui->dirty = 1;
}

W2cRect w2c_dialogRect(void)
{
    W2cRect none = {0, 0, 0, 0};
    return open_count > 0 ? dialogs[open_dialogs[open_count - 1].dialog] : none;
}

void w2c_dialogRestore(W2cUi *ui, int x, int y, int w, int h)
{
    if (open_count <= 0) return;
    int dialog = open_dialogs[open_count - 1].dialog;
    W2cRect d = dialogs[dialog];
    w2c_uiBlit(ui, w2c_uiPicture(ui, restore_picture(dialog)), x, y, w, h, d.x + x, d.y + y);
}

void w2c_drawBevel(W2cUi *ui, W2cRect r, int light, int dark)
{
    if (light > dark) {
        w2c_drawVline(ui, r.x + r.w - 1, r.y, r.h, dark);
        w2c_drawHline(ui, r.x, r.y + r.h - 1, r.w, dark);
        w2c_drawHline(ui, r.x, r.y, r.w, light);
        w2c_drawVline(ui, r.x, r.y, r.h, light);
    } else {
        w2c_drawHline(ui, r.x, r.y, r.w, light);
        w2c_drawVline(ui, r.x, r.y, r.h, light);
        w2c_drawVline(ui, r.x + r.w - 1, r.y, r.h, dark);
        w2c_drawHline(ui, r.x, r.y + r.h - 1, r.w, dark);
    }
}

void w2c_drawField(W2cUi *ui, W2cFont *font, W2cRect r, const char *text)
{
    w2c_uiFill(ui, r.x, r.y, r.w, r.h, 3);
    w2c_drawBevel(ui, r, 4, 2);
    w2c_uiText(ui, font, r.x + 3, r.y + 2, text);
}

void w2c_drawDefaultFrame(W2cUi *ui, int id)
{
    const W2cButton *b = w2c_uiButton(ui, id);
    if (!b) return;
    int x = b->x - 2, y = b->y - 2, w = b->w + 3, h = b->h + 3;
    for (int pass = 0; pass < 2; ++pass, --x, --y, w += 2, h += 2) {
        w2c_drawHline(ui, x + 1, y, w - 2, 0);
        w2c_drawVline(ui, x + w - 1, y, 2, 0);
        w2c_drawHline(ui, x + w - 1, y + 1, 2, 0);
        w2c_drawVline(ui, x + w, y + 1, h - 2, 0);
        w2c_drawHline(ui, x + w - 1, y + h - 1, 2, 0);
        w2c_drawVline(ui, x + w - 1, y + h - 1, 2, 0);
        w2c_drawHline(ui, x + 1, y + h, w - 2, 0);
        w2c_drawVline(ui, x + 1, y + h - 1, 2, 0);
        w2c_drawHline(ui, x, y + h - 1, 2, 0);
        w2c_drawVline(ui, x, y + 1, h - 2, 0);
        w2c_drawHline(ui, x, y + 1, 2, 0);
        w2c_drawVline(ui, x + 1, y, 2, 0);
    }
}

void w2c_drawShield(W2cUi *ui, int side, int x, int y)
{
    if (side == 15) side = 8;
    w2c_uiBlit(ui, w2c_uiPicture(ui, 5), side * 40, 0, 40, 40, x, y);
}
