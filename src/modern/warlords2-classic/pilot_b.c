#include "pilot_b.h"
#include "army_movement.h"

#define SITE_RECORD 0x1f
#define ARMY_RECORD 0x16
#define MAP_ROW 0xe0

static int16_t word_at(const uint8_t *p, unsigned at)
{
    return (int16_t)(p[at] | (p[at + 1] << 8));
}

/* 1.02 4c49:1016. Says which map edge a tile lies on (3 left, 0 top, 1 right, 2 bottom), else 0xffff. */
uint16_t w2c_mapEdgeSide(int16_t x, int16_t y)
{
    if (x == 0)
        return 3;
    if (y == 0)
        return 0;
    if (x == 0x6f)
        return 1;
    if (y == 0x9b)
        return 2;
    return 0xffff;
}

/* 1.02 4bed:0470. Clamps a map position to 0..0x6f by 0..0x9b in place. */
void w2c_clampMapPoint(int16_t *x, int16_t *y)
{
    if (*x < 1)
        *x = 0;
    if (*y < 1)
        *y = 0;
    if (*x > 0x6f)
        *x = 0x6f;
    if (*y > 0x9b)
        *y = 0x9b;
}

/* 1.02 6087:0600. Counts the type-1 sites before a site (at most 4), or -1 when the site is not in the list.
   site_count is the word at 0x080f, records the site records from 0x0829. */
int16_t w2c_siteRankBeforeSite(int16_t site, const uint8_t *site_count, const uint8_t *records)
{
    int16_t rank = 0;
    for (int16_t i = 0; word_at(site_count, 0) > i; ++i) {
        if (site == i)
            return rank;
        if (records[i * SITE_RECORD] == 1 && rank < 4)
            ++rank;
    }
    return -1;
}

/* 1.02 623c:1626. Totals the armies standing on a tile: how many, their summed strength byte, and how many
   are type 0x1c. army_count is the word at 0x0181, armies the 0x16-byte records. */
void w2c_armyTileTotals(int16_t x, int16_t y, int16_t *count, int16_t *strength, int16_t *heavies,
                        const uint8_t *army_count, const uint8_t *armies)
{
    *heavies = 0;
    *strength = 0;
    *count = 0;
    for (uint16_t n = (uint16_t)word_at(army_count, 0); n != 0;) {
        const uint8_t *a = armies + (uint16_t)(--n * ARMY_RECORD);
        if (word_at(a, 0) != x || word_at(a, 2) != y)
            continue;
        *count = (int16_t)(*count + 1);
        *strength = (int16_t)(*strength + (int8_t)a[8]);
        if (a[4] == 0x1c)
            *heavies = (int16_t)(*heavies + 1);
    }
}

/* 1.02 1b62:0928. Bubble-sorts up to eight army indices in place, highest signed type byte first. */
void w2c_sortArmiesByType(int16_t *list, const uint8_t *armies)
{
    int16_t used = 0;
    for (int16_t i = 0; i < 8; ++i)
        if (list[i] != -1)
            ++used;
    if (used <= 1)
        return;
    for (int16_t i = 0; used - 1 > i;) {
        int8_t here = (int8_t)armies[(uint16_t)(list[i] * ARMY_RECORD) + 4];
        int8_t next = (int8_t)armies[(uint16_t)(list[i + 1] * ARMY_RECORD) + 4];
        if (here < next) {
            int16_t kept = list[i];
            list[i] = list[i + 1];
            list[i + 1] = kept;
            i = 0;
        } else {
            ++i;
        }
    }
}

/* 1.02 513d:1104 (random_city_value). Gives 0..9 for a city: 9 unless its byte +0x15 is 0x0f, else 1d4-1
   shifted by four option words (0x02d6 +4, 0x02da +2, 0x02d8 -1, 0x02de -2) and clamped.
   options points at the data-segment bytes from 0x02d6. */
int16_t w2c_randomCityValue(W2cRandom *random, const uint8_t *cities, const uint8_t *options, int16_t city)
{
    if (cities[(uint16_t)(city * 0x41) + 0x15] != 0x0f)
        return 9;
    int16_t value = w2c_dice(random, 1, 4, -1);
    if (word_at(options, 0))
        value += 4;
    if (word_at(options, 4))
        value += 2;
    if (word_at(options, 2))
        value -= 1;
    if (word_at(options, 8))
        value -= 2;
    if (value >= 9)
        value = 9;
    if (value <= 0)
        value = 0;
    return value;
}

/* 1.02 513d:09b3. Writes a 2x2 block of terrain tile bytes for a terrain type at a map position
   (type 0..5 start at 0x62 + 2*type, 6 and up at 0x80 + 2*(type-6)); only the low byte of each tile word changes. */
void w2c_placeMapTileBlock(const int16_t *point, int16_t type, uint8_t *map)
{
    uint8_t base = (uint8_t)((type < 6 ? 0x62 : 0x80) + (type < 6 ? type : type - 6) * 2);
    unsigned at = (uint16_t)(point[1] * MAP_ROW + point[0] * 2);
    map[at] = base;
    map[at + 2] = (uint8_t)(base + 1);
    map[at + MAP_ROW] = (uint8_t)(base + 0x10);
    map[at + MAP_ROW + 2] = (uint8_t)(base + 0x11);
}

/* 1.02 6087:056d. Returns the site on a site-terrain (class 11) tile, or -1; also stores the site's type byte.
   A site that is not type 1 is refused (-1) when its tile's flag bit 0x40 is set. terrain_types is the table at
   0x0710, map the tile words, site_count the word at 0x080f, site_records the records from 0x0811. */
int16_t w2c_siteAtTileUnlessFlagged(int16_t x, int16_t y, int16_t *site_type, const uint8_t *terrain_types,
                                    const uint8_t *map, const uint8_t *site_count, const uint8_t *site_records)
{
    unsigned tile = (uint16_t)(y * MAP_ROW + x * 2);
    if (terrain_types[map[tile]] != 11)
        return -1;
    W2cSite sites[30] = {{{0, 0}, 0, 0, 0}};
    W2cArmyWorld world = {0};
    world.sites = sites;
    world.site_count = word_at(site_count, 0);
    for (int i = 0; i < world.site_count && i < 30; ++i) {
        sites[i].position.x = word_at(site_records, i * SITE_RECORD);
        sites[i].position.y = word_at(site_records, i * SITE_RECORD + 2);
    }
    int16_t site = w2c_siteAt(&world, (W2cPoint){x, y});
    if (site < 0)
        return -1;
    *site_type = (int8_t)site_records[site * SITE_RECORD + 0x18];
    if (*site_type != 1 && (map[tile + 1] & 0x40))
        return -1;
    return site;
}
