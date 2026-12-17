#include "dlane24.h"

/* The temple dialog of Deluxe 2.2.4 (segment b514, dialog 0x15): the selected army is blessed, or its hero takes a
   quest. army is the selected group ds:0x804c (x and y first), holder the far pointer ds:0x8048 to its hero. */

enum { DIALOG = 0x15, BUTTON_BLESS = 1, BUTTON_QUEST = 2, TEMPLE_MUSIC = 5 };
enum { SITE_SIZE = 0x1f, SITE_NAMES = 0x815, QUESTS_ON = 0x11e, SIDE_QUESTS = 0x1103, SIDE_QUEST_SIZE = 0xc };

/* 2.2.4 b514:0000: opens the temple dialog over the temple's name and the two choices. */
void w2d_openTemple(const uint8_t *army, const int16_t *strings, uint8_t *title, uint32_t title_far)
{
    W2D_CALL(w2d_l24_playMusic)(TEMPLE_MUSIC);
    const int16_t temple = W2D_CALL(w2d_l24_ruinAt)(l24_rd16(army, 0), l24_rd16(army, 2));
    W2D_CALL(w2d_l24_openDialog)(DIALOG, L24_FAR(0x4523, 0x3e), L24_FAR(0x4523, 0x43), L24_FAR(0x4523, 0x2f),
        L24_FAR(0x4523, 0x34), L24_FAR(0x4523, 0x39));
    W2D_CALL(w2d_l24_formatFar)(title, W2D_CALL(w2d_l24_stringText)(*strings, 0x14, 0),
        L24_FAR(0x3ba8, temple * SITE_SIZE + SITE_NAMES));
    W2D_CALL(w2d_l24_setStrv)(1, title_far);
    W2D_CALL(w2d_l24_setStrv)(2, W2D_CALL(w2d_l24_stringText)(*strings, 0x14, 1));
    W2D_CALL(w2d_l24_setStrv)(3, W2D_CALL(w2d_l24_stringText)(*strings, 0x14, 2));
    W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 b514:00ca: the Quest button: assigns a quest, then shows it. */
void w2d_acceptTempleQuest(void)
{
    W2D_CALL(w2d_l24_assignQuest)(0);
    W2D_CALL(w2d_l24_closeDialog)();
    W2D_CALL(w2d_l24_openQuest)();
}

/* 2.2.4 b514:00e1: the Bless button: blesses the armies at the temple they stand on. */
void w2d_acceptTempleBlessing(const uint8_t *army)
{
    W2D_CALL(w2d_l24_blessArmies)(W2D_CALL(w2d_l24_ruinAt)(l24_rd16(army, 0), l24_rd16(army, 2)));
    W2D_CALL(w2d_l24_closeDialog)();
}

/* 2.2.4 b514:0111: Bless is always up; Quest needs the quests option, no quest under way for the side to move and
   a hero in the group. */
void w2d_templeLegal(const uint8_t *game, const uint8_t *holder)
{
    W2D_CALL(w2d_l24_setButton)(BUTTON_BLESS, L24_BUTTON_UP);
    const uint8_t quest = l24_rd16(game, QUESTS_ON) &&
        !l24_rd16(game, (uint16_t)(l24_rd16(game, L24_SIDE) * SIDE_QUEST_SIZE) + SIDE_QUESTS) && l24_rd32(holder, 0);
    W2D_CALL(w2d_l24_setButton)(BUTTON_QUEST, quest ? L24_BUTTON_UP : L24_BUTTON_OFF);
    W2D_CALL(w2d_l24_refresh)();
}

/* 2.2.4 b514:0168: the temple dialog's events. */
int16_t w2d_templeEvent(const int16_t *event)
{
    if (event[0] == L24_EVENT_KEY) {
        if (event[1] == L24_KEY_CAPTURE)
            W2D_CALL(w2d_l24_capture)();
    } else if (event[0] == L24_EVENT_BUTTON) {
        if (event[1] == BUTTON_BLESS)
            W2D_CALL(w2d_l24_acceptBlessing)();
        else if (event[1] == BUTTON_QUEST)
            W2D_CALL(w2d_l24_acceptTempleQuest)();
    } else if (event[0] == L24_EVENT_HELP) {
        W2D_CALL(w2d_l24_viewHelp)(DIALOG, (const uint8_t *)event);
    }
    return 0;
}

/* 2.2.4 b514:01cc: the pointer over the temple dialog. */
void w2d_templeCursor(void)
{
    W2D_CALL(w2d_l24_setCursor)(1);
}

/* 2.2.4 b514:01d9: the temple dialog's phases. */
void w2d_templePrePost(int16_t phase)
{
    if (phase == L24_PHASE_OPENED)
        W2D_CALL(w2d_l24_dropShadow)(DIALOG);
    else if (phase == L24_PHASE_REDRAW)
        W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 b514:0225: the temple dialog draws nothing itself. */
void w2d_templeDraw(void)
{
}
