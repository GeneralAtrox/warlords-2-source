#include "dlane20_e.h"

/* The sage's dialog for a human side (Deluxe 2.2.4, segment a979): the greeting, the three choices (gold, an
   item, a part of the map) and done. The computer's consultation is live (computer_site.c w2d_consultComputerSage);
   the dialog's lines and the dialog itself are a979:1754 and a979:161d. */

enum { TEXT_WELCOME = 0x3b, TEXT_GOLD = 0x3c, TEXT_CHOICES = 0x3d, MUSIC_SAGE = 6, PAUSE = 0x1c };
enum { GOLD_LIMIT = 30000, MAP_WIDTH = 0x70, MAP_HEIGHT = 0x9c, MAP_LEFT = 0x14, MAP_TOP = 0x14, WHITE = 0xff };
enum { BUTTON_DONE = 1, BUTTON_GOLD = 2, BUTTON_ITEM = 3, BUTTON_MAP = 4, BUTTON_DOWN = 2, AREA_DONE = 1 };

#define ITEM_HANDLER L20E_FAR(0x44cd, 0x52)
#define ITEMS_TITLE L20E_DATA(0x2846)

/* The buttons once a choice is made: the three choices go, done is up and marked. */
static void show_done(void)
{
    W2D_CALL(w2d_l20_e_eraseButton)(BUTTON_ITEM);
    W2D_CALL(w2d_l20_e_eraseButton)(BUTTON_MAP);
    W2D_CALL(w2d_l20_e_eraseButton)(BUTTON_GOLD);
}

static void mark_done(void)
{
    W2D_CALL(w2d_l20_e_setButton)(BUTTON_DONE, 0);
    W2D_CALL(w2d_l20_e_markButton)(BUTTON_DONE);
    W2D_CALL(w2d_l20_e_setImage)(1, 2);
    W2D_CALL(w2d_l20_e_refresh)();
}

/* 2.2.4 a979:0c09: the greeting box with the hero's name, then the sage dialog for the site. */
void w2d_showSageWelcome(int16_t site, const uint8_t *hero, const uint8_t *armies, const int16_t *strings,
                         uint8_t *text)
{
    const uint8_t *leader = armies + (uint16_t)(l20e_rd16(hero, 0) - L20E_ARMIES);
    W2D_CALL(w2d_l20_e_nearSites)();
    W2D_CALL(w2d_l20_e_music)(MUSIC_SAGE);
    W2D_CALL(w2d_l20_e_openBox)();
    W2D_CALL(w2d_l20_e_formatName)(text, W2D_CALL(w2d_l20_e_stringText)(*strings, TEXT_WELCOME, 0),
                                   l20e_hero_name(leader));
    W2D_CALL(w2d_l20_e_boxText)(text);
    W2D_CALL(w2d_l20_e_musicEnd)(0);
    W2D_CALL(w2d_l20_e_wait)(PAUSE);
    W2D_CALL(w2d_l20_e_closeDialog)();
    W2D_CALL(w2d_l20_e_sageDialog)(site);
}

/* 2.2.4 a979:0c7b: the gold choice, 3d500+500 to the side to move, at most 30000. */
void w2d_takeSageGold(uint8_t *state, const int16_t *strings, uint8_t *text)
{
    int16_t gold = W2D_CALL(w2d_l20_e_diceGold)(3, 500, 500);
    int32_t at = L20E_GOLD + (int16_t)(l20e_rd16(state, L20E_SIDE_TO_MOVE) * L20E_SIDE_SIZE);
    int32_t total = (int32_t)l20e_rd16(state, at) + gold;
    if (total > GOLD_LIMIT)
        total = GOLD_LIMIT;
    l20e_wr16(state, at, (int16_t)total);
    W2D_CALL(w2d_l20_e_sendSide)(l20e_rd16(state, L20E_SIDE_TO_MOVE));
    W2D_CALL(w2d_l20_e_addLine)(W2D_CALL(w2d_l20_e_stringText)(*strings, TEXT_GOLD, 0));
    W2D_CALL(w2d_l20_e_formatGold)(text, W2D_CALL(w2d_l20_e_stringText)(*strings, TEXT_GOLD, 1), gold);
    W2D_CALL(w2d_l20_e_addLine)(L20E_DATA(L20E_TEXT_BUFFER));
    show_done();
    mark_done();
}

/* 2.2.4 a979:0d7a: done; the dialog closes and the map is drawn again. */
void w2d_closeSageDialog(void)
{
    W2D_CALL(w2d_l20_e_closeDialog)();
    W2D_CALL(w2d_l20_e_refreshView)(1, 1, 0, 0);
    W2D_CALL(w2d_l20_e_redrawMap)();
}

/* 2.2.4 a979:0d99: the item choice; the choices go and the item list opens. */
void w2d_chooseSageItem(void)
{
    W2D_CALL(w2d_l20_e_eraseButton)(BUTTON_DONE);
    W2D_CALL(w2d_l20_e_setImage)(1, 0);
    W2D_CALL(w2d_l20_e_setButton)(BUTTON_ITEM, BUTTON_DOWN);
    W2D_CALL(w2d_l20_e_setButton)(BUTTON_MAP, BUTTON_DOWN);
    W2D_CALL(w2d_l20_e_setButton)(BUTTON_GOLD, BUTTON_DOWN);
    W2D_CALL(w2d_l20_e_markButton)(BUTTON_MAP);
    W2D_CALL(w2d_l20_e_refresh)();
    W2D_CALL(w2d_l20_e_nearSites)();
    W2D_CALL(w2d_l20_e_chooseItem)(ITEM_HANDLER, ITEMS_TITLE, 0);
}

/* 2.2.4 a979:0dfc: the three choices with their lines. */
void w2d_showSageChoices(const int16_t *strings)
{
    W2D_CALL(w2d_l20_e_setButton)(BUTTON_GOLD, BUTTON_DOWN);
    W2D_CALL(w2d_l20_e_setButton)(BUTTON_ITEM, BUTTON_DOWN);
    W2D_CALL(w2d_l20_e_setButton)(BUTTON_MAP, BUTTON_DOWN);
    W2D_CALL(w2d_l20_e_enableArea)(AREA_DONE);
    for (int16_t line = 0; line < 3; ++line)
        W2D_CALL(w2d_l20_e_addLine)(W2D_CALL(w2d_l20_e_stringText)(*strings, TEXT_CHOICES, line));
    W2D_CALL(w2d_l20_e_refresh)();
}

/* 2.2.4 a979:0e80: the map choice; a random box near x, y is uncovered, and framed for a human side. */
void w2d_revealSageMapArea(int16_t x, int16_t y, const uint8_t *state)
{
    int16_t left = (int16_t)(x - W2D_CALL(w2d_l20_e_diceArea)(1, 5, 8));
    int16_t top = (int16_t)(y - W2D_CALL(w2d_l20_e_diceArea)(1, 5, 8));
    int16_t width = W2D_CALL(w2d_l20_e_diceArea)(1, 10, 15);
    int16_t height = W2D_CALL(w2d_l20_e_diceArea)(1, 10, 15);
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if ((int16_t)(left + width) >= MAP_WIDTH)
        width = (int16_t)(MAP_WIDTH - left - 1);
    if ((int16_t)(top + height) >= MAP_HEIGHT)
        height = (int16_t)(MAP_HEIGHT - top - 1);
    int16_t box_x = (int16_t)(left * 2 + MAP_LEFT), box_y = (int16_t)(top * 2 + MAP_TOP);
    int16_t box_w = (int16_t)(width * 2), box_h = (int16_t)(height * 2);
    for (int16_t i = left; (int16_t)(left + width) > i; ++i)
        for (int16_t j = top; (int16_t)(top + height) > j; ++j)
            W2D_CALL(w2d_l20_e_showSite)(i, j);
    int16_t side = l20e_rd16(state, L20E_SIDE_TO_MOVE);
    if (l20e_rd16(state, 0xd0 + (int16_t)(side * 2)) != 0)
        return;
    W2D_CALL(w2d_l20_e_viewSide)(side);
    W2D_CALL(w2d_l20_e_setColor)(WHITE);
    W2D_CALL(w2d_l20_e_drawRect)(box_x, box_y, (int16_t)(box_x + box_w), (int16_t)(box_y + box_h));
    W2D_CALL(w2d_l20_e_wait)(PAUSE);
    W2D_CALL(w2d_l20_e_refreshView)(1, 1, 0, 0);
    show_done();
    W2D_CALL(w2d_l20_e_disableArea)(AREA_DONE);
    mark_done();
}
