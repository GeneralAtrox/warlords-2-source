#include "lane8_a.h"
#include "lane8_a_calls.h"
#include "ui_button_ops.h"
#include <string.h>

enum { ARMY_X = 0, ARMY_Y = 2, ARMY_TYPE = 4, HERO = 0x1c, ARMY_BYTES = 22, MAP_ROW = 0xe0, LIST_ARMIES = 8 };
enum { STATE_BUSY = 0, STATE_MOVED = 6, CLICK_BEFORE = 0, CLICK_NOW = 4 };
/* scenario is 3c04:0x110 on: the side, the tutorial switch, the tips already shown, the view's corner. */
enum { SCN_SIDE_AT = 0, SCN_TUTORIAL = 0x1e, SCN_TIPS = 0x24, SCN_VIEW_Y = 0x65, SCN_VIEW_X = 0x67 };
enum { TIP_SELECTED = 8, TIP_ENEMY_CITY = 0x10, TIP_HERO_ON_RUIN = 0x80, TIPS = 0x19, CITY_BYTES = 0x41 };
enum { TILE_LEFT = 16, TILE_TOP = 30, TILE_SIZE = 40, RUIN_CLASS = 0xb, NEIGHBOURS = 8 };
enum { QUEST_BYTES = 12, QUEST_GIVEN = 0, QUEST_HERO = 4, DISBAND_TEXT_BYTES = 0x32 };

#define ARMIES_SEGMENT 0x1e1d0000u  /* 2e1d, where the army records start at 0x8880 */
#define ARMIES_AT 0x8880u
#define NO_HEROES_TEXT L8A_DS(0x2be4) /* "" */
#define HEROES_TEXT L8A_DS(0x2be5)  /* "It contains heroes" */
#define DISBAND_TITLE L8A_DS(0x2bf8)
#define DISBAND_FIRST L8A_DS(0x2c00)
#define DISBAND_SECOND L8A_DS(0x2c11)
#define DISBAND_THIRD L8A_DS(0x2c26)
#define CALL_DISBAND_YES 0x0b62076au /* 1b62:076a */
#define CALL_DISBAND_NO 0x0b62075au  /* 1b62:075a */

/* An army of the 2e1d:0x8880 table by its far address. */
static uint8_t *army_at(uint8_t *armies, uint32_t far)
{
    return armies + (uint16_t)((uint16_t)far - ARMIES_AT);
}

static int on_class(const uint8_t *army, const uint8_t *tiles, const uint8_t *classes, int class)
{
    return classes[tiles[(uint16_t)(l4_word(army, ARMY_Y) * MAP_ROW + 2 * l4_word(army, ARMY_X))]] == class;
}

static void show_tip(uint8_t *tips, int bit, int16_t page)
{
    *tips |= (uint8_t)bit;
    W2C_CALL(w2c_l4HelpPages)(W2C_CALL(w2c_l4FileText)(TIPS, page));
}

/* The tutorial's tips for a stack just selected: once each, selecting, an enemy city next to it, a hero on a
 * ruin. */
static void tutorial_tips(uint8_t *scenario, const uint8_t *army, const uint8_t *deltas, const uint8_t *owners,
    const uint8_t *tiles, const uint8_t *classes)
{
    uint8_t *tips = scenario + SCN_TIPS;
    if (!(*tips & TIP_SELECTED))
        show_tip(tips, TIP_SELECTED, 3);
    if (!(*tips & TIP_ENEMY_CITY))
        for (int i = 0; i < NEIGHBOURS; ++i) {
            const int16_t x = (int16_t)(l4_word(army, ARMY_X) + l4_word(deltas, 2 * i));
            const int16_t y = (int16_t)(l4_word(army, ARMY_Y) + l4_word(deltas, 2 * (NEIGHBOURS + i)));
            const int16_t city = W2C_CALL(w2c_cityAtTileBlocks)(x, y);
            if (city >= 0 && (int8_t)owners[city * CITY_BYTES] != l4_word(scenario, SCN_SIDE_AT)) {
                show_tip(tips, TIP_ENEMY_CITY, 4);
                break;
            }
        }
    if (!(*tips & TIP_HERO_ON_RUIN) && on_class(army, tiles, classes, RUIN_CLASS) && army[ARMY_TYPE] == HERO)
        show_tip(tips, TIP_HERO_ON_RUIN, 5);
}

void w2c_handleTacticalMapClick(uint8_t **group, uint8_t **first, uint8_t *clicks, uint8_t *state,
    uint8_t *scenario, const uint8_t *deltas, const uint8_t *owners, const uint8_t *tiles, const uint8_t *classes)
{
    l4_put(state, STATE_MOVED, 0);
    l4_putLong(clicks, CLICK_BEFORE, l4_long(clicks, CLICK_NOW));
    if (!W2C_CALL(w2c_l8aNearMidnight)())
        W2C_CALL(w2c_l8aBiosTimeOfDay)(0, clicks + CLICK_NOW);
    uint32_t mouse = 0;
    W2C_CALL(w2c_mousePositionBlocksaa2)(&mouse);
    const int16_t x = (int16_t)(l4_word(scenario, SCN_VIEW_X) + (int16_t)((uint16_t)mouse - TILE_LEFT) / TILE_SIZE);
    const int16_t y = (int16_t)(l4_word(scenario, SCN_VIEW_Y) +
        (int16_t)((uint16_t)(mouse >> 16) - TILE_TOP) / TILE_SIZE);
    const int same = *group != NULL && l4_word(*group, ARMY_X) == x && l4_word(*group, ARMY_Y) == y;
    if (same && w2c_isDoubleClickInterval((int32_t)l4_long(clicks, CLICK_BEFORE), (int32_t)l4_long(clicks, CLICK_NOW))
        && !l4_word(state, STATE_BUSY)) {
        W2C_CALL(w2c_l8aJoinTileGroups)();
    } else {
        int16_t count = 0;
        W2C_CALL(w2c_armiesAtTileBlocksab4)(x, y, &count);
        W2C_CALL(w2c_l4SortGroup)(count, 0);
        *group = *first;
        W2C_CALL(w2c_selectArmyGroupBlocks)(*group);
        W2C_CALL(w2c_drawGroupPanelBlocksab7)();
        W2C_CALL(w2c_refreshCommandButtonsBlocksab7)();
        if (l4_word(scenario, SCN_TUTORIAL))
            tutorial_tips(scenario, *group, deltas, owners, tiles, classes);
    }
    l4_put(state, STATE_BUSY, 1);
}

void w2c_confirmDisbandSelectedStack(uint8_t **group, const uint8_t *panel, const uint8_t *count,
    const uint8_t *list, const uint8_t *armies, uint8_t *work)
{
    if (*group == NULL)
        return;
    int heroes = 0;
    if (!l4_word(panel, 0))
        heroes = (*group)[ARMY_TYPE] == HERO;
    else
        for (int16_t i = 0; i < l4_word(count, 0); ++i)
            if (army_at((uint8_t *)armies, l4_long(list, 4 * i))[ARMY_TYPE] == HERO)
                heroes = 1;
    W2C_CALL(w2c_l4StrCopy)(work, NO_HEROES_TEXT);
    if (heroes)
        W2C_CALL(w2c_l4StrCopy)(work, HEROES_TEXT);
    W2C_CALL(w2c_l8aMessageBoxLine4)(DISBAND_TITLE, DISBAND_FIRST, DISBAND_SECOND, DISBAND_THIRD, work,
        CALL_DISBAND_YES, CALL_DISBAND_NO);
    memset(work, 0, DISBAND_TEXT_BYTES);
}

void w2c_cancelDisbandSelectedStack(void)
{
    W2C_CALL(w2c_l4RunGame)(0, 0);
}

static void drop_hero_items(uint8_t *army)
{
    W2C_CALL(w2c_dropDeadHeroItemsBlocksab3c)(army, l4_word(army, ARMY_X), l4_word(army, ARMY_Y));
}

void w2c_executeDisbandSelectedStack(uint8_t **group, uint8_t *selected, uint8_t *panel, const uint8_t *list,
    uint8_t *armies, const uint8_t *side, uint8_t *quests)
{
    if (!l4_word(panel, 0)) {
        if ((*group)[ARMY_TYPE] == HERO)
            drop_hero_items(*group);
        W2C_CALL(w2c_releaseArmyBlocksab4)(*group);
    } else {
        for (int i = 0; i < LIST_ARMIES; ++i) {
            const uint32_t far = l4_long(list, 4 * i);
            if (!far)
                continue;
            uint8_t *army = army_at(armies, far);
            if (army[ARMY_TYPE] == HERO) {
                drop_hero_items(army);
                uint8_t *quest = quests + QUEST_BYTES * l4_word(side, 0);
                const uint32_t hero = ARMIES_SEGMENT | (uint16_t)(ARMIES_AT + ARMY_BYTES * l4_word(quest, QUEST_HERO));
                if (l4_word(quest, QUEST_GIVEN) && far == hero)
                    l4_put(quest, QUEST_GIVEN, 0);
            }
            W2C_CALL(w2c_releaseArmyBlocksab4)(army);
        }
    }
    *group = NULL;
    l4_putLong(selected, 0, 0);
    l4_put(panel, 0, 0);
    W2C_CALL(w2c_l4RefreshOwners)();
    W2C_CALL(w2c_l4ComputeUpkeep)();
    W2C_CALL(w2c_l4ClearBeacon)();
    W2C_CALL(w2c_l4RunGame)(0, 0);
}

void w2c_deselectCurrentStack(int16_t redraw, int16_t beacon, uint8_t *group, const uint8_t *side,
    const uint8_t *computer)
{
    if (!l4_long(group, 0))
        return;
    l4_putLong(group, 0, 0);
    if (beacon)
        W2C_CALL(w2c_l4ClearBeacon)();
    if (redraw)
        W2C_CALL(w2c_l4DrawTactical)();
    if (!l4_word(computer, 2 * l4_word(side, 0))) {
        W2C_CALL(w2c_drawGroupPanelBlocksab7)();
        W2C_CALL(w2c_refreshCommandButtonsBlocksab7)();
    }
}
