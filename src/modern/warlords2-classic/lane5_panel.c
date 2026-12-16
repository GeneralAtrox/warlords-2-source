#include "lane5_calls.h"
#include <string.h>

static void army_popup(const uint8_t *a, int16_t x, int16_t y)
{
    W2C_CALL(w2c_l5LivePopup)((int8_t)a[4], (int8_t)a[6], (int8_t)a[8], (int8_t)a[11],
                              (int8_t)a[7], (int8_t)a[10], x, y);
}

static int16_t side_value(const uint8_t *stats, const uint8_t *gold, int side, int line)
{
    if (line == 1) return l4_word(gold, 20 * side);
    int offset = line == 0 ? 32 : line == 2 ? 0 : 16;
    return l4_word(stats, offset + 2 * side);
}

/* 89e0:1747 */
void w2c_inspectStackDialogSlotPopup(int16_t slot, int16_t x, int16_t y, const uint8_t *busy,
    const uint8_t *count, const uint8_t *slots, const uint8_t *armies)
{
    if (l4_word(busy, 0)) return;
    if (slot < l4_word(count, 0)) {
        army_popup(slot_army(armies, slots, slot), x, y);
    } else {
        W2C_CALL(w2c_l5Popup)(x, y, 0);
        W2C_CALL(w2c_l5PopupLines)(0x31253222u, 0x3125322eu);
    }
}

/* 89e0:0ad9 */
void w2c_handleStackPanelClick(int16_t x, int16_t y, int16_t line, uint8_t *busy, const uint8_t *info,
    const uint8_t *count, const uint8_t *slots, const uint8_t *armies, const uint8_t *side,
    const uint8_t *stats, const uint8_t *gold, uint8_t *text)
{
    static const uint32_t format[] = {0x3125318du, 0x312531b2u, 0x312531d2u, 0x312531f0u};
    static const uint32_t title[] = {0x312531a1u, 0x312531c4u, 0x312531e4u, 0x31253201u};
    if (l4_word(busy, 0)) return;
    if (!l4_word(info, 0)) {
        int index = (x - 16) / 40;
        if (x < 336 && index < l4_word(count, 0)) {
            army_popup(slot_army(armies, slots, index), x, y);
        } else {
            W2C_CALL(w2c_l5Popup)(x, y, 0);
            if (x < 336)
                W2C_CALL(w2c_l5PopupLines)(0x31253142u, 0x3125314eu);
            else
                W2C_CALL(w2c_l5PopupLines)(0x31253169u, 0x31253177u);
        }
    } else {
        W2C_CALL(w2c_l5Popup)(x, y, 0);
        if ((uint16_t)line < 4) {
            W2C_CALL(w2c_l4FormatWord)(text, format[line], side_value(stats, gold, l4_word(side, 0), line));
            W2C_CALL(w2c_l5PopupOwn)(title[line], text);
            memset(text, 0, 50);
        }
    }
    l4_put(busy, 0, 1);
}

/* Screen layout is the contiguous table starting at DS:2cd6. */
static int16_t coord(const uint8_t *layout, int offset)
{
    return l4_word(layout, offset - 0x2cd6);
}

static void tile_at(const uint8_t *layout, int source, int16_t x, int16_t y)
{
    W2C_CALL(w2c_l4Part)(8, coord(layout, source), coord(layout, source + 2),
                         coord(layout, source + 4), coord(layout, source + 6), x, y);
}

static void tile(const uint8_t *layout, int source, int dest)
{
    tile_at(layout, source, coord(layout, dest), coord(layout, dest + 2));
}

static void fill_at(int16_t x, int16_t y, int16_t width, int16_t height)
{
    uint64_t rect = l4_rect(x, y, width, height);
    W2C_CALL(w2c_l4Fill)(&rect);
}

/* 89e0:05a3 */
void w2c_drawSideEconomyPanel(const uint8_t *side, const uint8_t *stats, const uint8_t *gold,
    uint8_t *info, const uint8_t *layout, uint8_t *text)
{
    static const uint32_t formats[] = {0x31253128u, 0x3125312bu, 0x31253130u, 0x31253135u};
    l4_put(info, 0, 1);
    W2C_CALL(w2c_l5ArmyPanel)();
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    for (int i = 0; i < 4; ++i) {
        tile(layout, 0x3072 + 8 * i, 0x3092 + 4 * i);
        W2C_CALL(w2c_l4FormatWord)(text, formats[i], side_value(stats, gold, l4_word(side, 0), i));
        W2C_CALL(w2c_l4TextAtOwn)(coord(layout, 0x30a2 + 4 * i), coord(layout, 0x30a4 + 4 * i), text);
    }
    memset(text, 0, 50);
}

/* 89e0:070d */
void w2c_formatSelectedStackSummary(const uint8_t *count, const uint8_t *slots, const uint8_t *armies,
    const uint8_t *selected, const uint8_t *traits, const uint8_t *layout, const uint8_t *info,
    const uint8_t *leader, const uint8_t *moves, uint8_t *text)
{
    if (l4_word(info, 0)) return;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    int16_t n = l4_word(count, 0);
    W2C_CALL(w2c_l5MinMoves)(0x31256862u, 0x31256842u, n);
    if (l4_long(leader, 0))
        W2C_CALL(w2c_l4FormatWord)(text, 0x3125313du, l4_word(moves, 0));
    else
        W2C_CALL(w2c_l4StrCopy)(text, 0x3125313au);
    tile(layout, 0x3026, 0x3036);
    tile(layout, 0x302e, 0x303a);
    for (int i = 0; text[i]; ++i) tile(layout, 0x2cd6 + 8 * text[i], 0x303e + 4 * i);
    int ship = 1, first = 0, second = 0;
    for (int i = 0; i < n; ++i) {
        if (!l4_word(selected, 2 * i)) continue;
        const uint8_t *army = slot_army(armies, slots, i);
        if (traits[6 * army[4] + 1]) first = 1;
        if (traits[6 * army[4] + 2]) second = 1;
        if (!(l4_word(army, 12) & 0x1000)) ship = 0;
    }
    int glyph = 0;
    if (W2C_CALL(w2c_l5CanFly)(0x31256862u, 0x31256842u, n)) glyph = 0x3046;
    else if (ship) glyph = 0x3066;
    else if (first || second) glyph = 0x3046 + 8 * (2 * first + second);
    if (glyph) tile(layout, glyph, 0x306e);
    else {
        W2C_CALL(w2c_l4Pen)(3);
        fill_at(coord(layout, 0x306e), coord(layout, 0x3070), coord(layout, 0x304a), coord(layout, 0x304c));
    }
    W2C_CALL(w2c_l4MouseShow)();
    memset(text, 0, 10);
}

/* 89e0:0356 */
void w2c_drawStackInfoPanel(const uint8_t *count, const uint8_t *slots, const uint8_t *armies,
    const uint8_t *selected, const uint8_t *border, const uint8_t *group, const uint8_t *layout,
    const uint8_t *side, const uint8_t *leader, uint8_t *info, const uint8_t *multiple, uint8_t *size,
    uint8_t *first)
{
    if (!l4_long(leader, 0)) {
        W2C_CALL(w2c_l5SideInfo)();
        return;
    }
    int16_t found;
    const uint8_t *a = slot_army(armies, leader, 0);
    W2C_CALL(w2c_l5FindArmies)(l4_word(a, 0), l4_word(a, 2), &found);
    W2C_CALL(w2c_l4SortGroup)(found, 0);
    if (l4_word(info, 0)) W2C_CALL(w2c_l5ArmyPanel)();
    l4_put(info, 0, 0);
    W2C_CALL(w2c_l4MouseHide)();
    if (!l4_word(multiple, 0)) {
        l4_put(size, 0, 1);
        l4_putLong(first, 0, l4_long(leader, 0));
    }
    int16_t owner = l4_word(side, 0);
    for (int i = 0; i < 8; ++i) {
        int16_t x = coord(layout, 0x2fc6 + i * 4), y = coord(layout, 0x2fc8 + i * 4);
        int dest = 0x30c2 + 4 * i;
        if (i < l4_word(count, 0)) {
            a = slot_army(armies, slots, i);
            int16_t ink = (int16_t)((owner + l4_word(group, 2 * i)) % 8 + 2);
            W2C_CALL(w2c_l4ArmySprite)((int8_t)a[4], owner, L4_SCREEN, x, y, 0, 0, (int8_t)a[7], (int8_t)a[8],
                        ink, 2, !l4_word(selected, 2 * i));
            int mark = l4_word(border, 2 * i);
            if (mark != -1) {
                tile(layout, 0x30b2 + mark * 8, dest);
                continue;
            }
            W2C_CALL(w2c_l4Pen)(3);
        } else {
            W2C_CALL(w2c_l4ArmySprite)(-1, owner, L4_SCREEN, x, y, 0, 0, 0, 0, 1, 0, 0);
            W2C_CALL(w2c_l4Pen)(3);
            int box = 0x2fe6 + i * 8;
            fill_at(coord(layout, box), coord(layout, box + 2), coord(layout, box + 4), coord(layout, box + 6));
        }
        fill_at(coord(layout, dest), coord(layout, dest + 2), coord(layout, 0x30b6), coord(layout, 0x30b8));
    }
    tile(layout, W2C_CALL(w2c_l5AllSelected)() ? 0x30ea : 0x30e2, 0x30f2);
    W2C_CALL(w2c_l5Summary)();
    W2C_CALL(w2c_l4MouseShow)();
}

/* The movement icons share the summary panel's source rectangles. */
static int movement_icon(const uint8_t *flags, const uint8_t *army, uint32_t ptr)
{
    if (flags[0] || (army && army[4] == 28 && W2C_CALL(w2c_l5HeroFlight)(ptr))) return 0x3046;
    if (army && (l4_word(army, 12) & 0x1000)) return 0x3066;
    if (flags[1]) return flags[2] ? 0x305e : 0x3056;
    return flags[2] ? 0x304e : 0;
}

static void draw_number(uint8_t *line, uint32_t format, int16_t value, int16_t x, int16_t y)
{
    W2C_CALL(w2c_l4FormatWord)(line, format, value);
    W2C_CALL(w2c_l4TextAtOwn)(x, y, line);
}

/* 89e0:1fd2 */
void w2c_drawStackBonusDialog(int16_t partial, const uint8_t *side, const uint8_t *traits,
    const uint8_t *layout, const uint8_t *top, const uint8_t *types, uint8_t *text, uint8_t *data)
{
    if (!partial) {
        W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(320, 62, W2C_CALL(w2c_l4Text)(164, 0));
        uint64_t box = l4_rect(124, 146, 434, 186);
        W2C_CALL(w2c_l4Box)(&box, 4, 2);
        W2C_CALL(w2c_l4Pen)(0);
        box = l4_rect(125, 147, 432, 184);
        W2C_CALL(w2c_l4Frame)(&box);
        W2C_CALL(w2c_l4Sprite)(46, 188, 0, 216, 22, 256, 125);
    } else {
        W2C_CALL(w2c_l4RestoreArea)(48, 88, 424, 182);
    }
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    int16_t owner = l4_word(side, 0);
    for (int i = 0; i < 6; ++i) {
        int16_t type = l4_word(types, (l4_word(top, 0) + i) * 2);
        int16_t y = (int16_t)(153 + i * 30);
        W2C_CALL(w2c_l4ArmySprite)(type, owner, L4_SCREEN, 128, (int16_t)(y - 5), 0, 0, 0, 0, (int16_t)(owner + 2), 0, 0);
        W2C_CALL(w2c_l5ArmyRow)(type, data);
        W2C_CALL(w2c_l4TextAtOwn)(168, y, data + 2);
        draw_number(text, 0x31253249u, l4_word(data, 22), 280, y);
        draw_number(text, 0x3125324cu, l4_word(data, 28), 328, y);
        int icon = movement_icon(traits + 6 * type, NULL, 0);
        if (icon) tile_at(layout, icon, 352, (int16_t)(y + 3));
        W2C_CALL(w2c_l4TextAt)(400, (int16_t)(y + 1), W2C_CALL(w2c_l5BonusText)(type, 0));
    }
    memset(data, 0, 62);
}

/* 89e0:0e85 */
void w2c_drawStackGroupDialog(int16_t opening, int16_t partial, int16_t slot, const uint8_t *count,
    const uint8_t *slots, const uint8_t *armies, const uint8_t *selected, const uint8_t *border,
    const uint8_t *group, const uint8_t *side, const uint8_t *cap, const uint8_t *traits, const uint8_t *layout,
    const uint8_t *positions, uint8_t *text, uint8_t *line, uint8_t *bonus)
{
    W2C_CALL(w2c_l4MouseHide)();
    if (opening) {
        W2C_CALL(w2c_l4DialogOpen)(0);
        W2C_CALL(w2c_l4Sprite)(46, l4_word(positions, 0), l4_word(positions, 2), l4_word(positions, 4),
                l4_word(positions, 6), l4_word(positions, 8), l4_word(positions, 10));
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        draw_number(text, 0x3125320du, l4_word(cap, 0), 480, 66);
    }
    W2C_CALL(w2c_l5Breakdown)(bonus);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    int n = l4_word(count, 0);
    for (int i = 0; i < n; ++i) {
        int mark = l4_word(border, i * 2);
        if (mark != -1) {
            tile_at(layout, 0x30b2 + mark * 8, (int16_t)(l4_word(positions, 12 + 4 * i) - 32),
                    (int16_t)(l4_word(positions, 14 + 4 * i) + 5));
        } else if (!opening) {
            W2C_CALL(w2c_l4RestoreArea)(0, (int16_t)(35 + 30 * i), 32, 30);
        }
    }
    int16_t owner = l4_word(side, 0);
    int last = partial ? slot : 7;
    for (int i = partial ? slot : 0; i <= last; ++i) {
        int16_t x = l4_word(positions, 12 + 4 * i), y = l4_word(positions, 14 + 4 * i);
        if (i >= n) {
            W2C_CALL(w2c_l4ArmySprite)(-1, owner, L4_SCREEN, x, y, 0, 0, 0, 0, 1, 0, 0);
            continue;
        }
        const uint8_t *a = slot_army(armies, slots, i);
        uint32_t ptr = l4_long(slots, i * 4);
        int16_t type = (int8_t)a[4], ink = (int16_t)((owner + l4_word(group, 2 * i)) % 8 + 2);
        int16_t dim = !l4_word(selected, 2 * i);
        W2C_CALL(w2c_l4ArmySprite)(type, owner, L4_SCREEN, x, y, 0, 0, 0, 0, ink, 0, dim);
        if (!opening) W2C_CALL(w2c_l4RestoreArea)(64, (int16_t)(35 + 30 * i), 416, 20);
        const uint8_t *flags = traits + type * 6;
        if (type != 28 && !flags[4]) {
            for (int j = 0; j < (int8_t)a[10]; ++j) {
                tile_at(layout, 0x2fa6 + 8 * j, (int16_t)(x + 32 + j / 2 * 8),
                        (int16_t)(y + 8 + j % 2 * 9));
            }
        }
        int16_t baseline = (int16_t)(y + 5);
        uint32_t name = type == 28 ? L4_SCENARIO + 0x223 + 20u * a[10] : W2C_CALL(w2c_l4ArmyName)(type);
        W2C_CALL(w2c_l4TextAt)((int16_t)(x + 48), baseline, name);
        int strength = (int8_t)a[8];
        if (type == 28) strength += W2C_CALL(w2c_l5BattleItems)(ptr);
        draw_number(line, 0x31253217u, (int16_t)(strength > 9 ? 9 : strength), (int16_t)(x + 168), baseline);
        if (!dim) draw_number(line, 0x3125321au, l4_word(bonus, 2 * i), (int16_t)(x + 184), baseline);
        draw_number(line, 0x3125321fu, (int8_t)a[7], (int16_t)(x + 232), baseline);
        int icon = movement_icon(flags, a, ptr);
        if (icon) tile_at(layout, icon, (int16_t)(x + 256), (int16_t)(y + 8));
        W2C_CALL(w2c_l4TextAt)((int16_t)(x + 304), baseline, W2C_CALL(w2c_l5BonusText)(type, ptr));
    }
    W2C_CALL(w2c_l4MouseShow)();
    memset(line, 0, 16);
    memset(bonus, 0, 16);
}
