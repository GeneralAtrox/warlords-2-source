#include <string.h>

#include "lane8_b_calls.h"

/* The captured-city choice (63fa, WARLORD2.EXE 1.02). Its buttons: 0x11b Pillage, 0x11c Occupy, 0x11d Raze,
 * 0x11e Sack. A look of 1 shows a button, 2 greys it out. 17be:0001 (rebindEnterButton) lets Enter press its
 * second button where it pressed the first. */
enum { PILLAGE = 0x11b, OCCUPY = 0x11c, RAZE = 0x11d, SACK = 0x11e };
enum { CITY_BYTES = 0x41, CITY_NAME = 4, QUEST_BYTES = 12, LINE = 80, RECORD = 62 };
enum { CURRENT_SIDE = 0xf, QUEST_OCCUPY = 5, QUEST_SACK = 6 };

#define ARMIES_SEGMENT 0x1e1d
#define ARMIES_AT 0x8880
#define ARMY_BYTES 0x16
#define VALUE_FORMAT 0x31250a66u /* ds:0xa66 */

/* Whether the army the side's quest is for is the selected one (its far address at ds:0x5e5e). */
static int questHeroSelected(const uint8_t *quest, const uint8_t *selected)
{
    uint16_t at = (uint16_t)(l4_word(quest, 4) * ARMY_BYTES + ARMIES_AT);
    return (uint16_t)l4_word(selected, 2) == ARMIES_SEGMENT && (uint16_t)l4_word(selected, 0) == at;
}

/* The button Enter presses instead of Raze when the selected hero's quest is about this city: Occupy for an occupy quest on it,
 * Sack or else Pillage for a sack quest, when the city has anything to take. 0 for none. */
static int16_t questButton(int16_t city, const uint8_t *state, const uint8_t *quest, const uint8_t *selected)
{
    if (l4_word(state, 0xe) == 0 || l4_word(quest, 0) == 0 || !questHeroSelected(quest, selected))
        return 0;
    if (l4_word(quest, 2) == QUEST_OCCUPY && l4_word(quest, 6) == city)
        return OCCUPY;
    if (l4_word(quest, 2) != QUEST_SACK)
        return 0;
    if (W2C_CALL(w2c_l8bSackValue)(city))
        return SACK;
    if (W2C_CALL(w2c_l8bPillageValue)(city))
        return PILLAGE;
    return 0;
}

void w2c_openCityCaptureDialogBlock(uint32_t title, uint32_t name, int16_t side, int16_t city, uint8_t *capture,
                                    const uint8_t *layout, uint8_t *menu_locked, uint8_t *help_shown,
                                    const uint8_t *state, const uint8_t *quests, const uint8_t *selected,
                                    uint8_t *work)
{
    int16_t current = l4_word(state, 0);
    uint8_t *first = work, *second = work + LINE;
    l4_put(capture, 4, 1);
    l4_put(capture, 0, side == CURRENT_SIDE ? current : side);
    l4_put(capture, 2, city);
    W2C_CALL(w2c_l4FormatOneFar)(first, W2C_CALL(w2c_l4Text)(0x42, -1), title);
    W2C_CALL(w2c_l4FormatOneFar)(second, W2C_CALL(w2c_l4Text)(0x43, -1), name);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(7);
    W2C_CALL(w2c_l4Font)(1, 0xf, 0, 3);
    uint32_t heading = W2C_CALL(w2c_l4Text)(0x41, 0);
    W2C_CALL(w2c_l4TextCentred)(l4_word(layout, 0), l4_word(layout, 2), heading);
    W2C_CALL(w2c_l4Font)(2, 0xf, 0, 3);
    W2C_CALL(w2c_l4TextCentredOwn)(l4_word(layout, 4), l4_word(layout, 6), first);
    W2C_CALL(w2c_l4TextCentredOwn)(l4_word(layout, 8), l4_word(layout, 10), second);
    uint32_t question = W2C_CALL(w2c_l4Text)(0x41, 1);
    W2C_CALL(w2c_l4TextCentred)(l4_word(layout, 12), l4_word(layout, 14), question);
    uint32_t hint = W2C_CALL(w2c_l4Text)(0x41, 2);
    W2C_CALL(w2c_l4TextCentred)(l4_word(layout, 16), l4_word(layout, 18), hint);
    W2C_CALL(w2c_l4UseScreen)(0xb);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4BindKeys)(OCCUPY, RAZE);
    W2C_CALL(w2c_l4BindKeys)(PILLAGE, RAZE);
    W2C_CALL(w2c_l4BindKeys)(SACK, RAZE);
    int16_t button = questButton(city, state, quests + QUEST_BYTES * current, selected);
    if (button)
        W2C_CALL(w2c_l4BindKeys)(RAZE, button);
    W2C_CALL(w2c_l4SetLook)(RAZE, 1);
    W2C_CALL(w2c_l4SetLook)(PILLAGE, W2C_CALL(w2c_l8bPillageValue)(city) ? 1 : 2);
    W2C_CALL(w2c_l4SetLook)(SACK, W2C_CALL(w2c_l8bSackValue)(city) ? 1 : 2);
    W2C_CALL(w2c_l4SetLook)(OCCUPY, 1);
    W2C_CALL(w2c_l4MouseShow)();
    if (l4_word(state, 0x1e) != 0 && l4_word(help_shown, 0) == 0) {
        l4_put(help_shown, 0, 1);
        W2C_CALL(w2c_l4HelpPages)(W2C_CALL(w2c_l4FileText)(0x19, 0xa));
    }
    memset(work, 0, 2 * LINE);
}

void w2c_openCapturedCityProduction(const uint8_t *selected_city, const uint8_t *cities)
{
    const uint8_t *city = cities + (uint16_t)(l4_word(selected_city, 0) * CITY_BYTES);
    W2C_CALL(w2c_cityDialogShowBlocksab7)(2, l4_word(city, 0), l4_word(city, 2));
}

void w2c_occupyCapturedCity(uint8_t *capture_open, const uint8_t *selected_city, const uint8_t *cities)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RedrawGame)(0, 0, 1);
    l4_put(capture_open, 0, 0);
    if (W2C_CALL(w2c_l8bCheckQuest)(4, 0, 0, 0x4d, 0x3005) == 0)
        w2c_openCapturedCityProduction(selected_city, cities);
}

/* A unit row of the loot report: its picture (or an empty one for type -1) at the left. */
static void lootSprite(int16_t type, int16_t side, int16_t row)
{
    W2C_CALL(w2c_l4ArmySprite)(type, side, L4_SCREEN, 0xd0, (int16_t)(row * 0x1e + 0xfa), 0, 0, 0, 0, 1, 0, 0);
}

void w2c_showCityLootReport(int16_t kind, const uint8_t *selected_city, const uint8_t *cities, const uint8_t *loot,
                            const uint8_t *side, uint8_t *work)
{
    uint8_t *record = work, *line = work + RECORD;
    const uint8_t *city = cities + (uint16_t)(l4_word(selected_city, 0) * CITY_BYTES);
    W2C_CALL(w2c_l4DialogOpen)(0xc);
    W2C_CALL(w2c_l4Font)(1, 0xf, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(0x140, 0x40, W2C_CALL(w2c_l4Text)(0x44, kind));
    W2C_CALL(w2c_l4Font)(2, 0xf, 0, 3);
    W2C_CALL(w2c_l4FormatName)(line, W2C_CALL(w2c_l4Text)(0x45, kind), city + CITY_NAME);
    W2C_CALL(w2c_l4TextCentredOwn)(0x140, 0x73, line);
    W2C_CALL(w2c_l4FormatWord)(line, W2C_CALL(w2c_l4Text)(0x46, 0), l4_word(loot, 6));
    W2C_CALL(w2c_l4TextCentredOwn)(0x140, 0x87, line);
    int16_t taken = l4_word(loot, 10), left = l4_word(loot, 8);
    W2C_CALL(w2c_l4FormatWord)(line, W2C_CALL(w2c_l4Text)(0x47, taken != 1), taken);
    W2C_CALL(w2c_l4TextCentredOwn)(0x140, 0xa5, line);
    W2C_CALL(w2c_l4FormatWord)(line, W2C_CALL(w2c_l4Text)(0x48, left != 1), left);
    W2C_CALL(w2c_l4TextCentredOwn)(0x140, 0xb9, line);
    uint64_t rect = l4_rect(0xb8, 0xdc, 0x110, 0x82);
    W2C_CALL(w2c_l4Box)(&rect, 4, 2);
    rect = l4_rect(0xb9, 0xdd, 0x10e, 0x80);
    W2C_CALL(w2c_l4Box)(&rect, 2, 4);
    W2C_CALL(w2c_l4TextAt)(0xc0, 0xe6, W2C_CALL(w2c_l4Text)(0x44, 2));
    W2C_CALL(w2c_l4TextAt)(0x170, 0xe6, W2C_CALL(w2c_l4Text)(0x44, 3));
    int16_t row = 0;
    for (; row < taken; ++row) {
        int16_t type = l4_word(loot, 12 + 2 * row), y = (int16_t)(row * 0x1e + 0x100);
        lootSprite(type, l4_word(side, 0), row);
        W2C_CALL(w2c_l8bArmyTypeRecord)(type, record);
        W2C_CALL(w2c_l4TextAtOwn)(0xf8, y, record + 2);
        W2C_CALL(w2c_l4FormatWord)(line, VALUE_FORMAT, l4_word(loot, 2 * row));
        W2C_CALL(w2c_l4TextAtOwn)(0x170, y, line);
    }
    for (; row < 3; ++row)
        lootSprite(-1, l4_word(side, 0), row);
    W2C_CALL(w2c_l4WaitBoxOne)(0);
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4DialogClose)();
    memset(work, 0, RECORD + LINE);
}
