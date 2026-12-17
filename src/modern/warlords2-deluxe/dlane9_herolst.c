#include <stdio.h>

#include "dlane9_local.h"

#define HEROLST_HANDLER(offset) L9_FAR(0x4403, offset)
enum { DIALOG_HEROLST = 0x12, ROWS = 6, ROW_HEIGHT = 30, HEADINGS = 0x69, HERO_NAMES = 0x223 };
enum { ARMY_SIZE = 22, ARMY_UNIT = 0, ARMY_SIDE = 1, ARMY_X = 2, ARMY_Y = 4, ARMY_HERO = 6 };
enum { TEXT_MALE_LEVELS = 0x64, TEXT_FEMALE_LEVELS = 0x65, TOP_LEVEL = 3 };

static void draw_column(int16_t x, int16_t row, uint8_t *line, int16_t align)
{
    W2D_CALL(w2d_l9_drawLine)(SMALL_FONT, x, (int16_t)(0x5e + row * ROW_HEIGHT), line, FACE, EDGE, SHADOW, STYLE,
        align);
}

/* One hero: picture, name, level, experience, what the next level needs and where the hero is. */
static void draw_hero(int16_t row, int16_t side, const uint8_t *army, const int16_t *classes, uint8_t progress,
    const int16_t *files, uint8_t *line)
{
    static const char *const needed[4] = {"15", "30", "60", "-"};
    const int16_t hero = (int8_t)army[ARMY_HERO], level = progress & 3;
    const int16_t y = (int16_t)(0x5e + row * ROW_HEIGHT);
    W2D_CALL(w2d_l9_drawArmy)((int16_t)(classes[hero] + HERO_UNIT), side, 0, 0x1c, (int16_t)(0x58 + row * ROW_HEIGHT),
        0, 0, 0, 0, (uint8_t)(level == TOP_LEVEL ? side + 2 : 1), 0, 0);
    W2D_CALL(w2d_l9_drawText)(SMALL_FONT, 0x46, y, L9_GAME(HERO_NAMES + hero * HERO_SIZE), FACE, EDGE, SHADOW, STYLE,
        ALIGN_LEFT);
    W2D_CALL(w2d_l9_drawText)(SMALL_FONT, 0xd4, y, W2D_CALL(w2d_l9_text)(*files,
        classes[hero] ? TEXT_FEMALE_LEVELS : TEXT_MALE_LEVELS, level), FACE, EDGE, SHADOW, STYLE, ALIGN_LEFT);
    sprintf((char *)line, "%d", progress >> 2);
    draw_column(0x14b, row, line, ALIGN_LEFT);
    strcpy((char *)line, needed[level]);
    draw_column(0x17b, row, line, ALIGN_CENTRE);
    sprintf((char *)line, "%d", (int8_t)army[ARMY_Y]);
    draw_column(0x1af, row, line, ALIGN_CENTRE);
    sprintf((char *)line, "%d", (int8_t)army[ARMY_X]);
    draw_column(0x1dc, row, line, ALIGN_CENTRE);
}

/* Lists the side's heroes from the highest level down, the newest army first. classes is each hero's class and
 * progress its level in two bits under its experience. More than six heroes run off the dialog, as they did. */
void w2d_openHerolst(const int16_t *files, const int16_t *armyCount, const uint8_t *armies, const int16_t *side,
    const int16_t *classes, const uint8_t *progress, uint8_t *line)
{
    int16_t row = 0;
    W2D_CALL(w2d_l9_openDialog)(DIALOG_HEROLST, HEROLST_HANDLER(0x34), HEROLST_HANDLER(0x39), HEROLST_HANDLER(0x25),
        HEROLST_HANDLER(0x2a), HEROLST_HANDLER(0x2f));
    for (int16_t i = 0; i < 7; i++)
        W2D_CALL(w2d_l9_setText)((int16_t)(i + 1), W2D_CALL(w2d_l9_text)(*files, HEADINGS, i));
    for (int level = TOP_LEVEL; level >= 0; level--)
        for (int i = *armyCount - 1; i >= 0; i--) {
            const uint8_t *army = armies + i * ARMY_SIZE;
            if (army[ARMY_UNIT] != HERO_UNIT || (int8_t)army[ARMY_SIDE] != *side) continue;
            const uint8_t hero = progress[(int8_t)army[ARMY_HERO]];
            if ((hero & 3) == level) draw_hero(row++, *side, army, classes, hero, files, line);
        }
    for (; row < ROWS; row++)
        W2D_CALL(w2d_l9_drawArmy)(-1, *side, 0, 0x1c, (int16_t)(0x58 + row * ROW_HEIGHT), 0, 0, 0, 0, 1, 0, 0);
    W2D_CALL(w2d_l9_notifyView)();
}
