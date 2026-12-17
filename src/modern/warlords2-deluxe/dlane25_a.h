#ifndef WARLORDS2_DELUXE_DLANE25_A_H
#define WARLORDS2_DELUXE_DLANE25_A_H

#include <stdint.h>

#include "dlane25_a_calls.h"

/* Lane 25 group a (research/check-specs-deluxe-lane25a.tsv): the rankings dialog's handlers (segment b743) and
   the user-defined buttons dialog (segment b8b3) of Deluxe 2.2.4. Each routine takes the original's globals as
   blocks in the original byte layout; the original callees are bound through dlane25_a_calls.c.
   slots is ds:0x9c00, the four buttons' command numbers (0..20, negative for none) kept in UDB.CUR; current is
   ds:0x2f94, the slot being edited; rects is ds:0x2f84, each slot's x and y in the dialog. UDB.DAT holds a count
   word and then 0x44-byte records, each with its text at +2. */

#define L25A_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L25A_DATA(offset) L25A_FAR(0x4573, offset)

enum { L25A_SLOTS = 4, L25A_RECORD = 0x44, L25A_TEXT = 2 };

/* dlane25_a_dialog.c */
void w2d_rankingsCursor(void);
void w2d_rankingsPrePost(int16_t phase);
void w2d_rankingsDrawStub(void);
void w2d_openUserButtons(void);
void w2d_userButtonsSetButtons(const int16_t *slots, const int16_t *current);
int16_t w2d_userButtonsEvent(int16_t *event);
void w2d_userButtonsCursor(void);
void w2d_userButtonsPrePost(int16_t phase);
void w2d_userButtonsDrawStub(void);
void w2d_closeUserButtons(void);
void w2d_setUserButtonCommand(int16_t command, int16_t *slots, const int16_t *current);
void w2d_runUserButton(int16_t slot, const int16_t *slots, const int16_t *city);
void w2d_selectUserButtonSlot(int16_t slot, const int16_t *rects, int16_t *current);

/* dlane25_a_draw.c */
void w2d_drawUserButtonsDialog(int16_t keep, uint8_t *record, const int16_t *slots, const int16_t *rects,
    const int16_t *current);
void w2d_initUserButtons(void);
void w2d_drawUserButtons(const int16_t *slots);
void w2d_userButtonText(int16_t slot, uint8_t *record, const int16_t *slots, uint8_t *text);
void w2d_loadUserButtons(int16_t *slots);
void w2d_saveUserButtons(const int16_t *slots);
uint8_t w2d_readUserButtonRecord(int16_t index, uint8_t *record);

#endif
