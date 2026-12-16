#include "lane6_city_ops2.h"
#include "lane6_calls.h"

#include <string.h>

/* The city dialog's picture file (7204, WARLORD2.EXE 1.02). W3 0.10b: War3/Citydlg.cpp. */

enum { FILE_SIZE = 0x1f40, CACHE_PICTURE = 0, CACHE_HELD = 2 };

static void put_far(uint8_t *to, uint32_t value)
{
    l6_put(to, 0, (int)(value & 0xffff));
    l6_put(to, 2, (int)(value >> 16));
}

/* The file holds the entries of the pictures, texts between bars. The memory is allocated the first time. */
void w2c_loadCityOrSitePicture(int16_t picture, uint8_t *cache, uint8_t *handle, uint8_t *lock, uint8_t *text,
    uint8_t *path, uint8_t *error)
{
    if (l6_word(cache, CACHE_PICTURE) == picture) return;
    if (l6_word(cache, CACHE_HELD) == 0) {
        l6_put(cache, CACHE_HELD, 1);
        put_far(handle, W2C_CALL(w2c_l6CoMemAlloc)(FILE_SIZE, 0, 0x29d, 0));
    }
    put_far(lock, W2C_CALL(w2c_l6CoMemLock)(l6_long(handle, 0)));
    l6_put(cache, CACHE_PICTURE, picture);
    W2C_CALL(w2c_l6FormatTwo)(path, W2C_CALL(w2c_l6FileText)(0x16, (int16_t)(picture - 1)), L6_DS(0x5da0),
        L6_DS(0x5da0));
    int16_t file = W2C_CALL(w2c_l6CoOpen)(path, 2);
    if (file < 0) {
        W2C_CALL(w2c_l6FormatName)(error, W2C_CALL(w2c_l6CoErrText)(1, 0), path);
        W2C_CALL(w2c_l6CoFatal)(error);
    }
    W2C_CALL(w2c_l6CoReadFar)(file, l6_long(lock, 0), FILE_SIZE);
    W2C_CALL(w2c_l6CoClose)(file);
    for (int i = 0; i < FILE_SIZE; ++i) {
        if (text[i] == '|') text[i] = 0;
    }
    W2C_CALL(w2c_l6CoMemUnlock)(l6_long(handle, 0));
    memset(path, 0, 0x32);
    memset(error, 0, 0x32);
}

/* Finds "#number" in the file and takes the first three texts after it. */
void w2c_drawFramedCityPicture(int16_t picture, int16_t number, uint8_t *first, uint8_t *second, uint8_t *third,
    uint8_t *cache, uint8_t *handle, uint8_t *lock, uint8_t *text, uint8_t *path, uint8_t *error, uint8_t *key)
{
    w2c_loadCityOrSitePicture(picture, cache, handle, lock, text, path, error);
    put_far(lock, W2C_CALL(w2c_l6CoMemLock)(l6_long(handle, 0)));
    int found = 0;
    W2C_CALL(w2c_l6FormatWord)(key, L6_DS(0xffe), number);
    for (int i = 0; i < FILE_SIZE; ++i) {
        if (text[i] != '#' || W2C_CALL(w2c_l6CoStrcmp)(text + i + 1, key) != 0) continue;
        for (; i < FILE_SIZE; ++i) {
            if (text[i] != 0) continue;
            if (found == 0) W2C_CALL(w2c_l6CoStrcpy)(first, text + i + 1);
            else if (found == 1) W2C_CALL(w2c_l6CoStrcpy)(second, text + i + 1);
            else {
                W2C_CALL(w2c_l6CoStrcpy)(third, text + i + 1);
                break;
            }
            ++found;
        }
        break;
    }
    W2C_CALL(w2c_l6CoMemUnlock)(l6_long(handle, 0));
    memset(key, 0, 0x10);
}
