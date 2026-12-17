#include "dlane14_a.h"

enum { HERO = 28, GROUP_SIZE = 8, QUEST_ACTIVE = 0, QUEST_HERO = 4 };

/* The disband texts, as the original's table at ds:0xebf: an empty note, the hero note, then the four box lines. */
enum { NO_NOTE = 0, HERO_NOTE = 0x1, TITLE = 0x15, LINE1 = 0x1d, LINE2 = 0x2e, LINE3 = 0x43 };

static int16_t quest_word(const uint8_t *quest, uint32_t at)
{
    return (int16_t)(quest[at] | quest[at + 1] << 8);
}

/* A hero drops its items where it stands before it goes. */
static void drop_items(const W2DArmy *army)
{
    W2D_CALL(w2d_l14_aDropHeroItems)((const uint8_t *)army, army->position.x, army->position.y);
}

/* 2.2.4 76ab:09a6. W3 doActualDisband (War3/army.cpp:338): deletes the selected army, or every army of the selected
   group, then clears the selection and redraws. A disbanded group hero also ends its side's quest. */
void w2d_doActualDisband(W2DArmyOrders *orders, W2DArmy **previous, uint8_t *quest)
{
    W2DArmyMap *map = orders->map;
    if (!map->group_mode) {
        if (map->selected->type == HERO)
            drop_items(map->selected);
        W2D_CALL(w2d_l14_aDeleteArmy)((const uint8_t *)map->selected);
    } else {
        for (int i = 0; i < GROUP_SIZE; ++i) {
            W2DArmy *army = map->group[i];
            if (!army)
                continue;
            if (army->type == HERO) {
                drop_items(army);
                if (quest_word(quest, QUEST_ACTIVE) &&
                    army == &map->armies[quest_word(quest, QUEST_HERO)]) {
                    quest[QUEST_ACTIVE] = 0;
                    quest[QUEST_ACTIVE + 1] = 0;
                }
            }
            W2D_CALL(w2d_l14_aDeleteArmy)((const uint8_t *)army);
        }
    }
    map->selected = NULL;
    *previous = NULL;
    map->group_mode = 0;
    W2D_CALL(w2d_l14_aRebuildOccupancy)();
    W2D_CALL(w2d_l14_aRefreshCities)();
    W2D_CALL(w2d_l14_aClearRoute)();
    W2D_CALL(w2d_l14_aRedrawMap)();
    W2D_CALL(w2d_l14_aRefreshPanel)();
    W2D_CALL(w2d_l14_aNotifyView)();
}

/* 2.2.4 76ab:090a. W3 doDisband (War3/army.cpp:316): asks to disband the selection, saying whether it holds a hero.
   text is the table of disband texts above. */
void w2d_doDisband(W2DArmyOrders *orders, W2DArmy **previous, uint8_t *quest, const uint8_t *text)
{
    W2DArmyMap *map = orders->map;
    int heroes = 0;
    if (!map->selected)
        return;
    if (!map->group_mode) {
        if (map->selected->type == HERO)
            heroes = 1;
    } else {
        for (int16_t i = 0; i < orders->group_count; ++i) {
            if (map->group[i]->type == HERO)
                heroes = 1;
        }
    }
    if (W2D_CALL(w2d_l14_aConfirm)(text + TITLE, text + LINE1, text + LINE2, text + LINE3,
                                   text + (heroes ? HERO_NOTE : NO_NOTE)))
        w2d_doActualDisband(orders, previous, quest);
}
