#include "fe_game_blocks.h"

#include <string.h>

#include "block_hooks.h"
#include "game_logic.h"
#include "image_bridge.h"
#include "production.h"

W2C_CALLEE_HOOK(void, w2c_uiLookOriginal, (int16_t id, int16_t look))
W2C_CALLEE_HOOK(void, w2c_uiHideOriginal, (int16_t id))
W2C_CALLEE_HOOK(void, w2c_uiRedrawOriginal, (int16_t id, int16_t look))
W2C_CALLEE_HOOK(int16_t, w2c_armyInReachOriginal, (void))
W2C_CALLEE_HOOK(void, w2c_shortcutLooksOriginal, (void))
W2C_CALLEE_HOOK(int16_t, w2c_usedGameSlotsOriginal, (void))
W2C_CALLEE_HOOK(int16_t, w2c_usedMapSlotsOriginal, (void))
W2C_CALLEE_HOOK(void, w2c_menuEnableOriginal, (int16_t menu, int16_t on))
W2C_CALLEE_HOOK(void, w2c_menuCommandOriginal, (int16_t command, int16_t on))

enum { ARMY_SEG = 0x1e1d, ARMIES = 0x8880, ARMY = 22, TILE_ROW = 0xe0, OVERLAY_ROW = 0x70, HERO = 0x1c };

static int16_t word_at(const uint8_t *p, unsigned offset)
{
    return (int16_t)(p[offset] | p[offset + 1] << 8);
}

static void button_look(void *context, int id, int look)
{
    (void)context;
    W2C_CALL(w2c_uiLookOriginal)((int16_t)id, (int16_t)look);
}

static void button_hide(void *context, int id)
{
    (void)context;
    W2C_CALL(w2c_uiHideOriginal)((int16_t)id);
}

static void button_redraw(void *context, int id, int look)
{
    (void)context;
    W2C_CALL(w2c_uiRedrawOriginal)((int16_t)id, (int16_t)look);
}

static void menu_enable(void *context, int menu, int on)
{
    (void)context;
    W2C_CALL(w2c_menuEnableOriginal)((int16_t)menu, (int16_t)on);
}

static void menu_command(void *context, int command, int on)
{
    (void)context;
    W2C_CALL(w2c_menuCommandOriginal)((int16_t)command, (int16_t)on);
}

void w2c_gameButtonsOffBlock(uint8_t *uiPtr, uint8_t *uiHead, uint8_t *border, uint8_t *elems)
{
    W2cButtonOps ops = {NULL, button_look, button_hide, button_redraw};
    (void)uiPtr; (void)uiHead; (void)border; (void)elems;  /* the original element routines reach them */
    w2c_gameButtonsOff(&ops);
}

/* The selected army: the far pointer at ds:0x5e62 into the army records (a spec holds none or the first). */
static const uint8_t *selected_army(const uint8_t *selPtr, const uint8_t *armies)
{
    int16_t offset = word_at(selPtr, 0), segment = word_at(selPtr, 2);
    if (!offset && !segment) return NULL;
    unsigned index = segment == ARMY_SEG && (uint16_t)offset >= ARMIES ? ((uint16_t)offset - ARMIES) / ARMY : 0;
    return armies + index * ARMY;
}

static void menu_state(W2cGameMenus *m, const uint8_t *selPtr, const uint8_t *sc, const uint8_t *armies,
                       const uint8_t *tiles, const uint8_t *overlay, const uint8_t *cities)
{
    W2cBridge *b = w2c_bridgeReset();
    int side = word_at(sc, 0x110);
    const uint8_t *army = selected_army(selPtr, armies);
    memset(m, 0, sizeof(*m));
    m->saved_games = W2C_CALL(w2c_usedGameSlotsOriginal)();  /* 7721:0e25, DS 0x4712 */
    m->saved_maps = W2C_CALL(w2c_usedMapSlotsOriginal)();    /* 7721:0e42, DS 0x4672 */
    m->random_map = word_at(sc, 0x120);
    m->started = word_at(sc, 0x130);
    m->diplomacy = word_at(sc, 0x11c);
    m->turn_locked = word_at(sc, 0x15b);
    m->cities_owned = word_at(cities, 2u * (unsigned)side);
    b->turn.round = (uint16_t)word_at(sc, 0x135);
    m->turn = w2c_gameTurn(&b->turn);
    for (int cx = word_at(sc, 0x181); cx > 0; --cx) {
        const uint8_t *a = armies + (cx - 1) * ARMY;
        if ((int8_t)a[4] == HERO && (int8_t)a[5] == side) m->has_hero = 1;
    }
    m->selected = army != NULL;
    if (!army) return;
    int x = word_at(army, 0), y = word_at(army, 2), type = (int8_t)army[4];
    unsigned tile = (unsigned)y * TILE_ROW + 2u * (unsigned)x;
    int cls = sc[0x710 + tiles[tile]], hidden = tiles[tile + 1] & 0x40, ground = overlay[y * OVERLAY_ROW + x] & 0x40;
    int item = 0xcff + 29 * side;
    m->terrain_class = (int16_t)cls;
    m->plant_flag = type == HERO && sc[item] == 3 && word_at(selPtr, 2) == ARMY_SEG &&
                    (uint16_t)word_at(selPtr, 0) == (uint16_t)(ARMIES + word_at(sc, (unsigned)item + 1) * ARMY) &&
                    !ground && cls != 10 && cls != 11 && cls != 2 && cls != 3;
    for (int i = 0; i < word_at(sc, 0x80f); ++i) {
        const uint8_t *site = sc + 0x811 + 31 * i;
        if (word_at(site, 0) != x || word_at(site, 2) != y) continue;
        m->search = (type == HERO || site[24] == 1) && cls == 0xb && !hidden;
        break;
    }
}

void w2c_gameMenuEnablesBlock(W2C_GAME_BLOCKS)
{
    W2cGameMenus m;
    W2cMenuOps menus_ops = {NULL, menu_enable, menu_command};
    (void)uiPtr; (void)uiHead; (void)border; (void)elems; (void)menuPtr; (void)menuHead; (void)menus; (void)cmds;
    (void)shortcuts; (void)moves; (void)stackCount; (void)included; (void)viewport; (void)saved; (void)maps;
    menu_state(&m, selPtr, sc, armies, tiles, overlay, cities);
    w2c_gameMenuEnables(&m, &menus_ops);
}

void w2c_gameButtonLooksBlock(W2C_GAME_BLOCKS)
{
    W2cGameButtons g;
    W2cGameMenus m;
    W2cButtonOps ops = {NULL, button_look, button_hide, button_redraw};
    W2cMenuOps menus_ops = {NULL, menu_enable, menu_command};
    int16_t flags[8];
    const uint8_t *army = selected_army(selPtr, armies);
    int side = word_at(sc, 0x110);
    (void)uiPtr; (void)uiHead; (void)border; (void)elems; (void)menuPtr; (void)menuHead; (void)menus; (void)cmds;
    (void)shortcuts; (void)viewport; (void)saved; (void)maps;
    memset(&g, 0, sizeof(g));
    g.selected = army != NULL;
    g.moves_total = word_at(moves, 0);
    g.moves_shown = word_at(moves, 2);
    g.army_in_reach = W2C_CALL(w2c_armyInReachOriginal)() != 0;  /* 8c07:09e7 */
    g.destination_set = army && word_at(army, 0x12) >= 0 && word_at(army, 0x14) >= 0;
    for (int i = 0; i < 8; ++i) flags[i] = word_at(included, 2u * (unsigned)i);
    g.stack_count = word_at(stackCount, 0);
    g.all_selected = w2c_stackAllSelected(g.selected, g.stack_count, flags);
    g.diplomacy = word_at(sc, 0x11c);
    g.stance = sc[0x153b + side * 9];
    w2c_gameButtonLooks(&g, &ops);
    menu_state(&m, selPtr, sc, armies, tiles, overlay, cities);  /* 8065:0519 */
    w2c_gameMenuEnables(&m, &menus_ops);
    W2C_CALL(w2c_shortcutLooksOriginal)();                               /* 545c:00aa */
}
