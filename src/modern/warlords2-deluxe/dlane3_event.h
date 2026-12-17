#ifndef W2D_DLANE3_EVENT_H
#define W2D_DLANE3_EVENT_H

#include <stdint.h>

/* The city dialog's handlers (77f6, W2.EXE 2.2.4). dialog and files as in dlane3_city.h; work is 64 bytes for a
 * text, left 0. */

/* 77f6:1f7a: The right button on a picture of the dialog: the army type made in that slot, when the side may see
 * it, or what the picture is. */
void w2d_handleCityProdSlotClick(int16_t slot, int16_t x, int16_t y, const uint8_t *dialog, const uint8_t *state,
    const uint8_t *tiles, const uint8_t *side, uint8_t *popup, const uint8_t *view, const uint8_t *abilities,
    const uint8_t *ability_rects, uint8_t *work);
/* 77f6:210e: The two lines that tell what to do for vectoring from (0) or to (1) the city. */
void w2d_drawCityVectorHelp(int16_t which, const uint8_t *dialog, const uint8_t *files);
/* 77f6:21df: The dialog's legal handler: which buttons and areas are on, off or pressed in each mode. */
void w2d_cityDialogLegal(const uint8_t *dialog, const uint8_t *state, const uint8_t *side, const uint8_t *sides);
/* 77f6:26c7: The dialog's cursor handler: the arrow. */
void w2d_cityDialogCursor(void);
/* 77f6:26d4: The dialog's pre and post handler: help page 9; on top again, it is drawn again, and shows the city
 * itself when it is no longer the side's. */
void w2d_cityDialogPrePost(int16_t message, const uint8_t *dialog, const uint8_t *state, const uint8_t *side);
/* 77f6:2760: The dialog's draw handler: nothing, w2d_drawCityDialog draws it. */
void w2d_cityDialogDraw(void);
/* 77f6:2765: The mouse on the dialog's strategic map: two pixels a square from 20, 20, kept on the map; the right
 * button passes the pixel. */
void w2d_cityDialogMapMouse(const uint8_t *event, int16_t button, const uint8_t *dialog, uint8_t *popup,
    const uint8_t *state, const uint8_t *view, const uint8_t *files);
/* 77f6:2a5b: Asks for the city's new name and tells the others about it, then shows its history. text is 16 bytes,
 * left 0. */
void w2d_promptRenameCity(const uint8_t *dialog, uint8_t *state, uint8_t *text);
/* 77f6:2ae1: Draws the dialog again when a site changed and the dialog is on top and shows sites. */
void w2d_refreshSiteDialog(int16_t site, const uint8_t *dialog);
/* 77f6:2b38: Tells what happened to the city the dialog shows: attacked, razed, pillaged, sacked or altered; for
 * another city only the map is drawn again. The original does not use the side. */
void w2d_tellCityLoss(int16_t city, int16_t what, const uint8_t *dialog);
/* 77f6:249d: The dialog's event handler: the help key, the buttons, and the mouse on its map and pictures. A press
 * notes its area and button in held (ds:0x8052), which a held button repeats on the map; the right button tells
 * about things. */
int16_t w2d_cityDialogEvent(uint8_t *event, uint8_t *held, const uint8_t *dialog, uint8_t *state,
    const uint8_t *files, const uint8_t *side, const uint8_t *tiles, uint8_t *popup, const uint8_t *view,
    const uint8_t *abilities, const uint8_t *ability_rects, uint8_t *work);

#endif
