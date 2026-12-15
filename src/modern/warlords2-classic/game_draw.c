#include "game_draw.h"
#include "game_logic.h"
#include "game_world.h"
#include "production.h"
#include "setup_draw.h"
#include "ui_data.h"
#include <stdio.h>
#include <string.h>

enum { TACTICAL_X = 16, TACTICAL_Y = 30, HERO = 0x1c, VIEW_PX = W2C_VIEW_SIZE * W2C_TILE_PIXELS };

static int16_t word_at(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | (uint16_t)p[1] << 8);
}

static int16_t clamp16(int v, int lo, int hi)
{
    return (int16_t)(v < lo ? lo : v > hi ? hi : v);
}

void w2c_gameDrawTactical(W2cGameScreen *s)
{
    W2cGame *g = &w2c_game;
    if (g->turn.levels[g->rules.current_side] == 1 && !word_at(g->scenario + 0x159)) return;
    W2cPoint centre = g->new_world.viewport;
    centre.x = clamp16(centre.x, 4, W2C_MAP_WIDTH - 5);
    centre.y = clamp16(centre.y, 4, W2C_MAP_HEIGHT - 5);
    W2cMapView view = {0};
    W2cMapDisplay display = {0};
    W2cMapActors actors = {g->armies, g->selection.leader, g->items, &g->selection.preview, g->world.army_count};
    view.low.x = (int16_t)(centre.x - 4);
    view.low.y = (int16_t)(centre.y - 4);
    view.high.x = (int16_t)(centre.x + 4);
    view.high.y = (int16_t)(centre.y + 4);
    g->selection.viewport = view.low;
    view.tiles = g->tiles;
    view.overlay = g->overlay;
    view.priorities = (const uint8_t *)g->world.strength;
    view.hidden = g->rules.hidden_map;
    w2c_clearFogTiles(&view);
    w2c_buildMapDisplay(&view, &actors, &display, centre);
    W2cMapPainter painter = w2c_boardPainter(&s->graphics);
    int16_t refresh = 1;
    w2c_drawMapDisplay(g->rules.edition, &display, view.hidden, &refresh, &painter);
    for (unsigned y = 0; y < VIEW_PX; ++y)
        w2c_unpackPictureRow(&s->graphics.viewport, y, s->ui->scene + (TACTICAL_Y + y) * W2_SCREEN_WIDTH + TACTICAL_X);
    s->ui->dirty = 1;
}

void w2c_gameDrawStrategic(W2cGameScreen *s)
{
    W2cPoint centre = w2c_game.new_world.viewport;
    w2c_drawStrategicMap(s->ui, s->strategic, centre);
}

void w2c_gameDrawArmyPanel(W2cGameScreen *s)
{
    w2c_setupPicture(s->ui, W2C_PIC_MARBLE, 0, 60, 360, 66, 16, 403);
}

void w2c_gameDrawInfoPanel(W2cGameScreen *s)
{
    w2c_setupPicture(s->ui, W2C_PIC_MARBLE, 0, 0, 224, 114, 400, 355);
}

void w2c_gameBlankMaps(W2cGameScreen *s)
{
    w2c_uiFill(s->ui, W2C_STRATEGIC_X, W2C_STRATEGIC_Y, W2C_STRATEGIC_W, W2C_STRATEGIC_H, 0);
    w2c_uiFill(s->ui, TACTICAL_X, TACTICAL_Y, VIEW_PX, VIEW_PX, 0);
}

static void shield(W2cUi *ui, int side, int x)
{
    w2c_setupPictureKey(ui, 9, side / 4 * 16 + 0x70, side % 4 * 14 + 0x5e, 16, 14, x, 2, 1);
}

void w2c_gameDrawTurnStrip(W2cGameScreen *s, int full, int quiet)
{
    const W2cGame *g = &w2c_game;
    W2cUi *ui = s->ui;
    int sides[8], n = 0, cur = 0;
    for (int i = 0; i < 8; ++i) {
        int side = g->turn.order[i];
        if (side < 0 || side > 7 || !g->turn.active[side]) continue;
        if (side == g->rules.current_side) cur = n;
        sides[n++] = side;
    }
    if (!n) return;
    int left = (8 - n) * 16;
    if (full) {
        char text[24];
        w2c_uiFill(ui, 437, 0, 202, 17, 15);
        W2cFont *font = w2c_uiFont(ui, W2C_FONT_CHANCE17, 0, 15, 3);
        snprintf(text, sizeof(text), "Turn %d", w2c_gameTurn(&g->turn));
        w2c_uiText(ui, font, left + 0x1fc - w2c_textWidth(font, text, (int)strlen(text)), 0, text);
        for (int k = 0; k < n; ++k) shield(ui, sides[k], left + k * 16 + 0x200);
    } else if (!quiet) {
        int prev = (cur + n - 1) % n, x = left + prev * 16 + 0x200;
        w2c_uiFill(ui, x - 3, 1, 17, 15, 15);
        shield(ui, sides[prev], x);
        if (n > 1) {
            x = left + cur * 16 + 0x200;
            w2c_uiFill(ui, x - 3, 1, 17, 15, 0);
            shield(ui, sides[cur], x);
        }
    }
    ui->dirty = 1;
}

static void look(void *context, int id, int value)
{
    w2c_uiSetLook(context, id, value);
}

static void hide(void *context, int id)
{
    w2c_uiHide(context, id);
}

static void menu(void *context, int index, int on)
{
    w2c_menuEnable(context, index, on);
}

static void command(void *context, int id, int on)
{
    w2c_menuEnableCommand(context, id, on);
}

/* 2372:0f9f: the command's item is enabled. */
static int command_on(const W2cMenuBar *bar, int id)
{
    for (int m = 0; m < W2C_MENUS; ++m)
        for (int i = 0, n = 0; i < w2c_menus[m].count; ++i) {
            const W2cMenuItem *item = &w2c_menus[m].items[i];
            if (item->text[0] == '%') continue;
            if (item->command == id) return (int)((bar->menus[m].enabled >> (n + 1)) & 1);
            ++n;
        }
    return 0;
}

static int has_hero(const W2cGame *g, int side)
{
    for (int i = 0; i < g->world.army_count; ++i)
        if (g->armies[i].owner == side && g->armies[i].type == HERO) return 1;
    return 0;
}

static void menu_state(W2cGameScreen *s, W2cGameMenus *m)
{
    const W2cGame *g = &w2c_game;
    const W2cSelectedArmy *sel = g->selection.leader;
    int side = g->rules.current_side;
    memset(m, 0, sizeof(*m));
    m->saved_games = w2c_countSavedGames(s->ui->saves);
    m->saved_maps = w2c_countSavedMaps(s->ui->saves);
    m->random_map = word_at(g->scenario + 0x120);
    m->started = word_at(g->scenario + 0x130);
    m->selected = sel != NULL;
    m->cities_owned = g->turn.cities_owned[side];
    m->diplomacy = word_at(g->scenario + 0x11c);
    m->has_hero = has_hero(g, side);
    m->turn = w2c_gameTurn(&g->turn);
    m->turn_locked = word_at(g->scenario + 0x15b);
    if (!sel) return;
    int at = sel->position.y * W2C_MAP_WIDTH + sel->position.x, cls = g->scenario[0x710 + (g->tiles[at] & 0xff)];
    int hero = sel->type == HERO, index = (int)(sel - g->armies);
    m->terrain_class = (int16_t)cls;
    m->plant_flag = hero && g->items[side].location == 3 && g->items[side].carrier == index &&
                    !(g->overlay[at] & 0x40) && cls != 10 && cls != 11 && cls != 2 && cls != 3;
    for (int i = 0; i < g->world.site_count; ++i) {
        const W2cSite *site = &g->sites[i];
        if (site->position.x != sel->position.x || site->position.y != sel->position.y) continue;
        m->search = (hero || site->type == 1) && cls == 0xb && !((g->tiles[at] >> 8) & 0x40);
        break;
    }
}

void w2c_gameButtonsAndMenus(W2cGameScreen *s)
{
    W2cGame *g = &w2c_game;
    const W2cSelectedArmy *sel = g->selection.leader;
    int side = g->rules.current_side;
    W2cGameButtons b;
    memset(&b, 0, sizeof(b));
    s->moves_total = g->selection.preview.count;    /* DS 2ea6 and 2ea8 (1c8c:0963) */
    s->moves_shown = g->selection.preview.cursor;
    w2c_openGroupPanel(&g->turn, &s->panel);         /* DS 30f6 and 6842 */
    b.selected = sel != NULL;
    b.moves_total = s->moves_total;
    b.moves_shown = s->moves_shown;
    b.army_in_reach = w2c_armyInReach(g->armies, g->world.army_count, (uint8_t)side, g->computer.last_army); /* DS 3250 */
    b.destination_set = sel && sel->destination.x >= 0 && sel->destination.y >= 0;
    b.stack_count = s->panel.count;
    b.all_selected = w2c_stackAllSelected(b.selected, s->panel.count, s->panel.selected);
    b.diplomacy = word_at(g->scenario + 0x11c);
    b.stance = g->diplomacy[side * 9];
    W2cButtonOps buttons = {s->ui, look, hide, look};
    w2c_gameButtonLooks(&b, &buttons);
    W2cGameMenus m;
    menu_state(s, &m);
    W2cMenuOps menus = {&s->bar, menu, command};
    w2c_gameMenuEnables(&m, &menus);
    for (int i = 0; i < W2C_SHORTCUTS; ++i)  /* 545c:00aa */
        w2c_uiSetLook(s->ui, 0xb3 + i, command_on(&s->bar, s->ui->shortcuts.ids[i]) ? 1 : 2);
}

void w2c_gameButtonsGrey(W2cGameScreen *s)
{
    W2cButtonOps buttons = {s->ui, look, hide, look};
    w2c_gameButtonsOff(&buttons);
}
