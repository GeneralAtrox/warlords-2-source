#ifndef WARLORDS2_CLASSIC_TRIUMPHS_DIALOG_H
#define WARLORDS2_CLASSIC_TRIUMPHS_DIALOG_H

#include <stdint.h>

/* The triumphs: what a side killed of each other side (6d51, WARLORD2.EXE 1.02). shown is ds:0x4422. */

/* 6d51:09eb: Opens the triumphs, at the side's own losses. */
void w2c_openTriumphsDialog(uint8_t *shown, const uint8_t *side, uint8_t *menu_locked);
/* 6d51:0a21: Draws the shields and the five numbers. */
void w2c_drawTriumphsDialog(int16_t whole, uint8_t *menu_locked, const uint8_t *shown, const uint8_t *scenario,
    uint8_t *work);
/* 6d51:0cfa: Shows the eight shields' buttons. */
void w2c_setTriumphsDialogLooks(const uint8_t *shown);
/* 6d51:0d33: Shows another side. */
void w2c_selectTriumphsSide(int16_t side, uint8_t *shown);
/* 6d51:0d49: Closes the triumphs. */
void w2c_closeTriumphsDialog(void);

#endif
