#include "fe_logic.h"

#include <string.h>

/* 7ee0:0efc inserts razing before intense combat. Keep the ten UI indices stable. */
int w2c_optionIndex(W2cSearchEdition edition, int word)
{
    if (edition != W2C_CLASSIC_111 || word < 6) return word;
    return word == 6 ? 10 : word - 1;
}

int w2c_optionWordCount(W2cSearchEdition edition)
{
    return edition == W2C_CLASSIC_111 ? 11 : 10;
}

void w2c_menuAreaRect(int16_t end_x, int16_t height, int16_t rect[4])
{
    rect[0] = 0;
    rect[1] = 0;
    rect[2] = end_x;
    rect[3] = (int16_t)(height + 2);
}

static int16_t count_of(const uint8_t *dat, size_t size)
{
    return dat && size >= 2 ? (int16_t)(dat[0] | dat[1] << 8) : 0;
}

int16_t w2c_udbIndex(const uint8_t *dat, size_t size, int16_t id, int16_t *index)
{
    *index = -1;
    int16_t count = count_of(dat, size);
    for (int16_t i = 0; i < count && 2 + (size_t)(i + 1) * W2C_UDB_RECORD <= size; ++i) {
        const uint8_t *r = dat + 2 + (size_t)i * W2C_UDB_RECORD;
        if ((int16_t)(r[0] | r[1] << 8) == id) {
            *index = i;
            return 1;
        }
    }
    return 0;
}

int16_t w2c_udbRecord(const uint8_t *dat, size_t size, int16_t id, uint8_t record[W2C_UDB_RECORD])
{
    int16_t count = count_of(dat, size);
    for (int16_t i = 0; i < count && 2 + (size_t)(i + 1) * W2C_UDB_RECORD <= size; ++i) {
        memcpy(record, dat + 2 + (size_t)i * W2C_UDB_RECORD, W2C_UDB_RECORD);
        if ((int16_t)(record[0] | record[1] << 8) == id) return 1;
    }
    return 0;
}
