#include "setup_draw.h"
#include "random.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { KEY_COLOR = 10, LABEL_COLOR = 3, CMD_SETTINGS = 0x1f2, CMD_NEW_GAME = 0x1f4,
       CMD_SAVE_GAME = 0x1f5, CMD_LOAD_GAME = 0x1f6, CMD_SAVE_MAP = 0x1f7, CMD_LOAD_MAP = 0x1f8,
       CMD_QUIT = 0x1f9 };

typedef struct { int x, y, w, h; } Rect;
typedef struct { int x, y; } Point;

const int16_t w2c_optionPresets[3][W2C_OPTION_CAPACITY] = {
    {0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 15},
    {1, 1, 1, 0, 0, 0, 0, 0, 1, 0, 1},
    {2, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0}};

/* 7ee0:1348. The seventh rating option is stored after the original ten. */
void w2c_applySetupPreset(W2cNewGame *game, int preset, W2cSearchEdition edition)
{
    memcpy(game->options, w2c_optionPresets[preset], 6 * sizeof(game->options[0]));
    if (edition == W2C_CLASSIC_111)
        game->options[W2C_OPT_RAZING] = w2c_optionPresets[preset][W2C_OPT_RAZING];
}

static const Rect side_rect[8] = {{24, 40, 160, 70}, {24, 130, 160, 70}, {24, 220, 160, 70}, {24, 310, 160, 70},
                                  {208, 40, 160, 70}, {208, 130, 160, 70}, {208, 220, 160, 70}, {208, 310, 160, 70}};
static const Point name_at[8] = {{48, 32}, {48, 122}, {48, 212}, {48, 302}, {232, 32}, {232, 122}, {232, 212}, {232, 302}};
static const Rect portrait_src[10] = {{0, 0, 40, 40}, {0, 40, 40, 40}, {0, 80, 40, 40}, {0, 120, 40, 40},
                                      {0, 160, 40, 40}, {0, 200, 40, 40}, {440, 40, 40, 40}, {424, 100, 40, 40},
                                      {424, 140, 40, 40}, {424, 180, 40, 40}};
static const Point portrait_at[8] = {{40, 56}, {40, 146}, {40, 236}, {40, 326}, {224, 56}, {224, 146}, {224, 236}, {224, 326}};
static const Rect player_src[5] = {{120, 0, 80, 25}, {200, 0, 80, 25}, {280, 0, 80, 25}, {360, 0, 80, 25}, {40, 0, 80, 25}};
static const Point player_at[8] = {{96, 52}, {96, 142}, {96, 232}, {96, 322}, {280, 52}, {280, 142}, {280, 232}, {280, 322}};
static const Rect check_src[2] = {{440, 0, 24, 20}, {440, 20, 24, 20}};
static const Point check_at[8] = {{88, 79}, {88, 169}, {88, 259}, {88, 349}, {272, 79}, {272, 169}, {272, 259}, {272, 349}};
static const Point character_at[8] = {{112, 81}, {112, 171}, {112, 261}, {112, 351}, {296, 81}, {296, 171}, {296, 261}, {296, 351}};
/* DS 255e: five quote lines, then what follows the table in DS. */
static const Point quote_at[8] = {{512, 366}, {512, 384}, {512, 402}, {512, 420}, {512, 440}, {0, 0}, {144, 64}, {440, 277}};

void w2c_drawHline(W2cUi *ui, int x, int y, int length, int color) { w2c_uiFill(ui, x, y, length, 1, color); }
void w2c_drawVline(W2cUi *ui, int x, int y, int length, int color) { w2c_uiFill(ui, x, y, 1, length, color); }

void w2c_drawOutline(W2cUi *ui, int x, int y, int w, int h, int color)
{
    w2c_drawHline(ui, x, y, w, color);
    w2c_drawHline(ui, x, y + h - 1, w, color);
    w2c_drawVline(ui, x, y, h, color);
    w2c_drawVline(ui, x + w - 1, y, h, color);
}

void w2c_setupPicture(W2cUi *ui, int id, int sx, int sy, int w, int h, int dx, int dy)
{
    /* The planar copy ([0x6a06]) starts the source on a byte (8-pixel) boundary:
     * 0639's marble patch from x-17 really comes from (x-17) & ~7 (DOSBox
     * capture after Setup Side's OK); every other source here is aligned. */
    w2c_uiBlit(ui, w2c_uiPicture(ui, id), sx & ~7, sy, w, h, dx, dy);
}

void w2c_setupPictureKeyed(W2cUi *ui, int id, int sx, int sy, int w, int h, int dx, int dy)
{
    w2c_setupPictureKey(ui, id, sx, sy, w, h, dx, dy, KEY_COLOR);
}

void w2c_setupPictureKey(W2cUi *ui, int id, int sx, int sy, int w, int h, int dx, int dy, int key)
{
    const W2cImage *image = w2c_uiPicture(ui, id);
    if (!image) return;
    for (int y = 0; y < h; ++y) {
        int yy = dy + y, ys = sy + y;
        if (yy < 0 || yy >= W2_SCREEN_HEIGHT || ys < 0 || ys >= image->height) continue;
        for (int x = 0; x < w; ++x) {
            int xx = dx + x, xs = sx + x;
            if (xx < 0 || xx >= W2_SCREEN_WIDTH || xs < 0 || xs >= image->width) continue;
            uint8_t v = image->pixels[(size_t)ys * image->width + xs];
            if (v != key) ui->scene[yy * W2_SCREEN_WIDTH + xx] = v;
        }
    }
    ui->dirty = 1;
}

void w2c_setupMarble(W2cUi *ui)
{
    w2c_setupPicture(ui, W2C_PIC_MARBLE, 0, 0, 360, 360, 16, 30);
}

/* 7ba0:0639 lines 066e-08c8: marble under the panel, the two-colour frame
 * and the name on its label. */
static void draw_frame(W2cUi *ui, const W2cSideChoice *s, int i, int redraw)
{
    Rect r = side_rect[i];
    if (redraw) w2c_setupPicture(ui, W2C_PIC_MARBLE, r.x - 17, r.y - 38, r.w + 2, r.h + 9, r.x - 1, r.y - 8);
    Rect o = {r.x - 1, r.y - 1, r.w + 2, r.h + 2}, n = {r.x + 1, r.y + 1, r.w - 2, r.h - 2};
    w2c_drawOutline(ui, r.x, r.y, r.w, r.h, s->body);
    w2c_drawHline(ui, o.x, o.y, o.w, s->body);
    w2c_drawVline(ui, o.x, o.y, o.h, s->body);
    w2c_drawHline(ui, n.x, n.y + n.h - 1, n.w, s->body);
    w2c_drawVline(ui, n.x + n.w - 1, n.y, n.h, s->body);
    w2c_drawHline(ui, n.x, n.y, n.w, s->edge);
    w2c_drawVline(ui, n.x, n.y, n.h, s->edge);
    w2c_drawHline(ui, o.x, o.y + o.h - 1, o.w, s->edge);
    w2c_drawVline(ui, o.x + o.w - 1, o.y, o.h, s->edge);
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, s->body, s->edge, 3);
    int width = w2c_textWidth(font, s->name, (int)strlen(s->name));
    w2c_uiFill(ui, name_at[i].x - 4, name_at[i].y, width + 8, 20, LABEL_COLOR);
    w2c_uiText(ui, font, name_at[i].x, name_at[i].y, s->name);
}

/* 7ba0:0639 lines 08cb-0a3e: portrait, player button, Character box. */
static void draw_pictures(W2cUi *ui, const W2cSideChoice *s, int i)
{
    int look = s->controller == W2C_HUMAN ? 4 : s->level;
    if (s->controller == W2C_COMPUTER && s->leader) look = s->level + 7;
    if (look == 4) look = i && i / 2 == (i - 1) / 2 ? 5 : 4;
    if (!s->in_play) look = 6;
    if (look < 0 || look > 9) look = 6;
    Rect r = portrait_src[look];
    w2c_setupPicture(ui, W2C_PIC_SETUPBU, r.x, r.y, r.w, r.h, portrait_at[i].x, portrait_at[i].y);
    if (look >= 7) look -= 7;
    if (look == 5) look = 4;
    if (look == 6) look = 3;
    r = player_src[look];
    w2c_setupPicture(ui, W2C_PIC_SETUPBU, r.x, r.y, r.w, r.h, player_at[i].x, player_at[i].y);
    r = check_src[s->leader == 0];
    w2c_setupPicture(ui, W2C_PIC_SETUPBU, r.x, r.y, r.w, r.h, check_at[i].x, check_at[i].y);
    w2c_uiText(ui, w2c_uiFont(ui, W2C_FONT_CHANCE17, s->body, s->edge, 3), character_at[i].x, character_at[i].y,
               "Character");
}

void w2c_setupSide(W2cUi *ui, const W2cNewGame *game, int side, int redraw)
{
    int first = side < 0 ? 0 : side, end = side < 0 ? W2C_SIDES : side + 1;
    for (int i = first; i < end; ++i) {
        if (side < 0 || redraw) draw_frame(ui, &game->sides[i], i, redraw);
        draw_pictures(ui, &game->sides[i], i);
    }
}

int w2c_setupRating(W2cUi *ui, const W2cNewGame *game)
{
    const int16_t *o = game->options;
    int options = o[0] * 4 + o[1] * 4 + o[2] * 3 + o[3] * 4 - o[4] + o[5];
    if (ui->edition == W2C_CLASSIC_111) {
        int raze = o[W2C_OPT_RAZING];
        options -= o[0] + o[1] + o[3];
        options += raze == 1 ? 3 : raze == 0 ? 6 : 0;
    }
    if (options >= 20) options = 20;
    int levels = 0, computers = 0;
    for (int i = 0; i < W2C_SIDES; ++i) {
        const W2cSideChoice *s = &game->sides[i];
        if (s->in_play && s->controller == W2C_COMPUTER && s->level != W2C_NOT_PLAYING) {
            levels += s->level + 1;
            ++computers;
        }
    }
    int sides = computers ? levels * 80 / (computers * 3) : 80;
    if (sides >= 78) sides = 80;
    int rating = sides + options;
    char text[64];
    const char *format = w2c_string(&ui->strings, ui->edition == W2C_CLASSIC_111 ? 7 : 6, 0);
    snprintf(text, sizeof(text), format ? format : "%d", rating);
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
    w2c_setupPicture(ui, W2C_PIC_MARBLE, 104 - 16, 426 - 0x193 + 0x3c, 184, 20, 104, 426);
    w2c_uiTextCentred(ui, font, 196, 426, text);
    return rating;
}

void w2c_setupLogo(W2cUi *ui)
{
    w2c_setupPicture(ui, W2C_PIC_SSG, 0, 0, 144, 64, 440, 277);
}

static uint8_t *read_all(const W2cUi *ui, const char *relative, size_t *size)
{
    char path[600];
    w2c_installPath(path, sizeof(path), ui->install, relative);
    FILE *f = fopen(path, "rb");
    uint8_t *p = NULL;
    long n = 0;
    if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) && (p = malloc((size_t)n + 1)) != NULL)
        *size = fread(p, 1, (size_t)n, f);
    if (f) fclose(f);
    return p;
}

static int number(const uint8_t *p, size_t at, size_t size, int digits)
{
    char text[4] = {0};
    for (int i = 0; i < digits && at + i < size; ++i) text[i] = (char)p[at + i];
    return atoi(text);
}

void w2c_setupQuote(W2cUi *ui, W2cNewGame *game)
{
    const char *name = w2c_string(&ui->files, 2, 0);
    size_t size = 0, at = 4;
    uint8_t *p = name ? read_all(ui, name, &size) : NULL;
    if (!p) return;
    int count = number(p, 0, size, 2);
    int pick = w2c_dice(&game->random_state, 1, (int16_t)count, 0);
    if (game->quote >= 1) pick = game->quote < count ? game->quote : count;
    char text[260] = {0};
    for (int q = 0; q < pick && at + 3 <= size; ++q) {
        int length = number(p, at, size, 3);
        at += 3;
        if (length < 1 || length > 255) break;
        size_t n = at + (size_t)length + 1 <= size ? (size_t)length + 1 : size - at;
        memcpy(text, p + at, n);
        text[n] = 0;
        text[length - 1] = 0;
        at += n;
    }
    free(p);
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
    int start = 0, line = 0, length = (int)strlen(text);
    for (int i = 0; i < length && line < 8; ++i)
        if (text[i] == '|') {
            text[i] = 0;
            w2c_uiTextCentred(ui, font, quote_at[line].x, quote_at[line].y, text + start);
            ++line;
            start = i + 1;
        }
}

int w2c_setupPresetMatch(const W2cNewGame *game, int preset, W2cSearchEdition edition)
{
    for (int i = 0; i < 6; ++i)
        if (w2c_optionPresets[preset][i] != game->options[i]) return 0;
    return edition != W2C_CLASSIC_111 || w2c_optionPresets[preset][W2C_OPT_RAZING] == game->options[W2C_OPT_RAZING];
}

void w2c_setupLooks(W2cUi *ui, W2cMenuBar *bar, const W2cNewGame *game)
{
    int shift = w2c_setupButtonShift(ui);
    int computers = 0;
    for (int i = 0; i < W2C_SIDES; ++i) {
        const W2cSideChoice *s = &game->sides[i];
        w2c_uiSetLook(ui, shift + 125 + i, 1);
        w2c_uiSetLook(ui, shift + 133 + i, 1);
        w2c_uiSetLook(ui, shift + 149 + i, 1);
        if (s->in_play && s->controller == W2C_COMPUTER && s->level != W2C_NOT_PLAYING) ++computers;
    }
    for (int k = 0; k < 3; ++k) w2c_uiSetLook(ui, shift + 145 + k, w2c_setupPresetMatch(game, k, ui->edition) ? 0 : 1);
    w2c_uiSetLook(ui, shift + 148, 1);
    w2c_uiHide(ui, shift + (game->all_computer ? 143 : 144));
    w2c_uiSetLook(ui, shift + (game->all_computer ? 144 : 143), 1);
    w2c_uiSetLook(ui, shift + 141, 1);
    w2c_uiSetLook(ui, shift + 142, 1);
    w2c_uiSetLook(ui, shift + 157, 1);
    w2c_uiSetLook(ui, shift + 158, computers ? 1 : 2);
    w2c_menuEnable(bar, 0, 0);
    w2c_menuEnableCommand(bar, CMD_SETTINGS, 0);
    w2c_menuEnableCommand(bar, CMD_NEW_GAME, 0);
    w2c_menuEnableCommand(bar, CMD_SAVE_GAME, 0);
    w2c_menuEnableCommand(bar, CMD_LOAD_GAME, w2c_countSavedGames(ui->saves) != 0);
    w2c_menuEnableCommand(bar, CMD_LOAD_MAP, w2c_countSavedMaps(ui->saves) != 0);
    w2c_menuEnableCommand(bar, CMD_SAVE_MAP, game->random_map != 0);
    w2c_menuEnableCommand(bar, CMD_QUIT, 1);
    static const int off[] = {2, 3, 4, 5, 7};
    for (int k = 0; k < 5; ++k) w2c_menuEnable(bar, off[k], 0);
}
