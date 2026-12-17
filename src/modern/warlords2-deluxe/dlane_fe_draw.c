#include "dlane_fe.h"
#include "dlane2.h"
#include "dlane5_ui.h"
#include "dlane6_ui.h"
#include "dlane8_ui.h"
#include "saved_player.h"

static uint8_t startup[640*480], setup[640*480], dialog[494*374], buttons[252*212*3];
static uint8_t controls[640*300], preview[264*225];
static const char *const sets[] = {"Army", "City", "Shield", "Terrain"};
static const char *const pages[] = {"start", "chooser", "setup", "sets", "offer"};

void w2d_l10_blit(int16_t image, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t x, int16_t y)
{
    if (image == 197 && sx >= 0 && sy >= 0 && sx+w <= 640 && sy+h <= 100)
        fe_blit(controls + 640*(100+sy) + sx, 640, x, y, w, h);
}

static int graphics(void)
{
    static int loaded;
    if (!loaded) {
        loaded = fe_picture("PICTS", "", "STARTUP", 5, 640, 480, startup) &&
                 fe_picture("PICTS", "", "STRTBUT", 3, 252, 636, buttons) &&
                 fe_picture("PICTS", "", "NEWSCEN", 3, 494, 374, dialog) &&
                 fe_picture("PICTS", "", "SETUP", 5, 640, 480, setup) &&
                 fe_picture("PICTS", "", "SETUPB", 3, 640, 300, controls);
    }
    return loaded;
}

int fe_shot(const char *name)
{
    if (!fe.shots) return 1;
    char path[640];
    int n = snprintf(path, sizeof(path), "%s/%s.bmp", fe.shots, name);
    return n > 0 && n < (int)sizeof(path) && w2_screenSaveBitmap(fe.screen, path);
}

void w2d_l5_drawButton(int16_t index)
{
    const uint8_t *b = fe.view + 22 + index * 33;
    int id = lane8Word(b), x = lane8Word(b+2), y = lane8Word(b+4);
    int w = lane8Word(b+6), h = lane8Word(b+8), state = lane8Word(b+14);
    int down = id == fe.pressed;
    if (state == -1) return;
    if (fe.page == FE_START && id <= 3) {
        int frame = state == 2 ? 2 : down;
        fe_blit(buttons + 252 * ((id-1)*212 + frame*53), 252, x, y, w, h);
    } else if (fe.page == FE_SETUP && id >= 30 && id <= 37) {
        int i = id - 30;
        int col = fe.present[i] ? fe.control[i] ? fe.mode[i]+1 : 0 : 4;
        fe_blit(controls + 640*(100+25*down) + 80*col, 640, x, y, w, h);
    } else if (fe.page == FE_SETUP && id == 5) {
        fe_blit(controls + 512 + 640*23*(state == 2 ? 2 : down), 640, x, y, w, h);
    } else if (id >= 100) {
        int selected = fe.box[21] + id - 100 == fe.box[23];
        fe_rect(x, y, w, h, selected ? 50 : 0);
        fe_text(x, y+1, w, fe.label[index], selected ? 62 : 95);
    } else {
        fe_rect(x, y, w, h, down ? 50 : 0);
        w2d_xShadowRect((int16_t)x, (int16_t)y, (int16_t)(x+w-1), (int16_t)(y+h-1),
                        down ? 1 : 95, down ? 95 : 1);
        fe_text(x+1, y+(h-18)/2, w-2, fe.label[index], state == 2 ? 54 : 95);
    }
}

static void start(void)
{
    char folder[9], title[21];
    fe_blit(startup, 640, 0, 0, 640, 480);
    if (!w2d_assetDirectoryName(folder, (char *)fe.current+60, 8)) { fe.failed = 1; return; }
    if (fe_picture("SCENARIO", folder, "SCENARIO", 1, 264, 225, preview))
        fe_blit(preview, 264, 337, 145, 264, 225);
    snprintf(title, sizeof(title), "%.20s", (char *)fe.current);
    uint8_t text[21];
    w2d_drawStartupTitle((uint8_t *)title, text);
    fe_add(1, 'n', 39, 145, 252, 53, "");
    fe_add(2, 'r', 39, 231, 252, 53, "");
    fe_add(3, 13, 39, 317, 252, 53, "");
    if (fe.canQuit) fe_add(9, 27, 528, 417, 62, 24, "Quit");
    fe_text(53, 420, 456, "N   New scenario       Enter   Player setup       Esc   Quit", 255);
    w2d_startupLegal(&fe.network, fe.current+20);
    w2d_l10_button(2, 2);  /* Random maps are not a local Deluxe scenario. */
}

static void chooser(void)
{
    int scenario = fe.page == FE_SCENARIO;
    int x = scenario ? 89 : 219, y = 157;
    if (scenario) {
        fe_blit(startup, 640, 0, 0, 640, 480);
        fe_blit(dialog, 494, 73, 53, 494, 374);
        fe_text(322, 110, 186, fe.stats[0], 95);
        fe_text(285, 184, 260, fe.stats[1], 95);
        fe_text(330, 247, 74, fe.stats[2], 95);
        fe_text(430, 247, 74, fe.stats[3], 95);
        fe_text(379, 298, 74, fe.stats[4], 95);
    } else {
        fe_blit(setup, 640, 0, 0, 640, 480);
        fe_rect(193, 96, 254, 320, 50);
        w2d_xShadowRect(193, 96, 446, 415, 95, 0);
        fe_text(194, 108, 252, sets[fe.kind], 95);
    }
    fe_rect(x, y, 168, 200, 0);
    for (int i = 0; i < fe.box[24]; ++i)
        fe_add(100+i, 0, x, y+20*i, 168, 20, fe.rows[fe.box[21]+i]);
    fe_add(3, W2_KEY_UP, x+170, y, 24, 24, "^");
    fe_add(4, W2_KEY_DOWN, x+170, y+176, 24, 24, "v");
    fe_add(5, W2_KEY_LEFT, x+170, y+30, 24, 24, "<<");
    fe_add(6, W2_KEY_RIGHT, x+170, y+146, 24, 24, ">>");
    fe_add(1, 13, x, 371, 80, 24, "OK");
    fe_add(2, 27, x+88, 371, 80, 24, "Cancel");
    if (scenario) w2d_newscenLegal(&fe.index);
}

void w2d_l10_setLiteral(int16_t id, uint32_t text)
{
    if (id < 1 || id > 8 || text != L10_GAME(20*(id-1))) return;
    char name[21];
    snprintf(name, sizeof(name), "%.20s", (char *)fe.scenario.state + 20*(id-1));
    int x = id <= 4 ? 32 : 219, y = 50 + (id-1)%4*92;
    fe_rect(x, y, 158, 19, 0);
    fe_text(x, y, 158, name, 95);
}

void w2d_l10_image(int16_t id, int16_t value)
{
    if (id < 1 || id > 8 || value < 25 || value > 35) return;
    int x = id <= 4 ? 34 : 221, y = 71 + (id-1)%4*92;
    int col = value >= 31 ? value - 31 : value - 25;
    int row = value >= 31 ? 140 : 100;
    fe_blit(controls + row*640 + 400 + col*40, 640, x, y, 40, 40);
}

int16_t w2d_l10_rating(void)
{
    return w2d_setupDifficulty(fe.options, fe.present, fe.mode, fe.control);
}
void w2d_l10_ratingLabel(int16_t id, uint32_t format, int16_t rating)
{
    (void)id; (void)format;
    char text[48];
    snprintf(text, sizeof(text), "Difficulty Rating   %d%%", rating);
    fe_rect(419, 256, 174, 23, 0);
    fe_text(419, 258, 174, text, 95);
}

static void players(void)
{
    int16_t depth = 0;
    fe_blit(setup, 640, 0, 0, 640, 480);
    for (int i = 0; i < 8; ++i) {
        int x = i < 4 ? 83 : 270, y = 71 + i%4*92;
        fe_add(30+i, '1'+i, x, y, 80, 25, "");
        if (fe.present[i]) {
            int id = (fe.enhance[i] ? 22 : 14) + i;
            fe_add(id, 0, x, y+26, 101, 18, fe.enhance[i] ? "+ Enhanced" : "Enhance");
        } else w2d_l10_button((int16_t)(30+i), 2);
    }
    fe_rect(418, 58, 174, 22, 50);
    fe_text(418, 60, 174, "Custom sets", 95);
    for (int i = 0; i < SET_COUNT; ++i) {
        char label[40];
        snprintf(label, sizeof(label), "%s   %s", sets[i], fe.sets[i]);
        fe_add(50+i, "acst"[i], 418, 85+38*i, 174, 29, label);
    }
    fe_add(5, 13, 442, 305, 128, 23, "");
    if (fe.canReturn) fe_add(60, 27, 442, 345, 128, 24, "Main Menu");
    fe_rect(27, 416, 566, 35, 0);
    fe_text(27, 424, 566, "1-8   Change player       A / C / S / T   Choose sets       Enter   Begin", 95);
    w2d_drawSetup(&depth, fe.present, fe.mode, fe.control, fe.enhance, fe.owners, fe.dirty,
                  fe.lastMode, fe.lastControl, fe.lastEnhance);
    w2d_setupLegal(fe.pending, &fe.network, &fe.mail, &fe.greatest, fe.present, fe.control,
                   fe.mode, fe.enhance, fe.owners);
    /* The local session loader enters a human opening turn. */
    for (int i = 0; i < 8; ++i) {
        if (!fe.present[i] || fe.mode[i] == 3) continue;
        if (fe.control[i]) {
            w2d_l10_button(5, 2);
            fe_rect(27, 416, 566, 35, 0);
            fe_text(27, 424, 566, "Use 1-8 to make the first active player human to begin.", 95);
        }
        break;
    }
}

static void offer(void)
{
    char text[80];
    snprintf(text, sizeof(text), "%.19s offers to join your army.", fe.session.player->hero_name);
    fe_rect(18, 409, 351, 55, 0);
    fe_text(18, 411, 351, text, 95);
    fe_add(1, 13, 52, 433, 130, 26, "Enter   Accept");
    fe_add(2, 27, 202, 433, 130, 26, "Esc   Decline");
}

void fe_draw(void)
{
    if (!graphics()) { fe.failed = 1; return; }
    memset(fe.view, 0, sizeof(fe.view));
    if (fe.page == FE_START) start();
    else if (fe.page == FE_SETUP) players();
    else if (fe.page == FE_MAP) offer();
    else chooser();
    if (fe.failed) return;
    w2d_markAllButtons((uint8_t *)&fe.table, fe.view, &fe.changed);
    w2d_l10_refresh();
    w2_screenPresent(fe.screen);
    if (!fe.pressed && !fe_shot(pages[fe.page])) fe.failed = 1;
    fe.redraw = 0;
}
