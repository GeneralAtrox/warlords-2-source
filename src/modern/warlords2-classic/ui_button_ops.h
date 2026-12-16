#ifndef WARLORDS2_CLASSIC_UI_BUTTON_OPS_H
#define WARLORDS2_CLASSIC_UI_BUTTON_OPS_H

#include <stdint.h>

/* The buttons and areas of the open screen (18a9, WARLORD2.EXE 1.02) in block form.
 * buttons are 33-byte rows (w2c_uiButtonIndex finds one), areas 14-byte rows; both are named by number. */

/* 18a9:01cd: Whether two clicks are under 40 ticks apart. */
int16_t w2c_isDoubleClickInterval(int32_t first, int32_t second);
/* 18a9:01e7: Sets what runs while nothing happens. */
void w2c_setUiIdleCallback(int32_t routine, uint8_t *idle);
/* 18a9:01f4: Does nothing. */
void w2c_defaultUiIdleCallback(void);
/* 18a9:025f: Draws the menu bar with the mouse hidden. */
void w2c_redrawMenuBarLocked(void);
/* 18a9:0345: Hides every button and area of the screen. */
void w2c_resetUiLooks(const uint8_t *count, uint8_t *buttons, const uint8_t *area_count, uint8_t *areas);
/* 18a9:03f5: A button's place in the table; 0 when it is not there. */
int16_t w2c_uiButtonIndex(int16_t button, const uint8_t *count, const uint8_t *buttons);
/* 18a9:0428: Gives a button another sprite, to be drawn anew. */
void w2c_setButtonSpriteIndex(int16_t button, int16_t sprite, const uint8_t *count, uint8_t *buttons);
/* 18a9:0493: Gives a button another caption (a far text), to be drawn anew. */
void w2c_setUiButtonCaption(int16_t button, int32_t caption, const uint8_t *count, uint8_t *buttons);
/* 18a9:0511: A button's sprite; 0 when it is not there. */
int16_t w2c_uiButtonSprite(int16_t button, const uint8_t *count, const uint8_t *buttons);
/* 18a9:0554: Sets a look that is taken to be on the screen already. */
void w2c_setUiButtonLookNoDraw(int16_t button, int16_t look, const uint8_t *count, uint8_t *buttons);
/* 18a9:05ab: A button's look; 0 when it is not there. */
int16_t w2c_uiButtonLook(int16_t button, const uint8_t *count, const uint8_t *buttons);
/* 18a9:0702: Draws one button. */
void w2c_drawUiButtonById(int16_t button, const uint8_t *tables, const uint8_t *count, const uint8_t *buttons);
/* 18a9:0839: Switches a mouse area off; the last of that number when there are several. */
void w2c_uiDisableArea(int16_t area, const uint8_t *area_count, uint8_t *areas);
/* 18a9:012c: A mouse press: the right button explains what it hits, the left one presses it. */
void w2c_handleUiMousePress(const uint8_t *event, const uint8_t *buttons, const uint8_t *held,
    const uint8_t *busy, uint8_t *pressed);
/* 18a9:0885: Shows the mouse pointer that fits what lies under it. */
void w2c_updateMousePointer(void);

/* A button row: its number, sprite, look, whether that look is already on the screen, and its caption. */
enum { UI_BUTTON_BYTES = 33, UI_SPRITE = 2, UI_LOOK = 4, UI_DRAWN = 5, UI_CAPTION = 0xc, UI_AREA_BYTES = 14, UI_AREA_ON = 2 };

#endif
