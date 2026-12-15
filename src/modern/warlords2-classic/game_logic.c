#include "game_logic.h"

static const int16_t order_buttons[] = {0xad, 0xae, 0xaf, 0xb0, 0xba, 0xbc, 0xbb, 0xb1, 0xb2, 0xf0, 0xf1};
static const int16_t last_buttons[] = {0xb7, 0xb3, 0xb4, 0xb5, 0xb6};

void w2c_gameButtonsOff(const W2cButtonOps *ops)
{
    for (unsigned i = 0; i < sizeof(order_buttons) / sizeof(*order_buttons); ++i)
        ops->look(ops->context, order_buttons[i], 2);
    for (int id = 0x140; id <= 0x147; ++id) ops->look(ops->context, id, 2);
    for (unsigned i = 0; i < sizeof(last_buttons) / sizeof(*last_buttons); ++i)
        ops->look(ops->context, last_buttons[i], 2);
}

void w2c_gameButtonLooks(const W2cGameButtons *b, const W2cButtonOps *ops)
{
    void *c = ops->context;
    int sel = b->selected;
    ops->look(c, 0xad, sel && b->moves_total > b->moves_shown ? 1 : 2);
    ops->look(c, 0xae, b->army_in_reach ? 1 : 2);
    ops->look(c, 0xaf, b->army_in_reach && sel ? 1 : 2);
    ops->look(c, 0xb0, sel ? 1 : 2);
    ops->look(c, 0xba, sel ? 1 : 2);
    ops->look(c, 0xbc, 1);
    ops->look(c, 0xbb, sel && b->destination_set ? 1 : 2);
    if (sel) {
        ops->look(c, 0xb1, 1);
        ops->look(c, 0xb2, 1);
        if (b->all_selected) {
            ops->hide(c, 0xf0);
            ops->look(c, 0xf1, 1);
        } else {
            ops->look(c, 0xf0, 1);
            ops->hide(c, 0xf1);
        }
    } else {
        ops->look(c, 0xb1, 2);
        ops->look(c, 0xb2, 2);
        ops->look(c, 0xf0, 2);
        ops->look(c, 0xf1, 2);
    }
    for (int id = 0x140; id <= 0x147; ++id) ops->look(c, id, 1);
    for (int i = 0; i < 8; ++i) {
        if (i < b->stack_count) {
            ops->look(c, 0xe0 + i, 1);
            ops->look(c, 0xe8 + i, 1);
        } else {
            ops->hide(c, 0xe0 + i);
            ops->hide(c, 0xe8 + i);
        }
    }
    if (!b->diplomacy) {
        ops->look(c, 0xb7, 2);
        ops->hide(c, 0xb8);
        ops->hide(c, 0xb9);
    } else if (!(b->stance & 0x10)) {
        ops->hide(c, 0xb8);
        ops->hide(c, 0xb9);
        ops->redraw(c, 0xb7, 1);
    } else if (!(b->stance & 0x20)) {
        ops->hide(c, 0xb7);
        ops->hide(c, 0xb9);
        ops->redraw(c, 0xb8, 1);
    } else {
        ops->hide(c, 0xb7);
        ops->hide(c, 0xb8);
        ops->redraw(c, 0xb9, 1);
    }
}

void w2c_gameMenuEnables(const W2cGameMenus *m, const W2cMenuOps *ops)
{
    void *c = ops->context;
    for (int i = 0; i < 8; ++i) ops->menu(c, i, 1);
    if (!m->saved_games) ops->command(c, 502, 0);
    if (!m->saved_maps) ops->command(c, 504, 0);
    if (!m->random_map || m->started) ops->command(c, 503, 0);
    if (!m->selected) ops->command(c, 508, 0);
    if (!m->selected || m->terrain_class != 9) ops->command(c, 519, 0);
    if (!m->cities_owned) ops->command(c, 509, 0);
    if (!m->diplomacy) ops->command(c, 515, 0);
    if (!m->has_hero) {
        ops->command(c, 517, 0);
        ops->command(c, 520, 0);
    }
    if (!m->plant_flag) ops->command(c, 518, 0);
    if (!m->search) ops->command(c, 521, 0);
    if (m->cities_owned <= 0) {
        ops->command(c, 524, 0);
        ops->command(c, 526, 0);
        ops->command(c, 527, 0);
    }
    if (!m->selected) ops->command(c, 529, 0);
    if (m->turn == 1)
        for (int command = 530; command <= 533; ++command) ops->command(c, command, 0);
    if (m->turn_locked) ops->command(c, 535, 0);
}

int16_t w2c_stackAllSelected(int selected, int16_t count, const int16_t *included)
{
    if (!selected) return 0;
    if (count == 1) return 1;
    for (int16_t i = 0; i < count; ++i)
        if (!included[i]) return 0;
    return 1;
}

int16_t w2c_armyInReach(const W2cSelectedArmy *armies, int16_t count, uint8_t side, W2cPoint point)
{
    int16_t found = 0;
    for (int16_t k = count; k > 0;) {
        const W2cSelectedArmy *a = &armies[--k];
        if (a->owner != side || a->position.x < 0 || !(a->flags & 1) || (a->flags & 0x40)) continue;
        uint16_t dx = (uint16_t)(a->position.x - point.x), dy = (uint16_t)(a->position.y - point.y);
        if ((int16_t)dx < 0) dx = (uint16_t)(0 - dx);
        if ((int16_t)dy < 0) dy = (uint16_t)(0 - dy);
        int16_t distance = (int16_t)(dx + dy);
        if (distance == 0) distance = 9000;
        if (distance < 10000) found = 1;
    }
    return found;
}
