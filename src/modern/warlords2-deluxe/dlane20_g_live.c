#include "dlane20_g.h"

#include <string.h>

#include "tutorial.h"

/* Adapters over live C for segment ab5f: the group's quit (army.c w2d_finishLocalArmyOrder) and the tutorial pages
   after the next group is chosen (tutorial.c w2d_tutorialPage, w2d_tutorialArmyPosition). */

enum { CITY_COUNT = 0x157b, CITY_TABLE = 0x157d, CITY_RECORD = 65, CITY_OWNER = 21, MAX_CITIES = 100 };
enum { GAME_TUTORIAL = 0x12e, TUTORIAL_TEXT = 0x19, TUTORIAL_WINDOW = 6, MOVE_SEEN = 8 };

static W2DArmy *army_at(uint8_t *armies, uint32_t pointer)
{
    return pointer ? (W2DArmy *)(armies + ((uint16_t)pointer - L20G_ARMY_TABLE)) : NULL;
}

/* 2.2.4 ab5f:094a (W3 select.cpp:112 msgQuitGroup): live w2d_finishLocalArmyOrder marks the quit and clears the
   route length (ds:0x3335). The live function also forgets the selected army, which the original leaves to the next
   local command: ds:0x804c is not written back. The map then moves to the selected army when it must. */
int16_t w2d_finishLocalArmyOrderBlocks(const uint8_t *cells, uint8_t *armies, const uint8_t *mode, uint8_t *route)
{
    W2DArmyMap map;
    memset(&map, 0, sizeof map);
    map.armies = (W2DArmy *)armies;
    map.selected = army_at(armies, l20g_far(cells + L20G_SELECTED));
    for (int i = 0; i < L20G_GROUP_SIZE; ++i)
        map.group[i] = army_at(armies, l20g_far(cells + 4 * i));
    map.group_mode = *mode;
    map.route.length = l20g_rd16(route, 0);
    W2DArmy *selected = map.selected;
    w2d_finishLocalArmyOrder(&map);
    l20g_wr16(route, 0, map.route.length);
    if (!selected)
        return 0;
    if (W2D_CALL(w2d_l20_g_canCentre)(selected->position.x, selected->position.y))
        W2D_CALL(w2d_l20_g_centre)(selected->position.x, selected->position.y, 0);
    return 1;
}

/* The live tutorial page callback: string 0x19/page of the text file ds:0xb1 in tutorial window 6. */
static void show_page(void *context, int page)
{
    const int16_t *file = context;
    uint32_t text = W2D_CALL(w2d_l20_g_stringText)(*file, TUTORIAL_TEXT, (int16_t)page);
    W2D_CALL(w2d_l20_g_tutorialShow)(TUTORIAL_WINDOW, text);
}

/* The original's selection step (W3 select.cpp:65 msgNextGroup) when ds:0x783f is set: the next group
   (ab5f:043b) is selected or the selection dropped through comm, then the buttons and the view. */
static void select_next_group(void)
{
    W2D_CALL(w2d_l20_g_sendClearPath)();
    uint32_t army = W2D_CALL(w2d_l20_g_findNextGroup)();
    if (!army) {
        W2D_CALL(w2d_l20_g_deselect)();
        W2D_CALL(w2d_l20_g_blankInfo)();
    } else {
        W2D_CALL(w2d_l20_g_selectGroup)(army);
        W2D_CALL(w2d_l20_g_stackInfo)();
    }
    W2D_CALL(w2d_l20_g_legalButtons)();
    W2D_CALL(w2d_l20_g_notifyView)();
}

/* 2.2.4 ab5f:019f: after the selection step, the live tutorial pages for the selected army: movement, a city of
   another side next to it, a hero on a ruin. The city table and the tiles are the original's blocks. */
void w2d_tutorialArmyPositionBlocks(const uint8_t *display, const uint8_t *selected, uint8_t *tiles, uint8_t *game,
                                    const int16_t *file)
{
    static W2DSavedPlayer player;
    static W2DSavedCitySession session;
    static W2DCity cities[MAX_CITIES];
    int16_t handle = *file;
    if (*display)
        select_next_group();
    uint32_t pointer = l20g_far(selected);
    if (!pointer)
        return;
    memset(&player, 0, sizeof player);
    memset(&session, 0, sizeof session);
    int16_t count = l20g_rd16(game, CITY_COUNT);
    count = count < 0 ? 0 : count > MAX_CITIES ? MAX_CITIES : count;
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *record = game + CITY_TABLE + CITY_RECORD * i;
        cities[i].position.x = l20g_rd16(record, 0);
        cities[i].position.y = l20g_rd16(record, 2);
        cities[i].owner = (int8_t)record[CITY_OWNER];
    }
    player.state = game;
    player.tutorial_page = show_page;
    player.tutorial_context = &handle;
    session.player = &player;
    session.world.side = l20g_rd16(game, L20G_GAME_SIDE);
    session.game.cities = (W2DCityRecord *)(game + CITY_TABLE);
    session.game.city_count = count;
    session.game.movement_cities = cities;
    session.map.tiles = tiles;
    session.map.armies = (W2DArmy *)(tiles + L20G_ARMY_TABLE);
    session.map.selected = (W2DArmy *)(tiles + (uint16_t)pointer);
    w2d_tutorialPage(&session, W2D_TUTORIAL_MOVE, MOVE_SEEN);
    w2d_tutorialArmyPosition(&session);
}
