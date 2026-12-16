#ifndef WARLORDS2_CLASSIC_LANE8_A_H
#define WARLORDS2_CLASSIC_LANE8_A_H

#include <stdint.h>

/* Signposts, razing one's own city and the selected stack (540d, 649c and 1b62, WARLORD2.EXE 1.02) in block
 * form. Globals are blocks with the original byte layout; group is the selected stack's leader (ds:0x5e62). */

/* CURRENT.SGN: a count word, then 0x68-byte records (x, y, line 1 at 4, line 2 at 0x36). posts is ds:0x3f96:
 * the far address of the first record, the record being edited, the file's length and its memory's far address.
 * file is what the file holds, at that memory. */
/* 540d:01a4: opens the signpost dialog for the signpost under the selected stack. */
void w2c_openSignpostDialog(uint8_t **group, const uint8_t *tiles, const uint8_t *classes, uint8_t *posts,
    const uint8_t *file, uint8_t *menuLocked);
/* 540d:02d7: draws the dialog (title and prompt unless linesOnly) and the record's two lines. records is the
 * first record (through ds:0x3f96), index the record being edited (ds:0x3f9a). */
void w2c_drawSignpostDialog(int16_t linesOnly, const uint8_t *records, const uint8_t *index);
/* 540d:03dd and 540d:0432: lets the player type line 1 (and then line 2), or line 2. */
void w2c_editSignpostLine1(uint8_t *records, const uint8_t *index);
void w2c_editSignpostLine2(uint8_t *records, const uint8_t *index);
/* 540d:0486: writes the signposts back to CURRENT.SGN and closes the dialog. saved is ds:0x3f9c: the length
 * and the memory's far address. */
void w2c_saveCurrentSignpostsFile(const uint8_t *saved);

/* city is ds:0xe98 (the city dialog's city, x and y); raze is ds:0x4120 (y, x, and whether the order came
 * without the city dialog); names are the cities' names at 3c04:0x1581, 0x41 bytes apart. */
/* 649c:0000: asks whether to raze the city. work is the caller's 0x50-byte text, left zero. */
void w2c_confirmRazeOwnedCity(const uint8_t *city, uint8_t *raze, const uint8_t *names, uint8_t *work);
/* 649c:0061: razes it; the side's diplomacy score (3c04:0x10e3) takes 25 to 49 points. */
void w2c_executeRazeOwnedCity(const uint8_t *city, const uint8_t *raze, const uint8_t *side, uint8_t *scores);
/* 649c:00d3: goes back to the city dialog, or to the game. noDialog is ds:0x4124. */
void w2c_cancelRazeOwnedCity(const uint8_t *city, const uint8_t *noDialog);
/* 649c:00fe: turns the city at x, y to ruins and redraws the map; says so when there is no city dialog. */
void w2c_convertOwnedCityToRuins(int16_t x, int16_t y, const uint8_t *noDialog, const uint8_t *names,
    uint8_t *work);

/* 1b62:0405: a left click on the tactical map. first is the first stack listed at the tile (ds:0x5e1e);
 * clicks is ds:0x2bdc (the previous click's ticks, then this one's); state is ds:0x1172 (busy at 0, moved at 6);
 * scenario is 3c04:0x110 to 0x177; deltas ds:0x2b4c (eight x then eight y steps); owners 3c04:0x1592. */
void w2c_handleTacticalMapClick(uint8_t **group, uint8_t **first, uint8_t *clicks, uint8_t *state,
    uint8_t *scenario, const uint8_t *deltas, const uint8_t *owners, const uint8_t *tiles, const uint8_t *classes);
/* 1b62:06bf: asks before disbanding. panel is ds:0x2bda (whether the stack panel lists the group), count
 * ds:0x5dfe and list ds:0x5e3e (eight far army addresses); armies 2e1d:0x8880. work: 0x32 bytes, left zero. */
void w2c_confirmDisbandSelectedStack(uint8_t **group, const uint8_t *panel, const uint8_t *count,
    const uint8_t *list, const uint8_t *armies, uint8_t *work);
/* 1b62:075a: Cancel, back to the game. */
void w2c_cancelDisbandSelectedStack(void);
/* 1b62:076a: disbands; a quest hero (3c04:0x1103, 12 bytes a side) loses its quest. selected is ds:0x5e5e. */
void w2c_executeDisbandSelectedStack(uint8_t **group, uint8_t *selected, uint8_t *panel, const uint8_t *list,
    uint8_t *armies, const uint8_t *side, uint8_t *quests);
/* 1b62:08b3: nothing selected any more (group is the 4-byte far address). */
void w2c_deselectCurrentStack(int16_t redraw, int16_t beacon, uint8_t *group, const uint8_t *side,
    const uint8_t *computer);

#endif
