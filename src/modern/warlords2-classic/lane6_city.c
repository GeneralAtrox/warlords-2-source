#include "lane6_city.h"
#include "lane6_calls.h"

/* The city dialog's modes and its map (7204 and 7087, WARLORD2.EXE 1.02). W3 0.10b: War3/Citydlg.cpp. */

static void show_mode(int mode, const uint8_t *state)
{
    W2C_CALL(w2c_l6CityDialog)((int16_t)mode, l6_word(state, L6_CD_X), l6_word(state, L6_CD_Y));
}

void w2c_switchCityDialogToInfoMode(const uint8_t *state)
{
    show_mode(0, state);
}

void w2c_switchCityDialogToSitesMode(const uint8_t *state)
{
    show_mode(4, state);
}

void w2c_switchCityDialogToProdMode(const uint8_t *state)
{
    show_mode(2, state);
}

void w2c_switchCityDialogToVectorMode(const uint8_t *state)
{
    show_mode(3, state);
}

void w2c_switchCityDialogToBuildMode(const uint8_t *state)
{
    show_mode(1, state);
}

void w2c_cancelRenameCity(const uint8_t *state)
{
    w2c_switchCityDialogToBuildMode(state);
}

void w2c_applyRenamedCity(const uint8_t *name, const uint8_t *state, uint8_t *cities)
{
    uint8_t *to = cities + L6_CITY_BYTES * l6_word(state, L6_CD_CITY) + L6_CITY_NAME;
    while ((*to++ = *name++) != 0) {
    }
    w2c_switchCityDialogToBuildMode(state);
}

/* "Rename City", "Type the new name for", "this city"; OK and Cancel go to 7204:204d and 7204:206f. */
void w2c_promptRenameCity(const uint8_t *state, const uint8_t *cities)
{
    const uint8_t *name = cities + L6_CITY_BYTES * l6_word(state, L6_CD_CITY) + L6_CITY_NAME;
    W2C_CALL(w2c_l6TextPrompt)(L6_DS(0x1003), L6_DS(0x100f), L6_DS(0x1025), name, 0x30640070u, 0x30640075u, 1, 0xf,
        0x80);
}

/* handle holds the picture's memory (ds:0x4484), released through the memory manager. */
void w2c_freeCachedCityPicture(uint8_t *picture, uint8_t **handle)
{
    l6_put(picture, 0, 0);
    l6_put(picture, 2, 0);
    w2c_blockFree(*handle);
}

/* tutorial is 3c04:0x12e: the tutorial word, and at +6 the flags of the help pages already shown. */
void w2c_closeCityDialog(uint8_t *tutorial)
{
    W2C_CALL(w2c_l6DialogClose)();
    W2C_CALL(w2c_l6RedrawGame)(1, 1, 1);
    if (l6_word(tutorial, 0) && !(tutorial[6] & 4)) {
        tutorial[6] |= 4;
        W2C_CALL(w2c_l6HelpPages)(W2C_CALL(w2c_l6FileText)(0x19, 2));
    }
}

void w2c_drawCityVectorStrategicMap(const uint8_t *state)
{
    int16_t mode = l6_word(state, L6_CD_MODE), city = l6_word(state, L6_CD_CITY);
    if (mode != 2 && mode != 3) return;
    if (mode == 3 && l6_word(state, L6_CD_ALL)) W2C_CALL(w2c_l6MapCities)(0, 0, city);
    else W2C_CALL(w2c_l6VectorLines)(0, 0, city, -2);
    W2C_CALL(w2c_l6ShowMap)(0, 0);
}

void w2c_drawCityStrategicMapMode(const uint8_t *state)
{
    int16_t city = l6_word(state, L6_CD_CITY);
    switch (l6_word(state, L6_CD_MODE)) {
    case 0:
    case 1:
        W2C_CALL(w2c_l6DrawMap)(1, 1, 0, 0);
        W2C_CALL(w2c_l6CityOnMap)(0, 0, city);
        W2C_CALL(w2c_l6ShowMap)(0, 0);
        break;
    case 2:
    case 3:
        w2c_drawCityVectorStrategicMap(state);
        break;
    case 4:
        W2C_CALL(w2c_l6CityOwners)(0, 0, city);
        W2C_CALL(w2c_l6ShowMap)(0, 0);
        break;
    default:
        break;
    }
}

void w2c_jumpToVectorTargetCity(const uint8_t *state, const uint8_t *cities)
{
    const uint8_t *city = cities + L6_CITY_BYTES * l6_word(state, L6_CD_CITY);
    W2C_CALL(w2c_l6CityDialog)(2, l6_word(city, L6_CITY_TARGET_X), l6_word(city, L6_CITY_TARGET_Y));
}

void w2c_jumpToVectorSourceCity(int16_t which, const uint8_t *state, const uint8_t *cities)
{
    uint64_t list;
    int16_t count;
    W2C_CALL(w2c_l6VectoringTo)(l6_word(state, L6_CD_CITY), &list, &count);
    if (which >= count) return;
    const uint8_t *city = cities + L6_CITY_BYTES * (int16_t)(list >> 16 * which);
    W2C_CALL(w2c_l6CityDialog)(2, l6_word(city, 0), l6_word(city, 2));
}

void w2c_redrawCityDialogSubpanel(const uint8_t *state, uint8_t *cities)
{
    uint8_t *city = cities + L6_CITY_BYTES * l6_word(state, L6_CD_CITY);
    l6_put(city, L6_CITY_VECTORING, 1);
    l6_put(city, L6_CITY_TARGET_X, -2);
    l6_put(city, L6_CITY_TARGET_Y, -1);
    W2C_CALL(w2c_l6MouseHide)();
    W2C_CALL(w2c_l6RestoreRect)(0, 0x28, 0, 0x32);
    W2C_CALL(w2c_l6CityInfo)(0);
    W2C_CALL(w2c_l6CityMap)();
    W2C_CALL(w2c_l6CityLooks)();
    W2C_CALL(w2c_l6MouseShow)();
}
