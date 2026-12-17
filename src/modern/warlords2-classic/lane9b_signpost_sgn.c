#include "lane9b_signpost_sgn.h"
#include "lane9b_calls.h"
#include <string.h>

enum { PATH_BYTES = 0x50, RECORD_BYTES = 0x68, COUNT_AT = 0xba, WORK_BYTES = 0xbc };
enum { RECORD_X = 0, RECORD_Y = 2, LINE1_AT = 4, LINE2_AT = 0x36, COUNT_BYTES = 2 };
enum { OPEN_READ = 2, OPEN_WRITE = 9, COPY_PATH_BYTES = 0x28 };

#define CURRENT_PATH L8A_DS(0x3b2)     /* "current.sgn" */
#define NO_LINE1 L8A_DS(0x3be)         /* "" */
#define NO_LINE2 L8A_DS(0x3bf)         /* "" */
#define EMPTY_LINE1 L8A_DS(0x3c0)      /* "" */
#define EMPTY_LINE2 L8A_DS(0x3c1)      /* "" */
#define POSITION_FORMAT L8A_DS(0x3c2)  /* "%d, %d" */
#define SCENARIO_FORMAT L8A_DS(0x3c9)  /* "%s\%s.sgn" */
#define SCENARIO_NAME L8A_DS(0x5da0)   /* the scenario's file name */
#define CURRENT_COPY L8A_DS(0x3d3)     /* "current.sgn" */

void w2c_readCurrentSignpostLines(int16_t x, int16_t y, uint8_t *line1, uint8_t *line2, uint8_t *work)
{
    uint8_t *const record = work + PATH_BYTES;
    int16_t found = 0;
    W2C_CALL(w2c_l4FormatTurnWord)(work, CURRENT_PATH, 0, 0);
    const int16_t file = W2C_CALL(w2c_l4OpenPath)(work, OPEN_READ);
    if (file >= 0) {
        W2C_CALL(w2c_l4ReadInto)(file, work + COUNT_AT, COUNT_BYTES);
        int16_t next = 0;
        do {
            W2C_CALL(w2c_l4ReadInto)(file, record, RECORD_BYTES);
            if (l4_word(record, RECORD_X) == x && l4_word(record, RECORD_Y) == y)
                found = 1;
            ++next;
        } while (!found && next < l4_word(work, COUNT_AT));
        W2C_CALL(w2c_l4Close)(file);
        if (found) {
            W2C_CALL(w2c_l6CoStrcpy)(line1, record + LINE1_AT);
            W2C_CALL(w2c_l6CoStrcpy)(line2, record + LINE2_AT);
        } else {
            W2C_CALL(w2c_l4StrCopy)(line1, NO_LINE1);
            W2C_CALL(w2c_l4StrCopy)(line2, NO_LINE2);
        }
        if (W2C_CALL(w2c_l9bStrcmpText)(line1, EMPTY_LINE1) == 0 && W2C_CALL(w2c_l9bStrcmpText)(line2, EMPTY_LINE2) == 0)
            W2C_CALL(w2c_l4FormatTurnWord)(line1, POSITION_FORMAT, x, y);
    }
    memset(work, 0, WORK_BYTES);
}

void w2c_copyScenarioSignpostsToCurrent(uint8_t *work)
{
    W2C_CALL(w2c_l4FormatTwo)(work, SCENARIO_FORMAT, SCENARIO_NAME, SCENARIO_NAME);
    const int16_t from = W2C_CALL(w2c_l4OpenPath)(work, OPEN_READ);
    if (from >= 0) {
        const int16_t size = (int16_t)W2C_CALL(w2c_l4FileLength)(from);
        const uint32_t memory = W2C_CALL(w2c_l4Alloc)(size);
        if (memory != 0) {
            W2C_CALL(w2c_l4ReadAt)(from, memory, size);
            W2C_CALL(w2c_l4Close)(from);
            const int16_t to = W2C_CALL(w2c_l4Open)(CURRENT_COPY, OPEN_WRITE);
            if (to >= 0) {
                W2C_CALL(w2c_l4WriteAt)(to, memory, size);
                W2C_CALL(w2c_l4Close)(to);
                W2C_CALL(w2c_l4Free)(memory);
            }
        }
    }
    memset(work, 0, COPY_PATH_BYTES);
}