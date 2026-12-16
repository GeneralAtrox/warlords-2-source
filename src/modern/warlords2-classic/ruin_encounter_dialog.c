#include "ruin_encounter_dialog.h"
#include "lane4_calls.h"
#include <string.h>

/* layout, from ds:0xc50 */
enum { LINE_AT = 0, PICTURE = 16, PICTURE_AT = 24, PICTURE_FRAME = 28, NEXT_LINE = 36 };
enum { ARMIES_AT = 0x8880, ARMY_BYTES = 22, ARMY_COUNT = 0x181, ITEM_WHERE = 22, ITEM_HOLDER = 23, WITH_ARMY = 3,
    PICKED = 0x3ce };
#define ARMIES_SEGMENT 0x1e1d0000u
#define SAGE_TITLE 0x31250c7cu  /* "A Sage!" */
#define SITE_TITLE 0x31250c90u  /* "Searching" */

void w2c_returnFromSiteDialog(const uint8_t *on_start, const uint8_t *playing)
{
    if (l4_word(on_start, 0)) W2C_CALL(w2c_l4OpenStart)(0);
    else if (l4_word(playing, 0)) W2C_CALL(w2c_l4RunGame)(0, 0);
    else W2C_CALL(w2c_l4OpenSetup)(0, 0, 0, 1);
}

void w2c_openRuinEncounterDialog(int16_t city, uint8_t *menu_locked, uint8_t *line_y, const uint8_t *offers,
    const uint8_t *hidden)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(2);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(0x1b0, 0x3e, SAGE_TITLE);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    for (int16_t i = 0; i < 5; ++i)
        W2C_CALL(w2c_l4TextCentred)(0x1b0, 0x78 + 20 * i, W2C_CALL(w2c_l4Text)(0x3f, i));
    l4_put(line_y, 0, 0xf0);
    W2C_CALL(w2c_l4UseScreen)(10);
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4Hide)(0x11a);
    W2C_CALL(w2c_l4SetLook)(0x117, l4_word(offers, 0) > 0 ? 1 : 2);
    W2C_CALL(w2c_l4SetLook)(0x118, 1);
    W2C_CALL(w2c_l4DisableArea)(15);
    W2C_CALL(w2c_l4SetLook)(0x119, l4_word(hidden, 0) ? 1 : 2);
    W2C_CALL(w2c_l4CityOwners)(0, 0, city);
    W2C_CALL(w2c_l4ShowMap)(0, 0);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_appendRuinDialogLine(uint32_t text, uint8_t *line_y)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(0x1b0, l4_word(line_y, 0), text);
    l4_put(line_y, 0, l4_word(line_y, 0) + 20);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_openSitePictureDialog(int16_t site, uint8_t *menu_locked, uint8_t *layout)
{
    const uint8_t *from = layout + PICTURE, *edge = layout + PICTURE_FRAME;
    uint64_t frame = l4_rect(l4_word(edge, 0), l4_word(edge, 2), l4_word(edge, 4), l4_word(edge, 6));
    (void)site;
    W2C_CALL(w2c_l4DialogOpen)(4);
    W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(l4_word(layout, LINE_AT), l4_word(layout, LINE_AT + 2), SITE_TITLE);
    W2C_CALL(w2c_l4Part)(0x23, l4_word(from, 0), l4_word(from, 2), l4_word(from, 4), l4_word(from, 6),
        l4_word(layout, PICTURE_AT), l4_word(layout, PICTURE_AT + 2));
    W2C_CALL(w2c_l4Pen)(0);
    W2C_CALL(w2c_l4Frame)(&frame);
    l4_put(layout, NEXT_LINE, 1);
    l4_put(menu_locked, 0, 1);
}

void w2c_drawSiteDialogLineSlot(uint32_t text, uint8_t *layout)
{
    int line = l4_word(layout, NEXT_LINE);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4TextAt)(l4_word(layout, LINE_AT + 4 * line), l4_word(layout, LINE_AT + 4 * line + 2), text);
    W2C_CALL(w2c_l4MouseShow)();
    l4_put(layout, NEXT_LINE, line + 1);
}

void w2c_bindSiteDialogButtons(int16_t two, uint8_t *menu_locked)
{
    l4_put(menu_locked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(13);
    if (two) {
        W2C_CALL(w2c_l4BindKeys)(0x124, 0x125);
        W2C_CALL(w2c_l4SetLook)(0x125, 1);
    } else {
        W2C_CALL(w2c_l4BindKeys)(0x125, 0x124);
        W2C_CALL(w2c_l4Hide)(0x125);
    }
    W2C_CALL(w2c_l4SetLook)(0x124, 1);
}

/* The group at a tile, led by the selected army if there is one; returns how many armies are there. */
static int16_t group_at(int16_t x, int16_t y, uint8_t *selected, uint8_t *work)
{
    l4_putLong(selected, 4, W2C_CALL(w2c_l4ArmiesAt)(x, y, work));
    if (l4_long(selected, 0)) l4_putLong(selected, 4, l4_long(selected, 0));
    int16_t count = l4_word(work, 0);
    l4_put(work, 0, 0);
    return count;
}

void w2c_finishRuinSearchAndReselect(uint8_t *selected, const uint8_t *picker, const uint8_t *armies, uint8_t *scenario,
    uint8_t *work)
{
    uint32_t hero = l4_long(selected, 0);
    const uint8_t *place = armies + ((hero & 0xffff) - ARMIES_AT);
    int16_t army = (int16_t)(l4_word(scenario, ARMY_COUNT) - 1);
    while (army >= 0 && ARMIES_SEGMENT + ARMIES_AT + (uint32_t)(ARMY_BYTES * army) != hero) --army;
    W2C_CALL(w2c_l4Inventory)(3, l4_word(place, 0), l4_word(place, 2), 0, 0);
    for (int i = 0; i < l4_word(picker, 0); ++i) {
        uint8_t *item = scenario + SCN_ITEMS + SCN_ITEM_BYTES * l4_word(picker, PICKED + 2 * i);
        l4_put(item, ITEM_HOLDER, army);
        item[ITEM_WHERE] = WITH_ARMY;
    }
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4SortGroup)(group_at(l4_word(place, 0), l4_word(place, 2), selected, work), 0);
    W2C_CALL(w2c_l4SelectGroup)(l4_long(selected, 4));
    W2C_CALL(w2c_l4RedrawGame)(1, 0, 1);
    W2C_CALL(w2c_l4CheckQuest)(3, 0, 0, 0, 0);
}

void w2c_closeSiteDialogAndSelectTile(uint8_t *selected, const uint8_t *at, uint8_t *work)
{
    W2C_CALL(w2c_l4DialogClose)();
    int16_t count = group_at(l4_word(at, 2), l4_word(at, 0), selected, work);
    if (count > 0) {
        W2C_CALL(w2c_l4SortGroup)(count, 0);
        W2C_CALL(w2c_l4SelectGroup)(l4_long(selected, 4));
    }
    W2C_CALL(w2c_l4RedrawGame)(1, 0, 1);
}
