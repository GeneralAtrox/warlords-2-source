#include "dlane13_production.h"

#include <string.h>

enum { ARMY_LIMIT = 1000, ARMY_BYTES = 22, STRENGTH_BONUS = 0xf0 };

typedef struct {
    L13Victory world;
    W2DProduction p;
    W2DArmy armies[ARMY_LIMIT];
    uint8_t tiles[2 * W2D_MAP_WIDTH * W2D_MAP_HEIGHT];
    int16_t sent;
} Production;

/* An army record is the original's 22 bytes, so the blocks below hold W2DArmy records as they are. */
typedef char army_record_size[sizeof(W2DArmy) == ARMY_BYTES ? 1 : -1];

static void update_city(void *context, int16_t command, int16_t city)
{
    (void)context;
    if (command == 0x14)
        W2D_CALL(w2d_l13_updateCity)(city);
}

static void refresh_panel(void *context)
{
    (void)context;
    W2D_CALL(w2d_l13_drawCityDialog)(0);
    W2D_CALL(w2d_l13_drawStrategicMap)();
    W2D_CALL(w2d_l13_notifyView)();
}

static void start(Production *c)
{
    memset(c, 0, sizeof *c);
}

static W2DProduction *open_panel(Production *c, uint8_t *state, const uint8_t *panel)
{
    start(c);
    c->p.world = w2d_l13_victory(&c->world, state, NULL, NULL);
    c->p.world->panel.city = l13_rd16(panel, 0);
    c->p.world->panel.selected_slot = l13_rd16(panel, 6);
    c->p.context = c;
    c->p.send = update_city;
    c->p.refresh_panel = refresh_panel;
    return &c->p;
}

/* 2.2.4 9d28:0037 */
void w2d_chooseCityProductionBlocks(int16_t slot, uint8_t *state, uint8_t *panel)
{
    static Production c;
    W2DProduction *p = open_panel(&c, state, panel);
    w2d_chooseCityProduction(p, slot);
    l13_wr16(panel, 6, p->world->panel.selected_slot);
}

/* 2.2.4 9d28:008d */
void w2d_applyCityProductionBlocks(uint8_t *state, uint8_t *panel)
{
    static Production c;
    W2DProduction *p = open_panel(&c, state, panel);
    w2d_applyCityProduction(p);
    l13_wr16(panel, 6, p->world->panel.selected_slot);
}

/* 2.2.4 9d28:00ff */
void w2d_stopCityProductionBlocks(uint8_t *state, uint8_t *panel)
{
    static Production c;
    W2DProduction *p = open_panel(&c, state, panel);
    w2d_stopCityProduction(p);
    l13_wr16(panel, 6, p->world->panel.selected_slot);
}

static void add_army(void *context, int16_t command, int16_t index)
{
    Production *c = context;
    if (command == 0x11)
        c->sent = index;
}

/* 2.2.4 9eb8:0ce5. The original builds the record in its stack frame (scratch, bp-0x1e), keeping two flag fragments of
   what was there, sends it with sendAddArmyRecord (1762:16a1) and returns its address there, or null when no record is
   free. The receiver that files it in the army table runs inside the comm update; the live function files it at once,
   here in copies of the army table and tiles, from which the sent record is taken. */
uint32_t w2d_recruitCityArmyBlocks(int16_t city, int16_t x, int16_t y, int16_t destination, uint8_t *state,
                                   const uint8_t *armies, uint8_t *scratch, uint32_t scratch_far)
{
    static Production c;
    W2DPoint at = { x, y };
    start(&c);
    c.p.world = w2d_l13_victory(&c.world, state, NULL, NULL);
    c.world.map.armies = c.armies;
    c.world.map.tiles = c.tiles;
    memcpy(c.armies, armies, sizeof c.armies);
    memcpy(&c.p.scratch, scratch, ARMY_BYTES);
    c.p.capacity = ARMY_LIMIT;
    c.p.strength_bonus = l13_rd16(state, STRENGTH_BONUS + 2u * (uint32_t)c.p.world->side);
    c.p.context = &c;
    c.p.send = add_army;
    c.sent = -1;
    int16_t index = w2d_recruitCityArmy(&c.p, city, at, destination);
    if (index < 0)
        return (uint32_t)(index + 1); /* -1, no free record, is the original's null pointer. */
    memcpy(scratch, &c.armies[index], ARMY_BYTES);
    W2D_CALL(w2d_l13_addArmy)(scratch, c.sent);
    return scratch_far;
}
