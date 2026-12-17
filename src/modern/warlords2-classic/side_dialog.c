#include "dialog_draw.h"
#include "game_dialogs.h"
#include "text_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Setup Side, opened from a side's portrait or Character box on the setup
 * screen (WARLORD2.EXE 1.02a 7ba0:16ef). Dialog 4 with JOIN.DAT screen 27:
 * 457 OK, 458 Cancel, 459 the name field, 460/461 the leader list one up or
 * down, 462/463 a page up or down, 464-468 the five rows. A computer side
 * picks its leader from CARDS\<K|L|W>nnn.DSC by its level; a human side has
 * none ("N/A"). */

enum {
    SCREEN_SIDE = 27, OK = 457, CANCEL = 458, RENAME = 459, ONE_UP = 460, ONE_DOWN = 461, PAGE_UP = 462,
    PAGE_DOWN = 463, FIRST_ROW = 464, ROWS = 5, MAX_LEADERS = 30, DESCRIPTION_LINES = 6
};

/* list_carried_items(7, ...)'s results, kept between uses as the original
 * keeps them (DS 0x4860 count, 0x486e names). */
static char names[MAX_LEADERS][32];
static int name_count;

/* DS 0x2585 side, 0x5988 and 0x5996 the leader and name to restore, 0x598a
 * the leader shown, 0x598c the leader in each row (-1 for none). */
static struct {
    int side, saved_leader, current, rows[ROWS];
    char saved_name[21];
} s;

static const W2cRect name_field = {229, 138, 188, 22};

/* 796c:03d9 case 7: the leaders of a level, each named by the first line of
 * CARDS\<K|L|W>nnn.DSC (at most 40 bytes read), numbered from 0 while the
 * files exist. */
static void list_leaders(W2cUi *ui, int level)
{
    name_count = 0;
    for (int i = 0; level >= 0 && level < 3 && i < MAX_LEADERS; ++i) {
        char relative[32], path[600], line[41];
        snprintf(relative, sizeof(relative), "CARDS/%c%03d.DSC", "KLW"[level], i);
        w2c_installPath(path, sizeof(path), ui->install, relative);
        FILE *f = fopen(path, "rb");
        if (!f) break;
        size_t n = fread(line, 1, 40, f);
        fclose(f);
        line[n] = 0;
        char *cr = strchr(line, '\r');
        if (cr) *cr = 0;
        snprintf(names[name_count++], sizeof(names[0]), "%s", line);
    }
}

/* 20e1 / 21c6: line n of the shown leader's .DSC. Lines end at CR; the
 * scan steps over the LF and does not look at the character after it, so of
 * two CRs in a row the second stays in the line before. Too few lines give
 * "". */
static void w2c_readCharacterDescriptionLine(W2cUi *ui, int level, int leader, int n, char *out, size_t size)
{
    char relative[32], path[600];
    out[0] = 0;
    if (level < 0 || level > 2) return;
    snprintf(relative, sizeof(relative), "CARDS/%c%03d.DSC", "KLW"[level], leader);
    w2c_installPath(path, sizeof(path), ui->install, relative);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char buffer[2048];
    size_t len = fread(buffer, 1, sizeof(buffer) - 1, f);
    fclose(f);
    memset(buffer + len, 0, sizeof(buffer) - len);
    size_t starts[9] = {0};
    int count = 1;
    for (size_t i = 0; i < len && count < 9; ++i)
        if (buffer[i] == '\r') {
            buffer[i] = 0;
            i += 2;
            starts[count++] = i;
        }
    if (count - 1 > n && starts[n] < sizeof(buffer)) snprintf(out, size, "%s", buffer + starts[n]);
}

static W2cSideChoice *side_of(W2cNewGame *game) { return &game->sides[s.side]; }

static void set_leader(W2cNewGame *game, int leader)
{
    side_of(game)->leader = leader;
    game->scenario_data[0xe0 + 2 * s.side] = (uint8_t)leader;
    game->scenario_data[0xe1 + 2 * s.side] = (uint8_t)(leader >> 8);
}

static void set_name(W2cNewGame *game, const char *name)
{
    snprintf(side_of(game)->name, sizeof(side_of(game)->name), "%s", name);
    memset(game->scenario_data + s.side * 0x14, 0, 0x14);
    memcpy(game->scenario_data + s.side * 0x14, name, strlen(name) < 0x14 ? strlen(name) : 0x13);
}

/* The text colour of a level: Knight 5, Lord 7, Warlord 9; any other level
 * leaves the font as it is. */
static W2cFont *level_font(W2cUi *ui, int level)
{
    static const int colors[3] = {5, 7, 9};
    if (level >= 0 && level < 3) return w2c_uiFont(ui, W2C_FONT_CHANCE17, colors[level], 0, 3);
    return &ui->fonts[W2C_FONT_CHANCE17];
}

static const char *leader_name(int index)
{
    return index >= 0 && index < MAX_LEADERS ? names[index] : "";
}

/* 1beb: the list box (cleared when asked) and a computer side's rows, the
 * shown leader in white. */
static void w2c_drawSetupLeaderList(W2cUi *ui, W2cNewGame *game, int clear)
{
    const W2cSideChoice *side = side_of(game);
    if (clear) {
        W2cRect r = {188, 248, 188, 102};
        w2c_drawBevel(ui, r, 4, 2);
        w2c_uiFill(ui, r.x + 1, r.y + 1, r.w - 2, r.h - 2, 3);
    }
    if (side->controller == 0) return;
    for (int i = 0; i < ROWS && s.rows[i] >= 0; ++i) {
        W2cFont *font = s.rows[i] == s.current ? w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3)
                                               : level_font(ui, side->level);
        w2c_uiText(ui, font, 196, 252 + 19 * i, leader_name(s.rows[i]));
    }
}

/* 1d14: the shown leader's name and six lines of description. */
static void w2c_drawSetupLeaderDescription(W2cUi *ui, W2cNewGame *game)
{
    const W2cSideChoice *side = side_of(game);
    if (side->controller != W2C_COMPUTER) {
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
        w2c_uiText(ui, font, 196, 224, "N/A");
        w2c_uiText(ui, font, 384, 224, "N/A");
        return;
    }
    W2cFont *font = level_font(ui, side->level);
    w2c_dialogRestore(ui, 72, 174, 188, 20);
    w2c_uiText(ui, font, 192, 224, leader_name(s.current));
    w2c_dialogRestore(ui, 264, 174, 112, 120);
    for (int n = 1; n <= DESCRIPTION_LINES; ++n) {
        char line[256];
        w2c_readCharacterDescriptionLine(ui, side->level, s.current, n, line, sizeof(line));
        w2c_uiText(ui, font, 384, 224 + 20 * (n - 1), line);
    }
}

/* Three outlines: the side's edge colour, then its body colour twice, each
 * a pixel up and left of the last. */
static void frame(W2cUi *ui, W2cRect r, const W2cSideChoice *side)
{
    w2c_drawOutline(ui, r.x, r.y, r.w, r.h, side->edge);
    --r.x, --r.y;
    w2c_drawOutline(ui, r.x, r.y, r.w, r.h, side->body);
    --r.x, --r.y;
    w2c_drawOutline(ui, r.x, r.y, r.w, r.h, side->body);
}

/* A heading on a frame's top edge, on colour 3. */
static void heading(W2cUi *ui, W2cFont *font, int x, int y, const char *text)
{
    w2c_uiFill(ui, x, y, w2c_textWidth(font, text, (int)strlen(text)), 17, 3);
    w2c_uiText(ui, font, x, y, text);
}

/* 1810(0). */
static void w2c_drawSetupSideDialog(W2cUi *ui, W2cNewGame *game)
{
    const W2cSideChoice *side = side_of(game);
    w2c_uiTextCentred(ui, w2c_uiFont(ui, W2C_FONT_CHANCE36, 15, 0, 3), 320, 55, "Setup Side");
    frame(ui, (W2cRect){138, 107, 368, 67}, side);
    frame(ui, (W2cRect){138, 194, 368, 165}, side);
    W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, side->body, side->edge, 3);
    heading(ui, font, 160, 96, "Side Name");
    heading(ui, font, 160, 181, "Leader");
    w2c_drawShield(ui, s.side, 144, 122);
    w2c_drawShield(ui, s.side, 456, 122);
    w2c_drawShield(ui, s.side, 144, 202);
    font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 15, 0, 3);
    w2c_uiTextCentred(ui, font, 320, 116, "Retype the name of this side");
    w2c_drawField(ui, font, name_field, side->name);
    w2c_drawHline(ui, 196, 218, 72, 0);
    w2c_drawHline(ui, 384, 218, 96, 0);
    w2c_uiText(ui, font, 196, 203, "Name");
    w2c_uiText(ui, font, 384, 203, "Description");
    w2c_drawSetupLeaderList(ui, game, 1);
    w2c_drawSetupLeaderDescription(ui, game);
}

/* 1ae9: rows with a leader can be picked; the arrows only where the list
 * can move, and never for a human side. */
static void w2c_setSetupSideLooks(W2cUi *ui, W2cNewGame *game)
{
    for (int i = 0; i < ROWS; ++i) w2c_uiSetLook(ui, FIRST_ROW + i, s.rows[i] < 0 ? 2 : 1);
    w2c_uiSetLook(ui, OK, 1);
    w2c_uiSetLook(ui, CANCEL, 1);
    w2c_uiSetLook(ui, RENAME, 1);
    int up = 0, down = 0;
    if (side_of(game)->controller != 0) {
        up = s.rows[0] > 0;
        down = name_count - 1 > s.rows[ROWS - 1] && s.rows[ROWS - 1] > 0;
    }
    w2c_uiSetLook(ui, ONE_UP, up ? 1 : 2);
    w2c_uiSetLook(ui, PAGE_UP, up ? 1 : 2);
    w2c_uiSetLook(ui, ONE_DOWN, down ? 1 : 2);
    w2c_uiSetLook(ui, PAGE_DOWN, down ? 1 : 2);
}

/* 1ed6: every row one leader on; rows past either end become empty. */
static void w2c_scrollSetupLeaderList(W2cUi *ui, W2cNewGame *game, int step)
{
    for (int i = 0; i < ROWS; ++i) {
        s.rows[i] += step;
        if (s.rows[i] < 0 || s.rows[i] >= name_count) s.rows[i] = -1;
    }
    w2c_drawSetupLeaderList(ui, game, 1);
    w2c_setSetupSideLooks(ui, game);
}

/* 1f28: up to five leaders on, as far as the list goes. */
static void w2c_pageSetupLeaderList(W2cUi *ui, W2cNewGame *game, int direction)
{
    int last = name_count - s.rows[ROWS - 1] - 1;
    int step = direction < 0 ? -(s.rows[0] > 5 ? 5 : s.rows[0]) : (last > 5 ? 5 : last);
    s.rows[0] += step;
    for (int i = 1; i < ROWS; ++i) s.rows[i] = s.rows[i - 1] + 1;
    w2c_drawSetupLeaderList(ui, game, 1);
    w2c_setSetupSideLooks(ui, game);
}

/* 1e8f. */
static void w2c_pickSetupLeaderRow(W2cUi *ui, W2cNewGame *game, int row)
{
    if (s.rows[row] >= 0) {
        s.current = s.rows[row];
        set_leader(game, s.current);
        w2c_drawSetupLeaderList(ui, game, 0);
        w2c_drawSetupLeaderDescription(ui, game);
    }
    w2c_setSetupSideLooks(ui, game);
}

W2cScreenResult w2c_runSetupSide(W2cUi *ui, W2cMenuBar *bar, W2cNewGame *game, int side)
{
    if (side < 0 || side >= W2C_SIDES || !game->sides[side].in_play) return W2C_SCREEN_DONE;
    W2cSideChoice *choice = &game->sides[side];
    s.side = side;
    s.saved_leader = choice->leader;
    snprintf(s.saved_name, sizeof(s.saved_name), "%s", choice->name);
    for (int i = 0; i < ROWS; ++i) s.rows[i] = -1;
    if (choice->controller == W2C_COMPUTER) {
        list_leaders(ui, choice->level);
        for (int i = 0; i < ROWS; ++i) s.rows[i] = i < name_count ? i : -1;
        s.current = choice->leader;
        if (choice->leader >= ROWS)
            for (int i = 0; i < ROWS; ++i) s.rows[i] += choice->leader - (ROWS - 1);
    }
    if (!w2c_dialogOpen(ui, W2C_DIALOG_SETUP)) return W2C_SCREEN_MISSING;
    w2c_drawSetupSideDialog(ui, game);
    if (!w2c_uiUseScreen(ui, SCREEN_SIDE)) {
        w2c_dialogClose(ui);
        return W2C_SCREEN_MISSING;
    }
    w2c_setSetupSideLooks(ui, game);
    w2c_drawDefaultFrame(ui, OK);
    for (;;) {
        int id = w2c_dialogNextButton(ui, bar, CANCEL, OK);
        switch (id) {
        case W2C_DIALOG_CLOSED: return W2C_SCREEN_CLOSED;
        case OK: w2c_dialogClose(ui); return W2C_SCREEN_DONE;
        case CANCEL:
            set_name(game, s.saved_name);
            set_leader(game, s.saved_leader);
            w2c_dialogClose(ui);
            return W2C_SCREEN_CANCELLED;
        case RENAME: {
            /* 1f8f: at most 14 letters while the name is under 128 pixels. */
            char name[21];
            snprintf(name, sizeof(name), "%s", choice->name);
            int ok = w2c_textInput(ui, name_field.x, name_field.y, name_field.w, name_field.h, name, 15, 128);
            set_name(game, name);
            if (!ok) return W2C_SCREEN_CLOSED;
            w2c_setSetupSideLooks(ui, game);
            break;
        }
        case ONE_UP: w2c_scrollSetupLeaderList(ui, game, -1); break;
        case ONE_DOWN: w2c_scrollSetupLeaderList(ui, game, 1); break;
        case PAGE_UP: w2c_pageSetupLeaderList(ui, game, -1); break;
        case PAGE_DOWN: w2c_pageSetupLeaderList(ui, game, 1); break;
        default:
            if (id >= FIRST_ROW && id < FIRST_ROW + ROWS) w2c_pickSetupLeaderRow(ui, game, id - FIRST_ROW);
            break;
        }
    }
}
