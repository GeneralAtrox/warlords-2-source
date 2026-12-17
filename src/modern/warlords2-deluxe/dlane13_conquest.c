#include "dlane13_victory.h"

#include <stdio.h>
#include <string.h>

enum { CITY_NAME = 4, QUESTS_ON = 0x11e, QUEST = 0x1103, QUEST_SIZE = 12, ARMIES = 0x8880, ARMY_SIZE = 22,
       ARMY_SEGMENT = 0x2dc1, TEXT_SIZE = 80 };

/* openCityDialog (77f6:0000) runs as the original in DOS, its three drawing calls stubbed: an open panel of the same
   city only gets the view notice, a new one is drawn. The live function keeps the panel words and sends one event. */
static void production_panel(L13Victory *c)
{
    if (!c->kept) {
        W2D_CALL(w2d_l13_drawCityDialog)(1);
        W2D_CALL(w2d_l13_drawStrategicMap)();
    }
    W2D_CALL(w2d_l13_notifyView)();
}

static void ruins_message(L13Victory *c, int16_t city)
{
    snprintf((char *)c->text, TEXT_SIZE, (const char *)c->menu + 4,
             (const char *)c->state + L13_CITIES + L13_CITY_SIZE * city + CITY_NAME);
    W2D_CALL(w2d_l13_message)(c->text, 0, 0);
    memset(c->text, 0, TEXT_SIZE);
}

static void send_order(L13Victory *c, int16_t command, int16_t penalty)
{
    l13_wr16(c->work, 0, c->v.side);
    l13_wr16(c->work, 2, c->v.city);
    l13_wr16(c->work, 4, penalty);
    W2D_CALL(w2d_l13_sendData)(command, c->work, 6);
    memset(c->work, 0, 6);
    c->commanded = 1;
}

/* The live senders deliver their order at once; the original leaves that to the comm loopback inside 1def:01eb. Their
   receiver works on scratch cities here and its report events (after the command) go nowhere, as in lane 11. */
static void menu_event(void *context, W2DVictoryEvent kind, int16_t a, int16_t b)
{
    L13Victory *c = context;
    if (c->commanded && kind != W2D_VICTORY_COMMIT)
        return;
    switch (kind) {
    case W2D_VICTORY_CONTROL:
        if (!b)
            c->enabled |= (uint8_t)(1u << (a - 1));
        W2D_CALL(w2d_l13_setButton)(a, b);
        break;
    case W2D_VICTORY_DRAW_CONTROLS: W2D_CALL(w2d_l13_refreshControls)(); break;
    case W2D_VICTORY_BUTTON: W2D_CALL(w2d_l13_changeButton)(a, b); break;
    case W2D_VICTORY_DELAY: W2D_CALL(w2d_l13_wait)(a); break;
    case W2D_VICTORY_HELP: W2D_CALL(w2d_l13_help)(); break;
    case W2D_VICTORY_INPUT: W2D_CALL(w2d_l13_viewHelp)(a, c->event); break;
    case W2D_VICTORY_CLOSE: W2D_CALL(w2d_l13_closeDialog)(); break;
    case W2D_VICTORY_MAP_PANEL: W2D_CALL(w2d_l13_mapPanel)(a, a, b); break;
    case W2D_VICTORY_RAZE_MESSAGE: ruins_message(c, a); break;
    case W2D_VICTORY_NEWS: W2D_CALL(w2d_l13_news)(a, 0, b, 0, 0); break;
    case W2D_VICTORY_PRODUCTION_PANEL: production_panel(c); break;
    case W2D_VICTORY_COMMAND: send_order(c, a, b); break;
    case W2D_VICTORY_COMMIT:
        W2D_CALL(w2d_l13_sendData)(0x4a, NULL, 0);
        W2D_CALL(w2d_l13_commUpdateAll)();
        break;
    default: break;
    }
}

static W2DVictory *open_menu(L13Victory *c, const uint8_t *menu, uint8_t *state, const uint8_t *records,
                             const uint8_t *flags)
{
    W2DVictory *v = w2d_l13_victory(c, state, records, flags);
    c->menu = menu;
    v->city = l13_rd16(menu, 0);
    v->active = menu[2];
    v->event = menu_event;
    return v;
}

static void read_panel(L13Victory *c, uint8_t *panel, const uint8_t *windows)
{
    W2DProductionPanel *p = &c->v.panel;
    c->panel = panel;
    p->mode = l13_rd16(panel, 0);
    p->action = l13_rd16(panel, 2);
    p->city = l13_rd16(panel, 6);
    p->x = l13_rd16(panel, 8);
    p->y = l13_rd16(panel, 10);
    p->selected_slot = l13_rd16(panel, 12);
    p->open_windows = l13_rd16(windows, 0);
    c->kept = p->mode == 2 && p->city == c->v.city && p->open_windows > 0;
}

static void write_panel(const L13Victory *c)
{
    const W2DProductionPanel *p = &c->v.panel;
    l13_wr16(c->panel, 0, p->mode);
    l13_wr16(c->panel, 2, p->action);
    l13_wr16(c->panel, 6, p->city);
    l13_wr16(c->panel, 8, p->x);
    l13_wr16(c->panel, 10, p->y);
    l13_wr16(c->panel, 12, p->selected_slot);
}

/* Orders run on a copy of the cities without a map city, so the live receiver changes nothing the original has. */
static void isolate_orders(L13Victory *c, uint32_t *seed, uint8_t *work)
{
    memcpy(c->scratch, c->game.cities, sizeof c->scratch);
    c->game.cities = c->scratch;
    c->game.city_count = 0;
    c->v.seed = seed;
    c->work = work;
}

/* 2.2.4 9c78:0621. The original returns nothing. The live mask must name exactly the buttons it enabled: when it does
   not, the extra refresh here shows as a call the original does not make. */
void w2d_victoryLegalBlocks(const uint8_t *menu, uint8_t *state, const uint8_t *records)
{
    static L13Victory c;
    if (w2d_victoryLegal(open_menu(&c, menu, state, records, NULL)) != c.enabled)
        W2D_CALL(w2d_l13_refreshControls)();
}

/* 2.2.4 9c78:0353 */
void w2d_openOccupiedProductionBlocks(const uint8_t *menu, uint8_t *state, uint8_t *panel, const uint8_t *windows)
{
    static L13Victory c;
    W2DVictory *v = open_menu(&c, menu, state, NULL, NULL);
    read_panel(&c, panel, windows);
    w2d_openOccupiedProduction(v);
    write_panel(&c);
}

/* 2.2.4 9c78:031f */
void w2d_chooseOccupyBlocks(uint8_t *menu, uint8_t *state, uint8_t *panel, const uint8_t *windows)
{
    static L13Victory c;
    W2DVictory *v = open_menu(&c, menu, state, NULL, NULL);
    read_panel(&c, panel, windows);
    w2d_chooseOccupy(v);
    write_panel(&c);
    menu[2] = (uint8_t)v->active;
}

/* 2.2.4 9c78:0384 */
void w2d_choosePillageBlocks(uint8_t *menu, uint8_t *state, const uint8_t *flags, uint32_t *seed, uint8_t *work)
{
    static L13Victory c;
    W2DVictory *v = open_menu(&c, menu, state, NULL, flags);
    isolate_orders(&c, seed, work);
    w2d_choosePillage(v);
    menu[2] = (uint8_t)v->active;
}

/* 2.2.4 9c78:02ca */
void w2d_chooseSackBlocks(uint8_t *menu, uint8_t *state, const uint8_t *flags, uint32_t *seed, uint8_t *work)
{
    static L13Victory c;
    W2DVictory *v = open_menu(&c, menu, state, NULL, flags);
    isolate_orders(&c, seed, work);
    w2d_chooseSack(v);
    menu[2] = (uint8_t)v->active;
}

/* 2.2.4 9c78:0241 */
void w2d_chooseRazeBlocks(uint8_t *menu, uint8_t *state, const uint8_t *flags, uint32_t *seed, uint8_t *work,
                          uint8_t *text)
{
    static L13Victory c;
    W2DVictory *v = open_menu(&c, menu, state, NULL, flags);
    isolate_orders(&c, seed, work);
    c.text = text;
    w2d_chooseRaze(v);
    menu[2] = (uint8_t)v->active;
}

/* 2.2.4 9c78:0694: event is the far event record (type, value words), selected the far pointer to the selected army
   (ds:0x8048). The side's quest counts when quests are on, it has one and its hero's army is the selected one. */
int16_t w2d_victoryEventBlocks(const uint8_t *event, uint8_t *menu, uint8_t *state, const uint8_t *records,
                               const uint8_t *flags, uint8_t *panel, const uint8_t *windows,
                               const uint8_t *selected, uint32_t *seed, uint8_t *work, uint8_t *text)
{
    static L13Victory c;
    W2DVictory *v = open_menu(&c, menu, state, records, flags);
    const uint8_t *quest = state + QUEST + QUEST_SIZE * v->side;
    uint16_t hero = (uint16_t)(ARMIES + ARMY_SIZE * l13_rd16(quest, 4));
    read_panel(&c, panel, windows);
    isolate_orders(&c, seed, work);
    c.text = text;
    c.event = event;
    v->quest_hero = l13_rd16(state, QUESTS_ON) && l13_rd16(quest, 0) &&
                    (uint16_t)l13_rd16(selected, 0) == hero && l13_rd16(selected, 2) == ARMY_SEGMENT;
    v->quest_type = l13_rd16(quest, 2);
    v->quest_city = l13_rd16(quest, 6);
    int16_t handled = w2d_victoryEvent(v, l13_rd16(event, 0), l13_rd16(event, 2));
    write_panel(&c);
    menu[2] = (uint8_t)v->active;
    return handled;
}
