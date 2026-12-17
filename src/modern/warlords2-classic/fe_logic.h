#ifndef WARLORDS2_CLASSIC_FE_LOGIC_H
#define WARLORDS2_CLASSIC_FE_LOGIC_H

#include "search.h"
#include <stddef.h>
#include <stdint.h>

/* Front-end rules with no screen of their own, shared by WAR2 and the
 * comparison library. */

int w2c_optionIndex(W2cSearchEdition edition, int word);
int w2c_optionWordCount(W2cSearchEdition edition);

/* 7ae8:0341: the menu bar's hit rectangle {0, 0, end_x, height + 2} (DS
 * 0x4c52 and 0x4c50), as x, y, w, h. */
void w2c_menuAreaRect(int16_t end_x, int16_t height, int16_t rect[4]);

/* UDB\UDB.DAT, the Menu Shortcuts list: a count word, then 0x44-byte
 * records {id, name[50], rectangle in MENUBUTT.PCK at +0x34, a smaller one
 * at +0x3c}. UDB\UDB.CUR holds the four chosen ids. */
enum { W2C_UDB_RECORD = 0x44, W2C_SHORTCUTS = 4 };

typedef struct {
    int16_t ids[W2C_SHORTCUTS];      /* ds:0x3fa2, 0 for none */
    int16_t index[W2C_SHORTCUTS];    /* ds:0x3faa, -1 when not in UDB.DAT */
} W2cShortcuts;

/* 545c:0579 on the file's bytes: *index is the record holding id, or -1;
 * returns 1 when found. A record cut short by the file's end is not read. */
int16_t w2c_udbIndex(const uint8_t *dat, size_t size, int16_t id, int16_t *index);
/* 545c:050b: copies id's record into record and returns 1; when id is not
 * there record keeps the last record read and 0 is returned. */
int16_t w2c_udbRecord(const uint8_t *dat, size_t size, int16_t id, uint8_t record[W2C_UDB_RECORD]);

#endif
