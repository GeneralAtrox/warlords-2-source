#include "dlane18_a.h"

/* The new hero dialog of Deluxe 2.2.4 (overlay segment 89e7), W3 0.10b War3/Newhero.cpp: a hero (or heroine) offers
   to join, free on turn 1 and for a price later; the player picks the sex, edits the name and accepts or declines.
   Its open routine is 89e7:0aeb, okay and cancel 89e7:0e96 and 0eca, the name 89e7:0eef. */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define DATA(offset) FAR(0x4573, offset)

enum { DIALOG = 8, HERO_PICTURE = 8, PICTURE_SLOT = 0xa8, HERO_ICON = 2, TEXT_BLOCK = 0x62 };
enum { HEROPIC_FORMAT = 0x1d14, NAME_EDIT = 0xa81a };   /* "heropic%d" and the edit buffer, data segment */
enum { GAME_SEGMENT = 0x3ba8, CITY_NAMES = 0x1581, CITY_SIZE = 0x41, SIDE = 0x110, GOLD = 0x185, PLAYER_SIZE = 0x14 };
/* The text buffers in the frame, from its far address: the first line is the highest. */
enum { LINE4 = 0, LINE3 = 0x32, LINE2 = 0x64, LINE1 = 0x96 };
/* Texts of block 0x62: turn 1 (free) lines 1-3 and 4 at FREE_TEXTS+1..3 and FREE_TEXTS, later turns at PAID_TEXTS+0..3;
   a heroine's are eight further on. */
enum { FREE_TEXTS = 0, PAID_TEXTS = 4, HEROINE_TEXTS = 8 };
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_STRING = 14, EVENT_HELP = 18, KEY_CAPTURE = 0xf1 };
enum { BUTTON_OKAY = 1, BUTTON_CANCEL = 2, BUTTON_HERO = 3, BUTTON_HEROINE = 4, BUTTON_UP = 0, BUTTON_DOWN = 10 };
enum { CURSOR_POINTER = 1, PHASE_OPENED = 2, PHASE_ON_TOP = 16, NAME_FIELD = 1 };
enum { ALLY_TYPES = 28, UNIT_RECORD = 6, CLASS_TWO = 2, DEFAULT_ALLY = 25 };

static uint32_t text(const int16_t *strings, int16_t line)
{
    return W2D_CALL(w2d_l18a_stringText)(*strings, TEXT_BLOCK, line);
}

/* 2.2.4 89e7:0f06, W3 newheroEvent's sex buttons with draw_newhero. Nothing happens when the sex is already shown.
   sprintf takes at most one argument here, passed as one far-pointer slot (a word widened, or 0 for none). */
void w2d_setNewheroSex(int16_t sex, uint8_t *shown, const int16_t *city, const int16_t *price, const int16_t *strings,
                       const uint8_t *game, uint32_t frame)
{
    if (*shown == (uint16_t)sex)
        return;
    *shown = (uint8_t)sex;
    const uint32_t line1 = frame + LINE1, line2 = frame + LINE2, line3 = frame + LINE3, line4 = frame + LINE4;
    W2D_CALL(w2d_l18a_format)(line1, DATA(HEROPIC_FORMAT), *shown);
    W2D_CALL(w2d_l18a_setBmapName)(PICTURE_SLOT, line1);
    W2D_CALL(w2d_l18a_loadPic)(HERO_PICTURE);
    W2D_CALL(w2d_l18a_loadPic)(PICTURE_SLOT);
    W2D_CALL(w2d_l18a_markIcon)(HERO_ICON);
    const uint32_t city_name = FAR(GAME_SEGMENT, CITY_NAMES + CITY_SIZE * *city);
    if (W2D_CALL(w2d_l18a_turn)() == 1) {
        const int16_t base = (int16_t)(FREE_TEXTS + (*shown ? HEROINE_TEXTS : 0));
        W2D_CALL(w2d_l18a_format)(line1, text(strings, base + 1), 0);
        W2D_CALL(w2d_l18a_format)(line2, text(strings, base + 2), 0);
        W2D_CALL(w2d_l18a_format)(line3, text(strings, base + 3), city_name);
        W2D_CALL(w2d_l18a_format)(line4, text(strings, base), 0);
    } else {
        const int16_t base = (int16_t)(PAID_TEXTS + (*shown ? HEROINE_TEXTS : 0));
        const int16_t side = l18a_rd16(game, SIDE);
        W2D_CALL(w2d_l18a_format)(line1, text(strings, base), city_name);
        W2D_CALL(w2d_l18a_format)(line2, text(strings, base + 1), (uint16_t)*price);
        W2D_CALL(w2d_l18a_format)(line3, text(strings, base + 2),
                                  (uint16_t)l18a_rd16(game, (uint16_t)(GOLD + PLAYER_SIZE * side)));
        W2D_CALL(w2d_l18a_format)(line4, text(strings, base + 3), 0);
    }
    W2D_CALL(w2d_l18a_setStrv)(1, line1);
    W2D_CALL(w2d_l18a_setStrv)(2, line2);
    W2D_CALL(w2d_l18a_setStrv)(3, line3);
    W2D_CALL(w2d_l18a_setStrv)(4, line4);
    W2D_CALL(w2d_l18a_notifyView)();
}

/* 2.2.4 89e7:1288. Rolls one of the unit types whose ally byte is 2; 25 when the roll finds none. */
int16_t w2d_chooseClassTwoAllyType(const uint8_t *ally_flags)
{
    int16_t count = 0;
    for (int16_t type = 0; type < ALLY_TYPES; ++type)
        if (ally_flags[UNIT_RECORD * type] == CLASS_TWO)
            ++count;
    const int16_t roll = W2D_CALL(w2d_l18a_dice)(1, count, -1);
    int16_t seen = 0, type;
    for (type = 0; type < ALLY_TYPES; ++type) {
        if (ally_flags[UNIT_RECORD * type] != CLASS_TWO)
            continue;
        if (seen == roll)
            break;
        ++seen;
    }
    return type < ALLY_TYPES ? type : DEFAULT_ALLY;
}

/* 2.2.4 89e7:1303, W3 newheroLegal. Cancel is only offered for a paid hero. */
void w2d_newheroLegal(const uint8_t *shown)
{
    W2D_CALL(w2d_l18a_setButton)(BUTTON_HERO, *shown == 0 ? BUTTON_DOWN : BUTTON_UP);
    W2D_CALL(w2d_l18a_setButton)(BUTTON_HEROINE, *shown != 0 ? BUTTON_DOWN : BUTTON_UP);
    W2D_CALL(w2d_l18a_setButton)(BUTTON_OKAY, BUTTON_UP);
    if (W2D_CALL(w2d_l18a_turn)() > 1)
        W2D_CALL(w2d_l18a_setButton)(BUTTON_CANCEL, BUTTON_UP);
    W2D_CALL(w2d_l18a_refresh)();
}

/* 2.2.4 89e7:1361, W3 newheroEvent. Entering the name accepts the offer unless it is already answered. */
int16_t w2d_newheroEvent(const uint8_t *event, const uint8_t *answered)
{
    const int16_t message = l18a_rd16(event, 2 * EVENT_MESSAGE);
    switch (l18a_rd16(event, 2 * EVENT_TYPE)) {
    case EVENT_KEY:
        if (message == KEY_CAPTURE)
            W2D_CALL(w2d_l18a_screenCapture)();
        break;
    case EVENT_BUTTON:
        switch (message) {
        case BUTTON_OKAY: W2D_CALL(w2d_l18a_acceptHero)(); break;
        case BUTTON_CANCEL: W2D_CALL(w2d_l18a_declineHero)(); break;
        case BUTTON_HERO: W2D_CALL(w2d_l18a_setHeroSex)(0); break;
        case BUTTON_HEROINE: W2D_CALL(w2d_l18a_setHeroSex)(1); break;
        default: break;
        }
        break;
    case EVENT_STRING:
        W2D_CALL(w2d_l18a_setHeroName)(DATA(NAME_EDIT));
        if (!*answered)
            W2D_CALL(w2d_l18a_acceptHero)();
        break;
    case EVENT_HELP:
        W2D_CALL(w2d_l18a_finishStre)();
        W2D_CALL(w2d_l18a_viewHelp)(DIALOG, event);
        break;
    default:
        break;
    }
    return 0;
}

/* 2.2.4 89e7:1418, W3 newheroCursor. */
void w2d_newheroCursor(void)
{
    W2D_CALL(w2d_l18a_setCursor)(CURSOR_POINTER);
}

/* 2.2.4 89e7:1425, W3 newheroPrePost. */
void w2d_newheroPrePost(int16_t phase)
{
    if (phase == PHASE_OPENED) {
        W2D_CALL(w2d_l18a_dropShadow)(DIALOG);
    } else if (phase == PHASE_ON_TOP) {
        W2D_CALL(w2d_l18a_notifyView)();
        W2D_CALL(w2d_l18a_activateStre)(NAME_FIELD);
    }
}

/* 2.2.4 89e7:1478, W3 newheroDraw: the original draws nothing itself. */
void w2d_newheroDraw(void)
{
}

/* 2.2.4 8618:1876, W3 Ftorder.cpp ftorderDraw: the fight order dialog draws nothing in its draw handler. */
void w2d_ftorderDraw(void)
{
}
