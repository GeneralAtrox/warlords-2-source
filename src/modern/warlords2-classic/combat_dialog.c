#include "combat_dialog.h"
#include "lane7_calls.h"

/* fight, from ds:0x41b4. Types and glow are per army, defenders and attackers apart. */
enum { FALLEN = 0, FALLEN_SIDE = 1, ATTACK_SIDE = 0x46, DEFEND_SIDE = 0x47, ATTACK_GLOW = 0x48, DEFEND_GLOW = 0x50,
    ATTACK_TYPES = 0x98, DEFEND_TYPES = 0xa0, ATTACKERS = 0x110, DEFENDERS = 0x111 };
/* places, from ds:0x4368 */
enum { ARMIES = 40, DEFENCE = 32, ROW = 8, PLACE_X = 0x50, NOWHERE = -1 };
/* layout, from ds:0xd14: the rows' heights, columns for an even and an odd number, the banners, the armies in all. */
enum { ROW_Y = 0, EVEN_X = 0xa, ODD_X = 0x1a, DEFEND_BANNER = 0x28, ATTACK_BANNER = 0x2c, IN_ALL = 0x30 };
enum { GARRISON_SIZE = 0x14, NEUTRAL = 15, NEUTRAL_BANNER = 8, KEY_SPACE = 0x20, DIALOG = 8, FIRST_LINE = 298,
    LINE_STEP = 20, MIDDLE = 320, PIC_BANNERS = 0x26, PIC_MARKS = 9, PIC_GLOW = 11 };
#define BANNER_PICTURE 0x312553bcu
#define BANNER_MASK 0x31255381u

void w2c_drawCombatUnitIcon(int16_t x, int16_t y, int16_t slow)
{
    W2C_CALL(w2c_l4Sprite)(PIC_MARKS, 0x20, 0, 0x20, 0x1d, x, y);
    W2C_CALL(w2c_l4Wait)(slow ? 5 : 2);
    int16_t from_x = x - 160, from_y = y - 60;
    W2C_CALL(w2c_l4RestoreRect)(from_x, from_y, 320 - from_x - 0x20, 312 - from_y - 0x1e);
}

static int space_pressed(void)
{
    if (!W2C_CALL(w2c_l7KeyWaiting)()) return 0;
    int16_t key = W2C_CALL(w2c_l7ReadKey)();
    if (!key) key = W2C_CALL(w2c_l7ReadKey)();
    return key == KEY_SPACE;
}

void w2c_animateCombatSequence(const uint8_t *fight, const uint8_t *places)
{
    int16_t attackers = DEFENCE, defenders = 0, slow = 1;
    for (int16_t i = 0; i < (int8_t)fight[FALLEN]; ++i) {
        if (space_pressed()) slow = 0;
        int attacker = fight[FALLEN_SIDE + i] == 1;
        int16_t army = attacker ? attackers++ : defenders++;
        if (slow) W2C_CALL(w2c_l7Casualty)(attacker ? 0 : 1);
        W2C_CALL(w2c_l7UnitIcon)(l4_word(places, PLACE_X + 2 * army), l4_word(places, 2 * army), slow);
        if (slow) W2C_CALL(w2c_l4Wait)(3);
        W2C_CALL(w2c_l4Wait)(slow ? 5 : 3);
    }
    W2C_CALL(w2c_l7KeysFlush)();
}

/* A row of at most eight, in the middle: an odd number stands half a place to the side. */
static void place_row(uint8_t *places, const uint8_t *layout, int16_t first, int16_t count)
{
    const uint8_t *columns = layout + (count & 1 ? ODD_X : EVEN_X) + 2 * (ROW / 2 - (count + 1) / 2);
    for (int16_t i = 0; i < count; ++i) {
        l4_put(places, PLACE_X + 2 * (first + i), l4_word(columns, 2 * i));
        l4_put(places, 2 * (first + i), l4_word(layout, ROW_Y + 2 * (first / ROW)));
    }
}

static void draw_army(const uint8_t *fight, const uint8_t *places, int16_t army)
{
    int16_t x = l4_word(places, PLACE_X + 2 * army), y = l4_word(places, 2 * army);
    int attacker = army >= DEFENCE, place = attacker ? army - DEFENCE : army;
    if (fight[(attacker ? ATTACK_GLOW : DEFEND_GLOW) + place])
        W2C_CALL(w2c_l4Part)(PIC_GLOW, 0, 0xa2, 0x20, 0x12, x, y + 10);
    W2C_CALL(w2c_l4ArmySprite)((int8_t)fight[(attacker ? ATTACK_TYPES : DEFEND_TYPES) + place],
        (int8_t)fight[attacker ? ATTACK_SIDE : DEFEND_SIDE], L4_SCREEN, x, y, 0, 0, 0, 0, 0, 0, 0);
}

void w2c_drawCombatLineups(int16_t garrison, uint8_t *fight, uint8_t *places, uint8_t *layout, const uint8_t *city)
{
    W2C_CALL(w2c_l7OpenCombat)();
    int16_t defenders = (int8_t)(garrison ? city[GARRISON_SIZE] : fight[DEFENDERS]);
    int16_t attackers = (int8_t)fight[ATTACKERS];
    if (garrison) fight[DEFEND_SIDE] = NEUTRAL_BANNER;
    l4_put(layout, IN_ALL, attackers + defenders);
    for (int i = 0; i < 2 * ARMIES; ++i) l4_put(places, 2 * i, NOWHERE);
    for (int16_t first = 0; first < defenders; first += ROW)
        place_row(places, layout, first, defenders - first < ROW ? defenders - first : ROW);
    place_row(places, layout, DEFENCE, attackers);
    for (int16_t army = 0; army < ARMIES; ++army)
        if (l4_word(places, PLACE_X + 2 * army) != NOWHERE) draw_army(fight, places, army);
}

static void draw_banner(uint8_t side, const uint8_t *at)
{
    int16_t from_x = (int16_t)((int8_t)(side == NEUTRAL ? NEUTRAL_BANNER : side) * 32);
    W2C_CALL(w2c_l7CopyMasked)(BANNER_PICTURE, from_x, 0, 32, 36, L4_SCREEN, l4_word(at, 0), l4_word(at, 2),
        BANNER_MASK, from_x, 0);
}

void w2c_openCombatDialog(const uint8_t *fight, uint8_t *line_y, const uint8_t *layout)
{
    W2C_CALL(w2c_l4DialogOpen)(DIALOG);
    l4_put(line_y, 0, FIRST_LINE);
    W2C_CALL(w2c_l4LoadPicture)(PIC_BANNERS);
    W2C_CALL(w2c_l4MouseHide)();
    draw_banner(fight[DEFEND_SIDE], layout + DEFEND_BANNER);
    draw_banner(fight[ATTACK_SIDE], layout + ATTACK_BANNER);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_appendCombatResultLine(uint32_t text, uint8_t *line_y)
{
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    W2C_CALL(w2c_l4TextCentred)(MIDDLE, l4_word(line_y, 0), text);
    l4_put(line_y, 0, l4_word(line_y, 0) + LINE_STEP);
}

void w2c_closeCombatDialog(const uint8_t *scenario)
{
    if (!l4_word(scenario, SCN_COMPUTER + 2 * l4_word(scenario, SCN_SIDE))) W2C_CALL(w2c_l4WaitBoxOne)(0);
    W2C_CALL(w2c_l4DialogClose)();
}
