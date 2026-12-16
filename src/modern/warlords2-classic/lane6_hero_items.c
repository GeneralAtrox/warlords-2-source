#include "lane6_hero_items.h"
#include "lane6_hd_local.h"

/* The hero dialog's item list (6c1b, WARLORD2.EXE 1.02). W3 0.10b: War3/Herolst.cpp. */

static const uint8_t *listed_item(const uint8_t *picker, const uint8_t *items, int16_t at)
{
    return items + L6_ITEM_BYTES * l6_word(picker, L6_PICK_LIST + 2 * at);
}

/* Carried items are drawn in colour 10, items of nobody in 5, items on the ground in 7. */
static void item_font(const uint8_t *item)
{
    int16_t colour = (int16_t)(item[L6_ITEM_PLACE] == 1 ? 10 : item[L6_ITEM_PLACE] == 0 ? 5 : 7);
    W2C_CALL(w2c_l6Font)(2, colour, 0, 3);
}

/* What the item does, as its kind's line says; other kinds leave the line as it was. */
static void describe_item(const uint8_t *item, uint8_t *work)
{
    int16_t amount = (int8_t)item[L6_ITEM_AMOUNT];
    switch (item[L6_ITEM_KIND]) {
    case 8: W2C_CALL(w2c_l6FormatText)(work, L6_DS(0xd7c)); break;
    case 2: W2C_CALL(w2c_l6FormatWord)(work, L6_DS(0xd83), amount); break;
    case 1: W2C_CALL(w2c_l6FormatWord)(work, L6_DS(0xd8b), amount); break;
    case 5: W2C_CALL(w2c_l6FormatText)(work, L6_DS(0xd93)); break;
    case 6: W2C_CALL(w2c_l6FormatText)(work, L6_DS(0xd97)); break;
    case 7: W2C_CALL(w2c_l6FormatWord)(work, L6_DS(0xd9c), amount); break;
    default: break;
    }
}

static void fill_area(int x, int y, int width, int height)
{
    uint64_t area = hd_rect(x, y, width, height);
    W2C_CALL(w2c_l6Fill)(&area);
}

static void draw_button(const uint8_t *icon, int16_t x, int16_t colour, int16_t text_x, uint16_t text)
{
    W2C_CALL(w2c_l6Part)(8, l6_word(icon, 0), l6_word(icon, 2), l6_word(icon, 4), l6_word(icon, 6), x, 0x137);
    W2C_CALL(w2c_l6Font)(2, colour, 0, 3);
    W2C_CALL(w2c_l6TextAt)(text_x, 0x139, L6_DS(text));
}

void w2c_drawHeroItemListRows(uint8_t *hero, const uint8_t *window, const uint8_t *picker, const uint8_t *items,
    const uint8_t *icons, uint8_t *work)
{
    int16_t at = l6_word(window, L6_WINDOW_AT);
    int16_t mode = listed_item(picker, items, at)[L6_ITEM_PLACE] != 3;
    l6_put(hero, L6_HERO_MODE, mode);
    W2C_CALL(w2c_l6Pen)(3);
    uint64_t area = hd_rect(0x16f, 0xec, 0xb8, 0x42);
    W2C_CALL(w2c_l6Fill)(&area);
    W2C_CALL(w2c_l6Box)(&area, 4, 2);
    area = hd_rect(0x171, 0x102, 0xb4, 0x15);
    W2C_CALL(w2c_l6Box)(&area, 2, 4);
    W2C_CALL(w2c_l6RestoreArea)(0x18, 0x97, 0xc8, 0x14);
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l6TextCentred)(0x1b0, 0xd3, W2C_CALL(w2c_l6Text)(0x83, (int16_t)(mode ? 7 : 8)));
    for (int16_t i = 0; i < 3; ++i) {
        int16_t row = l6_word(window, 2 * i);
        if (row < 0) continue;
        item_font(listed_item(picker, items, row));
        W2C_CALL(w2c_l6TextAtOwn)(0x178, (int16_t)(0xee + 22 * i), picker + L6_PICK_NAMES + L6_PICK_NAME_BYTES * row);
    }
    W2C_CALL(w2c_l6Pen)(3);
    fill_area(0x138, 0x104, 0x37, 0x14);
    if (at >= 0) {
        const uint8_t *item = listed_item(picker, items, at);
        describe_item(item, work);
        item_font(item);
        W2C_CALL(w2c_l6TextCentredOwn)(0x154, 0x104, work);
    }
    draw_button(icons + 8 * mode, 0x138, 7, 0x150, 0xda4);
    draw_button(icons + 8 * !mode, 0x190, 10, 0x1a8, 0xdac);
    memset(work, 0, HD_WORK_BYTES);
}

/* After a drop or a take: the list again, the ground items' count and the hero's strength. */
static void redraw_counts(uint16_t ground_format, uint16_t strength_format, int16_t index, const uint8_t *bonus,
    const uint8_t *armies, uint8_t *work)
{
    const uint8_t *army = armies + L6_ARMY_BYTES * index;
    uint32_t far = hd_army_far(index);
    W2C_CALL(w2c_l6MouseHide)();
    W2C_CALL(w2c_l6HeroItemRows)();
    W2C_CALL(w2c_l6Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l6RestoreArea)(0x58, 0x69, 0x40, 0x28);
    int16_t level = (int16_t)((int8_t)army[HD_ARMY_LEVEL] + W2C_CALL(w2c_l6HdCountGround)(far));
    if (level > 9) level = 9;
    int16_t strength = (int16_t)(l6_word(bonus, 2 * level) + W2C_CALL(w2c_l6HdCountCarried)(far));
    W2C_CALL(w2c_l6FormatWord)(work, L6_DS(ground_format), W2C_CALL(w2c_l6HdCountGround)(far));
    W2C_CALL(w2c_l6TextAtOwn)(0x188, 0xa5, work);
    W2C_CALL(w2c_l6FormatWord)(work, L6_DS(strength_format), strength);
    W2C_CALL(w2c_l6TextAtOwn)(0x188, 0xb9, work);
    W2C_CALL(w2c_l6HeroLooks)();
    W2C_CALL(w2c_l6MouseShow)();
    memset(work, 0, HD_WORK_BYTES);
}

void w2c_dropSelectedHeroItem(const uint8_t *hero, const uint8_t *window, const uint8_t *heroes, const uint8_t *picker,
    const uint8_t *bonus, const uint8_t *armies, uint8_t *work)
{
    int16_t index = hd_shown_army(hero, heroes);
    int16_t item = l6_word(picker, L6_PICK_LIST + 2 * l6_word(window, L6_WINDOW_AT));
    W2C_CALL(w2c_l6HdDropItem)(hd_army_far(index), item);
    redraw_counts(0xdb3, 0xdb7, index, bonus, armies, work);
}

void w2c_takeSelectedGroundItem(const uint8_t *hero, const uint8_t *window, const uint8_t *heroes, const uint8_t *picker,
    const uint8_t *bonus, const uint8_t *armies, uint8_t *work)
{
    int16_t index = hd_shown_army(hero, heroes);
    int16_t item = l6_word(picker, L6_PICK_LIST + 2 * l6_word(window, L6_WINDOW_AT));
    W2C_CALL(w2c_l6HdTakeItem)(hd_army_far(index), item);
    redraw_counts(0xdbb, 0xdbf, index, bonus, armies, work);
}
