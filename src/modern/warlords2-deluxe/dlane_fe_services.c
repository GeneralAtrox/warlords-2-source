/* Extra services referenced by the same SAGE object files. Unsupported
   storage operations fail closed. There is no DOS heap or writable media. */
#include "dlane_fe.h"
#include "dlane2.h"
#include "dlane4_calls.h"
#include "dlane4_file.h"
#include "dlane5_ui.h"
#include "dlane6_ui.h"
#include "dlane8_ui.h"
#include "combat.h"

void w2d_l2_drawButton(int16_t i) { w2d_l5_drawButton(i); }
void w2d_l2_eraseButton(int16_t id) { w2d_l10_hideButton(id); }
void w2d_l5_setButton(int16_t id, int16_t state) { w2d_l10_button(id, state); }
void w2d_l5_dialogRect(int16_t x, int16_t y, int16_t r, int16_t b) { w2d_l10_restore(x,y,r,b); }
void w2d_l5_screenRect(int16_t x, int16_t y, int16_t r, int16_t b) { w2d_l10_restore(x,y,r,b); }

void w2d_l6_setRGB(int16_t i, int16_t r, int16_t g, int16_t b)
{
    if ((unsigned)i >= 256) return;
    uint8_t rgb[3] = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
    memcpy(fe.palette.colors[i], rgb, 3);
    w2d_l6_setPal(i, 1, rgb);
}
void w2d_l6_getRGB(int16_t i, int16_t *r, int16_t *g, int16_t *b)
{
    if ((unsigned)i >= 256) return;
    *r = fe.palette.colors[i][0];
    *g = fe.palette.colors[i][1];
    *b = fe.palette.colors[i][2];
}
void w2d_l6_getPal(int16_t first, int16_t count, uint8_t *palette)
{
    if (first >= 0 && count > 0 && first+count <= 256)
        memcpy(palette, fe.palette.colors[first], 3u*(unsigned)count);
}
void w2d_l6_apply(uint8_t *rgb) { w2d_xSetPalette(rgb); }
void w2d_l6_resetShade(void) { memset(fe.palette.attributes, 0, 256); }
int16_t w2d_l6_exists(uint8_t *name) { return w2d_xFileExists(name); }
int16_t w2d_l6_open(uint8_t *name, uint16_t mode) { return w2d_xFileOpen(name, (int16_t)mode); }
int16_t w2d_l6_read(int16_t fd, uint8_t *buf, int16_t size) { return w2d_xFileRead(fd, buf, (uint16_t)size); }
void w2d_l6_close(int16_t fd) { w2d_xFileClose(fd); }

void w2d_l6_drawList(int16_t n) { (void)n; fe.redraw = 1; }
void w2d_l6_repaint(int16_t n) { w2d_l6_drawList(n); }
void w2d_l6_enable(int16_t id) { if (id) w2d_l10_button(id, 0); }
void w2d_l6_disable(int16_t id) { if (id) w2d_l10_button(id, 2); }
void w2d_l6_reset(int16_t id) { w2d_l10_resetList(id); }
void w2d_l6_setRow(int16_t id, int16_t pos, uint8_t *text)
{
    if (id == 1 && (unsigned)pos < FE_ROWS) snprintf(fe.rows[pos], 21, "%.20s", (char *)text);
}
void w2d_l6_getRow(int16_t id, int16_t pos, uint8_t *text)
{
    if (id == 1 && (unsigned)pos < FE_ROWS) strcpy((char *)text, fe.rows[pos]);
}
void w2d_l6_add(int16_t id, uint32_t token)
{
    w2d_xAddListboxData_NoUpdate(id, token, &fe.boxes, fe.box);
}
void w2d_l6_update(int16_t id, uint32_t token) { w2d_xAddListboxData(id, token, &fe.boxes, fe.box); }
void w2d_l6_range(int16_t id, int16_t lo, int16_t hi) { (void)id; (void)lo; (void)hi; fe.redraw = 1; }
void w2d_l6_page(int16_t id, int16_t size) { (void)id; (void)size; fe.redraw = 1; }
void w2d_l6_refresh(void) { fe.redraw = 1; }

void w2d_l8_fgColor(int16_t index) { w2d_xSetColor(index); }
void w2d_l8_pixel(int16_t x, int16_t y) { w2d_l8_fill(x,x,y,y); }
int16_t w2d_l8_readPixel(int16_t x, int16_t y)
{
    return (unsigned)x < 640 && (unsigned)y < 480 ? w2_screenPixels(fe.screen)[640*y+x] : 0;
}
void w2d_l8_box(int16_t x, int16_t r, int16_t y, int16_t b)
{
    w2d_l8_fill(x,r,y,y);
    w2d_l8_fill(x,r,b,b);
    w2d_l8_fill(x,x,y,b);
    w2d_l8_fill(r,r,y,b);
}
int16_t w2d_l8_load(int16_t id) { (void)id; return -1; }
void w2d_l8_lock(int16_t handle) { (void)handle; fe.failed = 1; }
void w2d_l8_fillBuffer(uint32_t p, int16_t x, int16_t y, int16_t r, int16_t b, int16_t stride)
{
    (void)p; (void)x; (void)y; (void)r; (void)b; (void)stride;
    fe.failed = 1;
}

int16_t w2d_l4_f_write(int16_t fd, const uint8_t *p, uint16_t n) { (void)fd; (void)p; (void)n; return -1; }
int16_t w2d_l4_f_mkdir(const uint8_t *a) { (void)a; return -1; }
int16_t w2d_l4_f_rmdir(const uint8_t *a) { (void)a; return -1; }
int16_t w2d_l4_f_unlink(const uint8_t *a) { (void)a; return -1; }
int16_t w2d_l4_f_findfirst(const uint8_t *a, uint8_t *b, int16_t c) { (void)a; (void)b; (void)c; return -1; }
int16_t w2d_l4_f_findnext(uint8_t *a) { (void)a; return -1; }
int16_t w2d_l4_f_fopen(const uint8_t *name, uint32_t mode)
{
    (void)mode;
    return (int16_t)(w2d_l6_open((uint8_t *)name, 0x8001) + 1);
}
void w2d_l4_f_fclose(uint32_t token) { w2d_xFileClose((int16_t)(token-1)); }
uint32_t w2d_l4_f_lseek(int16_t a, uint32_t b, int16_t c) { (void)a; (void)b; (void)c; return UINT32_MAX; }
int16_t w2d_l4_f_filelength(int16_t a) { (void)a; return -1; }
void w2d_l10_writeFile(int16_t fd, uint8_t *p, uint16_t n) { (void)fd; (void)p; (void)n; fe.failed = 1; }
int16_t w2d_l10_openNamed(uint32_t path, uint16_t mode) { (void)path; (void)mode; return -1; }
uint32_t w2d_l10_text(int16_t bank, int16_t group, int16_t item)
{
    (void)bank; (void)group; (void)item;
    return 0;
}
int16_t w2d_l10_openResource(int16_t group, uint8_t *path, uint16_t flags)
{
    (void)group; (void)path; (void)flags;
    return -1;
}
void w2d_l10_clear(void) { fe.failed = 1; }
uint8_t w2d_l10_connect(void) { return 0; }
void w2d_l10_prepareFiles(void) { fe.failed = 1; }
void w2d_l10_mergeOther(void) { fe.failed = 1; }
#define READ_ONLY_INDEX(name) \
void w2d_l10_merge##name(uint32_t *cd, uint32_t *local) { (void)cd; (void)local; fe.failed = 1; }
READ_ONLY_INDEX(Scenario)
READ_ONLY_INDEX(Army)
READ_ONLY_INDEX(City)
READ_ONLY_INDEX(Shield)
READ_ONLY_INDEX(Terrain)
void w2d_l10_formatPair(uint8_t *path, uint32_t format, uint32_t a, uint32_t b)
{
    (void)format; (void)a; (void)b; *path = 0;
}
void w2d_l10_formatError(uint8_t *message, uint32_t format, uint8_t *path)
{
    (void)format; (void)path; *message = 0;
}
void w2d_l10_reportError(uint32_t title, uint8_t *message)
{
    (void)title; (void)message; fe.failed = 1;
}
int16_t w2d_l10_readBank(int16_t fd, uint32_t dest, uint16_t size)
{
    (void)fd; (void)dest; (void)size; return -1;
}

void w2d_l10_position(int16_t icon, int16_t *x, int16_t *y)
{
    int side = icon - 9;
    *x = side < 4 ? 83 : 270;
    *y = (int16_t)(71 + side%4*92);
}
void w2d_l10_wait(int16_t ticks)
{
    w2_screenPresent(fe.screen);
    w2_screenWaitUntil(fe.screen, w2_screenMillis(fe.screen) + ticks*54.925);
}
void w2d_l10_playerLabel(int16_t id, uint32_t format, int16_t n, int16_t total)
{
    (void)id; (void)format; (void)n; (void)total;
}
void w2d_l10_drawText(int16_t font, int16_t x, int16_t y, uint8_t *text, int16_t a, int16_t b,
                      int16_t c, int16_t d, int16_t e)
{
    (void)font; (void)b; (void)c; (void)d; (void)e;
    fe_text(x-114, y, 228, (char *)text, a);
}
void w2d_l10_transparent(int16_t image, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t x, int16_t y)
{
    (void)image; (void)sx; (void)sy;
    fe_rect(x,y,w,h,50);
}
void w2d_l10_mark(int16_t id) { (void)id; fe.redraw = 1; }
void w2d_l10_icons(void) { fe.redraw = 1; }
void w2d_l10_bitmap(int16_t id, uint8_t *path) { (void)id; (void)path; fe.redraw = 1; }
int16_t w2d_l10_dice(int16_t count, int16_t sides, int16_t add) { return w2d_xDice(&fe.seed,count,sides,add); }
void w2d_l10_resource(int16_t group, uint32_t name, uint32_t dest) { (void)group; (void)name; (void)dest; }
uint32_t w2d_l10_openQuote(uint32_t box, int16_t font, uint32_t archive, uint32_t name, int16_t a, int16_t b,
                           int16_t c, int16_t d, int16_t e, int16_t f, int16_t g, int16_t h, int16_t i)
{
    (void)box; (void)font; (void)archive; (void)name; (void)a; (void)b; (void)c;
    (void)d; (void)e; (void)f; (void)g; (void)h; (void)i;
    return 0;
}
void w2d_l10_placeQuote(uint32_t box, int16_t x, int16_t y, int16_t w, int16_t h)
{
    (void)box; (void)x; (void)y; (void)w; (void)h;
}
void w2d_l10_layoutQuote(uint32_t box) { (void)box; }
void w2d_l10_drawQuote(uint32_t box) { (void)box; }
void w2d_l10_closeQuote(uint32_t box) { (void)box; }
