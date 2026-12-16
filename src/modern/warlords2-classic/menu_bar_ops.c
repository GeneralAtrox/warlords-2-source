#include "menu_bar_ops.h"
#include "lane4_calls.h"
#include <string.h>

#define MAIN_BAR 0x31251cacu /* ds:0x1cac */
enum { ITEM_MARKS = 0x3125, STATE_AT = 0x6f2c, ALL_ITEMS = 0xffffff, NOWHERE = 10000, ITEM_TOPS = 31 };
enum { RULE = '%', KEY_NAME = '&', TICK_WIDTH = 12, GAP = 5, LINE_GAP = 2, GREY = 2 };

static uint32_t bit(int item)
{
    return (uint32_t)1 << (item & 31);
}

/* One item's bit as the 16-bit code makes it: nothing above item 15, and item 15 takes the upper half along. */
static uint32_t short_bit(int item)
{
    return (uint32_t)(int32_t)(int16_t)bit(item);
}

/* The menu with this number, looking from the last, or 0. */
static uint8_t *find_menu(const uint8_t *bar, uint8_t *menus, int16_t menu)
{
    for (int i = l4_word(bar, BAR_MENUS) - 1; i >= 0; i--)
        if (l4_word(menus, i * MENU_BYTES + MENU_ID) == menu)
            return menus + i * MENU_BYTES;
    return 0;
}

/* The first letter of an item's text in the menus' segment; 0 past the last item. */
static int first_letter(const uint8_t *segment, const uint8_t *items, int item)
{
    return l4_long(items, item * 4) ? segment[(uint16_t)l4_word(items, item * 4)] : 0;
}

void w2c_resetMenuBarState(int32_t place, uint8_t *bar, const uint8_t *menus, uint8_t *current, uint8_t *state)
{
    l4_put(bar, 12, STATE_AT);
    l4_put(bar, 14, ITEM_MARKS);
    l4_put(state, STATE_LIT, MENU_NONE);
    l4_put(state, STATE_LIT_TITLE, MENU_NONE);
    l4_put(state, STATE_MENU, 0);
    l4_put(state, STATE_ITEM, 1);
    l4_put(state, STATE_FIRST_ID, l4_word(menus, MENU_ID));
    l4_put(state, STATE_READY, 1);
    l4_putLong(current, 0, (uint32_t)place);
}

void w2c_menuTrackMouseHover(uint8_t *state)
{
    const int16_t title = W2C_CALL(w2c_l4MenuTitleAt)();
    if (title != MENU_NONE && title != l4_word(state, STATE_MENU))
        W2C_CALL(w2c_l4MenuSwitch)(title);
    l4_put(state, STATE_ITEM, W2C_CALL(w2c_l4MenuItemAt)(l4_word(state, STATE_MENU)));
    W2C_CALL(w2c_l4MenuLightItem)(l4_word(state, STATE_MENU), l4_word(state, STATE_ITEM));
}

int16_t w2c_menuSelectedEnabledItem(int16_t menu, const uint8_t *menus, const uint8_t *item)
{
    const int16_t lit = l4_word(item, 0);
    if (lit == MENU_NONE || l4_long(menus, menu * MENU_BYTES + MENU_ENABLED) & bit(lit))
        return lit;
    return W2C_CALL(w2c_l4MenuFirstItem)(menu);
}

void w2c_menuSetItemCheckedByIndex(int16_t menu, int16_t item, int16_t on, const uint8_t *tables, uint8_t *menus)
{
    uint8_t *row = find_menu(tables, menus, menu);
    if (!row)
        return;
    if (!item)
        l4_putLong(row, MENU_CHECKED, on ? 0xffff : 0);
    else
        l4_putLong(row, MENU_CHECKED, (l4_long(row, MENU_CHECKED) & (uint16_t)~bit(item)) | (on ? short_bit(item) : 0));
}

void w2c_menuSetCommandChecked(int16_t command, int16_t on, const uint8_t *tables, uint8_t *menus,
    const uint8_t *commands)
{
    for (int i = l4_word(tables, BAR_COMMANDS) - 1; i >= 0; i--) {
        const uint8_t *entry = commands + i * COMMAND_BYTES;
        uint8_t *row = menus + l4_word(entry, 2) * MENU_BYTES;
        const int item = l4_word(entry, 4);
        if (l4_word(entry, 0) == command)
            l4_putLong(row, MENU_CHECKED,
                (l4_long(row, MENU_CHECKED) & (uint16_t)~bit(item)) | (on ? short_bit(item) : 0));
    }
}

void w2c_menuSetItemEnabledByIndex(int16_t menu, int16_t item, int16_t on, const uint8_t *tables, uint8_t *menus)
{
    uint8_t *row = find_menu(tables, menus, menu);
    if (!row)
        return;
    if (!item)
        l4_putLong(row, MENU_ENABLED, on ? ALL_ITEMS : 0);
    else
        l4_putLong(row, MENU_ENABLED, (l4_long(row, MENU_ENABLED) & (bit(item) ^ ALL_ITEMS)) | (on ? bit(item) : 0));
}

int16_t w2c_isMenuCommandEnabled(int16_t command, const uint8_t *tables, const uint8_t *menus, const uint8_t *commands)
{
    for (int i = l4_word(tables, BAR_COMMANDS) - 1; i >= 0; i--) {
        const uint8_t *entry = commands + i * COMMAND_BYTES;
        if (l4_word(entry, 0) == command
            && l4_long(menus, l4_word(entry, 2) * MENU_BYTES + MENU_ENABLED) & short_bit(l4_word(entry, 4)))
            return 1;
    }
    return 0;
}

void w2c_initMenuBar(uint32_t place, int32_t colours, uint8_t *colour_routine, const uint8_t *tables, uint8_t *menus,
    uint8_t *state)
{
    l4_putLong(colour_routine, 0, (uint32_t)colours);
    W2C_CALL(w2c_l4MenuReset)(place);
    l4_put(state, STATE_LIT_TITLE, MENU_NONE);
    l4_put(state, STATE_LIT, MENU_NONE);
    W2C_CALL(w2c_l4MouseHide)();
    for (int i = 0; i < l4_word(tables, BAR_MENUS); i++)
        l4_put(menus, i * MENU_BYTES + MENU_SHOWN, 1);
    W2C_CALL(w2c_l4MenuLayout)();
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_layoutMenuDropdowns(const uint8_t *tables, uint8_t *menus, const uint8_t *segment)
{
    for (int i = 0; i < l4_word(tables, BAR_MENUS); i++) {
        uint8_t *row = menus + i * MENU_BYTES;
        const uint8_t *items = segment + (uint16_t)l4_word(row, 0);
        uint32_t mask = 0;
        int number = 1;
        for (int item = 0; l4_long(items, item * 4);) {
            if (first_letter(segment, items, item++) == RULE)
                continue;
            mask |= short_bit(number++);
            if (first_letter(segment, items, item) == KEY_NAME)
                item += 2;
        }
        l4_putLong(row, MENU_ENABLED, mask & (ALL_ITEMS - 1));
    }
}

/* Widens one of a menu's measures to at least width. */
static void widen(uint8_t *row, int measure, uint16_t width)
{
    if ((uint16_t)l4_word(row, measure) < width)
        l4_put(row, measure, width);
}

/* Measures the items and notes their tops; returns the height of the last one measured. */
static int16_t measure_items(uint8_t *row, const uint8_t *segment, uint8_t *item_tops, uint8_t *work)
{
    const uint8_t *items = segment + (uint16_t)l4_word(row, 0);
    uint8_t *width = work, *height = work + 2;
    int16_t high = 0, text_high = 0, keys = 0;
    int number = 1;
    for (int item = 0; l4_long(items, item * 4);) {
        if (first_letter(segment, items, item) == RULE) {
            high = 0;
            item++;
        } else {
            uint16_t x = l4_long(row, MENU_CHECKED) == (uint32_t)-3 ? 0 : TICK_WIDTH;
            l4_put(item_tops, number * 2,
                l4_long(row, MENU_ENABLED) & bit(number) ? l4_word(row, MENU_HEIGHT) - 1 : NOWHERE);
            number++;
            W2C_CALL(w2c_l4MenuTextSize)(l4_long(items, item++ * 4), width, height);
            x = (uint16_t)(x + l4_word(width, 0));
            high = text_high = l4_word(height, 0);
            if (first_letter(segment, items, item) == KEY_NAME) {
                widen(row, MENU_KEY_X, (uint16_t)(x + GAP));
                x = (uint16_t)l4_word(row, MENU_KEY_X);
                item++;
                W2C_CALL(w2c_l4MenuTextSize)(l4_long(items, item++ * 4), width, height);
                keys = keys > l4_word(width, 0) ? keys : l4_word(width, 0);
                x = (uint16_t)(x + keys);
                high = high > l4_word(height, 0) ? high : l4_word(height, 0);
            }
            widen(row, MENU_WIDTH, (uint16_t)(x + GAP));
        }
        l4_put(row, MENU_HEIGHT, l4_word(row, MENU_HEIGHT) + high + LINE_GAP);
    }
    l4_put(row, MENU_HEIGHT, l4_word(row, MENU_HEIGHT) + 1);
    memset(work, 0, 4);
    return text_high;
}

void w2c_menuOpenDropdown(int16_t menu, uint8_t *menus, const uint8_t *segment, uint8_t *open, uint8_t *item_tops,
    const uint8_t *tick, uint8_t *work)
{
    uint8_t *row = menus + menu * MENU_BYTES;
    const uint8_t *items = segment + (uint16_t)l4_word(row, 0);
    int number = 1, down = LINE_GAP;
    for (int i = 0; i < ITEM_TOPS; i++)
        l4_put(item_tops, i * 2, NOWHERE);
    W2C_CALL(w2c_l4MenuColours)(0);
    l4_put(open, 0, menu);
    l4_put(row, MENU_KEY_X, 0);
    l4_put(row, MENU_WIDTH, 0);
    l4_put(row, MENU_HEIGHT, LINE_GAP);
    const int16_t high = measure_items(row, segment, item_tops, work);
    if (!W2C_CALL(w2c_l4MenuDrawFrame)(menu))
        return;
    const int left = l4_word(row, MENU_LEFT), top = l4_word(row, MENU_TOP);
    for (int item = 0; l4_long(items, item * 4);) {
        int x = left + 3;
        if (first_letter(segment, items, item) == RULE) {
            W2C_CALL(w2c_l4MenuRule)(L4_SCREEN, (int16_t)(left + 1), (int16_t)(top + down - 1),
                (int16_t)(l4_word(row, MENU_WIDTH) - 2), 0);
            down += LINE_GAP;
            item++;
            continue;
        }
        W2C_CALL(w2c_l4MenuColours)((int16_t)(l4_long(row, MENU_ENABLED) & bit(number) ? 1 : GREY));
        if (l4_long(row, MENU_CHECKED)) {
            if (l4_long(row, MENU_CHECKED) & bit(number))
                W2C_CALL(w2c_l4MenuTextOwn)((int16_t)x, (int16_t)(top + down), tick);
            x += TICK_WIDTH;
        }
        number++;
        W2C_CALL(w2c_l4MenuText)((int16_t)x, (int16_t)(top + down), l4_long(items, item++ * 4));
        if (first_letter(segment, items, item) == KEY_NAME) {
            W2C_CALL(w2c_l4MenuText)((int16_t)(left + l4_word(row, MENU_KEY_X)), (int16_t)(top + down),
                l4_long(items, (item + 1) * 4));
            item += 2;
        }
        down += high + LINE_GAP;
    }
}

void w2c_noopMenuHook(void)
{
}

uint32_t w2c_mainMenuDescriptor(int16_t which)
{
    return which ? 0 : MAIN_BAR;
}

int16_t w2c_shortcutKeyForMenuCommand(int16_t command, const uint8_t *bar, const uint8_t *commands)
{
    for (int i = l4_word(bar, BAR_COMMANDS) - 1; i >= 0; i--)
        if (l4_word(commands, i * COMMAND_BYTES) == command)
            return l4_word(commands, i * COMMAND_BYTES + 6);
    return 0;
}

void w2c_setMenuItemText(int16_t command, int32_t text, const uint8_t *bar, const uint8_t *commands,
    const uint8_t *menus, uint8_t *segment)
{
    for (int i = l4_word(bar, BAR_COMMANDS) - 1; i >= 0; i--) {
        const uint8_t *entry = commands + i * COMMAND_BYTES;
        uint8_t *items = segment + (uint16_t)l4_word(menus, l4_word(entry, 2) * MENU_BYTES);
        int item = 0, left = l4_word(entry, 4);
        if (l4_word(entry, 0) != command)
            continue;
        for (int letter; (letter = first_letter(segment, items, item)) != 0;) {
            if (letter != RULE && !--left)
                break;
            item++;
            if (letter != RULE && first_letter(segment, items, item) == KEY_NAME)
                item += 2;
        }
        l4_putLong(items, item * 4, (uint32_t)text);
    }
}
