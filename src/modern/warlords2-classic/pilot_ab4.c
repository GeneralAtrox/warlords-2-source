#include "pilot_ab4.h"

#include <string.h>

static uint16_t w16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void p16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

static uint8_t *cityRecord(uint8_t *cities, int16_t city)
{
    return cities + (uint16_t)(city * 0x41);
}

/* The four refresh calls every city-dialog change ends with (7087:0152..017d): 22bf:07a5 hides the mouse,
   54f6:07e4 redraws a region, the dialog redraws, 22bf:0757 shows the mouse again. */
static void refreshCityDialog(void)
{
    W2C_CALL(w2c_uiHideMouseBlocksab4)();
    W2C_CALL(w2c_uiRefreshRegionBlocksab4)(0, 0x28, 0, 0x32);
    W2C_CALL(w2c_cityDialogRefreshBlocksab4)(0);
    W2C_CALL(w2c_cityDialogMapBlocksab4)();
    W2C_CALL(w2c_cityDialogButtonsBlocksab4)();
    W2C_CALL(w2c_uiShowMouseBlocksab4)();
}

/* 6f8c:0bff (city_free_tile): tries the city's four tiles (offsets from ds:0xe54, 4 x words then 4 y words) and
   takes the first holding fewer than 8 armies. Otherwise, when nearby is set, rolls up to 20 tiles within one
   step of the city (dice 1d3-2 each way) until one has bit 4 of the tile's attribute byte clear. Returns 1 when
   a tile was found; *x and *y are written for every tile tried by the roll. */
int16_t w2c_cityFreeTileBlock(W2cRandom *r, int16_t city, int16_t nearby, int16_t *x, int16_t *y,
                              const uint8_t *cities, const uint8_t *deltas, const uint8_t *terrain)
{
    const uint8_t *c = cities + (uint16_t)(city * 0x41);
    int16_t counts[4];
    int16_t found = 0, tries = 0;

    for (int16_t i = 0; i < 4; i++) {
        int16_t tx = (int16_t)(w16(c, 0) + w16(deltas, (uint16_t)(i * 2)));
        int16_t ty = (int16_t)(w16(c, 2) + w16(deltas, (uint16_t)(8 + i * 2)));
        W2C_CALL(w2c_armiesAtTileBlocksab4)(tx, ty, &counts[i]);
        if (counts[i] < 8) {
            *x = tx;
            *y = ty;
            return 1;
        }
    }
    if (nearby == 0)
        return 0;
    while (found == 0 && tries < 0x14) {
        *x = (int16_t)(w16(c, 0) + W2C_ROLL(r, 1, 3, -2));
        *y = (int16_t)(w16(c, 2) + W2C_ROLL(r, 1, 3, -2));
        found = ((terrain[(uint16_t)((uint16_t)(*y * 0xe0) + (uint16_t)(*x * 2) + 1)] >> 4) & 1) == 0;
        tries++;
    }
    return found;
}

/* 7087:0000 (city slot of a unit type): the slot of the type in the city's four, or 0 when absent. */
static int16_t citySlotOfType(const uint8_t *cities, int16_t city, int16_t unit)
{
    int16_t slot = 0, i;
    for (i = 0; i < 4; i++) {
        if ((int8_t)cities[(uint16_t)(city * 0x41 + i + 0x16)] == unit)
            break;
        slot++;
    }
    return slot < 4 ? slot : 0;
}

/* 7087:00ff (FUN_7087_00ff): the chosen unit (ds:0xe9e) becomes the selected city's (ds:0xe98) current type
   (+0x2c of the record) and its build time (+0x30 of the slot's) the countdown, then the dialog redraws. */
void w2c_applyCityProductionChoiceBlock(uint8_t *cities, const uint8_t *selectedCity, const uint8_t *selectedUnit)
{
    int16_t city = (int16_t)w16(selectedCity, 0);
    int16_t slot = citySlotOfType(cities, city, (int16_t)w16(selectedUnit, 0));
    uint8_t *c = cityRecord(cities, city);

    c[0x2c] = (uint8_t)w16(selectedUnit, 0);
    c[0x2d] = c[(uint16_t)(slot + 0x1a)];
    refreshCityDialog();
}

/* 7087:0185 (FUN_7087_0185): clears the selected city's production: countdown 0, no vector, destination -1,
   no current type (and the selected unit -1), then the dialog redraws. */
void w2c_stopCityProductionBlock(uint8_t *cities, const uint8_t *selectedCity, uint8_t *selectedUnit)
{
    uint8_t *c = cityRecord(cities, (int16_t)w16(selectedCity, 0));

    c[0x2d] = 0;
    p16(c, 0x31, 0);
    p16(c, 0x33, 0xffff);
    p16(c, 0x35, 0xffff);
    p16(selectedUnit, 0, 0xffff);
    c[0x2c] = 0xff;
    refreshCityDialog();
}

/* 7087:0410 (cities_vectoring_to): writes the indices of the cities whose vector (+0x31 word set) points at the
   destination to sources and their number to *count. A destination of -2 or 100 and up asks for the cities of
   the current side vectoring to the standard (vector x -2); any other must be a city index in the block, and
   matches the vector point against that city's position. cities is the block at 3c04:0x157b. */
void w2c_citiesVectoringToBlock(int16_t destination, int16_t *sources, int16_t *count, const uint8_t *side,
                                const uint8_t *cities)
{
    const uint8_t *target;
    int16_t i;

    *count = 0;
    target = cities + 2 + (uint16_t)(destination >= 0 && destination < 100 ? destination * 0x41 : 0);
    for (i = 0; i < (int16_t)w16(cities, 0); i++) {
        const uint8_t *q = cities + 2 + (uint16_t)(i * 0x41);
        if (w16(q, 0x31) == 0)
            continue;
        if (destination == -2 || destination >= 100) {
            if ((int8_t)q[0x15] != (int16_t)w16(side, 0) || (int16_t)w16(q, 0x33) != -2)
                continue;
        } else if (w16(q, 0x33) != w16(target, 0) || w16(q, 0x35) != w16(target, 2)) {
            continue;
        }
        sources[(*count)++] = i;
    }
}

/* 7087:028b (FUN_7087_028b): a map click in the city dialog. A plain left click (button 1, no shift keys, ds:0xe94
   clear) on a city other than the selected one opens its dialog; on the selected one only the buttons redraw. Any
   other click, when the selected city is producing, finds the destination under the click (828e:0651) and either
   cancels the vector (the selected city itself), or sets it (unless 4 cities already vector there; a
   destination of 100 and up is the standard, vector -2,-2) and redraws the dialog. */
void w2c_handleCityDeliveryClickBlock(int16_t x, int16_t y, int16_t button, const uint8_t *keyFlags,
                                      const uint8_t *busy, const uint8_t *selectedCity, const uint8_t *side,
                                      uint8_t *cities)
{
    int16_t sources[100], count = 0, destination;
    uint8_t *own = cities + 2 + (uint16_t)((int16_t)w16(selectedCity, 0) * 0x41);

    if (button == 1 && (keyFlags[0] & 3) == 0 && w16(busy, 0) == 0) {
        destination = W2C_CALL(w2c_nearestCityBlocksab4)(x, y, (int16_t)w16(side, 0), 0);
        if (destination != (int16_t)w16(selectedCity, 0))
            W2C_CALL(w2c_cityDialogShowBlocksab4)(2, x, y);
        W2C_CALL(w2c_cityDialogButtonsBlocksab4)();
        return;
    }
    if ((int8_t)own[0x2d] <= 0)
        return;
    destination = W2C_CALL(w2c_deliveryDestinationBlocksab4)(x, y);
    w2c_citiesVectoringToBlock(destination, sources, &count, side, cities);
    if (destination == (int16_t)w16(selectedCity, 0)) {
        p16(own, 0x31, 0);
        p16(own, 0x33, 0xffff);
        p16(own, 0x35, 0xffff);
    } else if (count < 4) {
        p16(own, 0x31, 1);
        if (destination < 100) {
            const uint8_t *to = cities + 2 + (uint16_t)(destination * 0x41);
            p16(own, 0x33, w16(to, 0));
            p16(own, 0x35, w16(to, 2));
        } else {
            p16(own, 0x33, 0xfffe);
            p16(own, 0x35, 0xfffe);
        }
    } else {
        W2C_CALL(w2c_cityDialogButtonsBlocksab4)();
        return;
    }
    W2C_CALL(w2c_uiRefreshRegionBlocksab4)(0, 0x28, 0, 0x32);
    W2C_CALL(w2c_cityDialogRefreshBlocksab4)(0);
    W2C_CALL(w2c_cityDialogMapBlocksab4)();
    W2C_CALL(w2c_cityDialogButtonsBlocksab4)();
}

/* 7087:14ac (armytype_lookup): locks the army-type handle (ds:0xe88) into the far pointer ds:0x447c and copies the
   62-byte record whose first word is id (of 29) to out; nothing is copied when none matches. */
void w2c_armytypeLookupBlock(int16_t id, uint8_t *out, uint8_t **handle, uint8_t **pointer)
{
    int16_t i;
    *pointer = *handle;
    for (i = 0; i < 0x1d; i++) {
        if ((int16_t)w16(*pointer, (uint16_t)(i * 0x3e)) == id) {
            memcpy(out, *pointer + (uint16_t)(i * 0x3e), 0x3e);
            break;
        }
    }
}

/* 7715:0000 (build_army_move_flags): for each of the 29 army types copies six flag bytes of its type record (+0x36,
   +0x38, +0x3a, +0x3c, +0x30, +0x34) into the 6-byte rows at ds:0x45c4. */
void w2c_buildArmyMoveFlagsBlock(uint8_t *flags, uint8_t **handle, uint8_t **pointer)
{
    static const uint8_t fields[6] = {0x36, 0x38, 0x3a, 0x3c, 0x30, 0x34};
    uint8_t row[0x3e] = {0};
    int16_t i, j;

    for (i = 0; i < 0x1d; i++) {
        w2c_armytypeLookupBlock(i, row, handle, pointer);
        for (j = 0; j < 6; j++)
            flags[(uint16_t)(i * 6 + j)] = row[fields[j]];
    }
}

/* 7087:1299 (FUN_7087_1299): puts army-type record typeIndex into the city's production slot (id, +0x18, +0x1a,
   +0x16, +0x1c of the record), sets the city's defence tier (1 up to two slots, else 2) and takes the record's cost
   (word +0x1e) off the current side's gold (sides, word +0 of its 0x14-byte record at 3c04:0x185). */
void w2c_buyProductionTypeBlock(int16_t city, int16_t slot, int16_t typeIndex, uint8_t **handle,
                                uint8_t **pointer, uint8_t *cities, uint8_t *sides, const uint8_t *side)
{
    const uint8_t *rec;
    uint8_t *c = cityRecord(cities, city);
    uint8_t *s = c + (uint16_t)slot;
    int16_t used = 0, i;
    uint16_t gold;

    *pointer = *handle;
    rec = *pointer + (uint16_t)(typeIndex * 0x3e);
    s[0x16] = rec[0];
    s[0x1a] = rec[0x18];
    s[0x26] = rec[0x1a];
    s[0x1e] = rec[0x16];
    s[0x22] = rec[0x1c];
    for (i = 0; i < 4; i++)
        used += (int8_t)c[0x16 + i] >= 0;
    c[0x14] = used <= 2 ? 1 : 2;
    gold = w16(sides, (uint16_t)((int16_t)w16(side, 0) * 0x14));
    p16(sides, (uint16_t)((int16_t)w16(side, 0) * 0x14), (uint16_t)(gold - w16(rec, 0x1e)));
}

/* 7563:04f1 (hero_add_experience): for an army of type 0x1c, adds amount to the 6-bit experience in bits 2..7 of
   the hero's flag byte (3c04:0x5e3 + the army's byte +0xa); a total of 60 or more (unsigned) sets all of them. */
void w2c_addHeroExperienceBlock(const uint8_t *army, int16_t amount, uint8_t *heroFlags)
{
    uint8_t *flag;
    uint16_t total;

    if (army[4] != 0x1c)
        return;
    flag = heroFlags + (int16_t)(int8_t)army[0xa];
    total = (uint16_t)(((*flag >> 2) & 0x3f) + (uint16_t)amount);
    if (total >= 0x3c) {
        *flag = (uint8_t)((*flag & 3) | 0xf0);
    } else {
        *flag = (uint8_t)((*flag & 3) | (uint8_t)((total & 0x3f) << 2));
    }
}
