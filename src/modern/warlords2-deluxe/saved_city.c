#include "saved_city.h"
#include <stdlib.h>
#include <string.h>

static int16_t word(const uint8_t *data)
{
    uint16_t value = data[0] | ((uint16_t)data[1] << 8);
    return value <= 32767 ? (int16_t)value : (int16_t)((int32_t)value - 65536);
}

void w2d_freeSavedCitySession(W2DSavedCitySession *s)
{
    free(s->game.cities);
    free(s->game.movement_cities);
    free(s->map.armies);
    free(s->map.tiles);
    memset(s, 0, sizeof(*s));
}

int w2d_readSavedCitySession(FILE *fp, W2DSavedCitySession *s)
{
    uint8_t header[86];
    uint8_t *g = NULL;
    memset(s, 0, sizeof(*s));
    if (!fp || sizeof(W2DArmy) != 22 || fread(header, 1, sizeof(header), fp) != sizeof(header) ||
        (word(header) != 0 && word(header) != 1))
        return 0;
    g = (uint8_t *)malloc(12003);
    if (!g || fread(g, 1, 12003, fp) != 12003)
        goto invalid;
    int16_t n = word(g + 0x157b), count = word(g + 0x181), side = word(g + 0x110);
    if (n <= 0 || n > 100 || count < 0 || count > 1000 || side < 0 || side > 7 || word(g + 0x135) < 1)
        goto invalid;
    s->game.cities = (W2DCityRecord *)malloc(n * sizeof(W2DCityRecord));
    s->game.movement_cities = (W2DCity *)malloc(n * sizeof(W2DCity));
    s->map.tiles = (uint8_t *)malloc(34944u);
    s->map.armies = (W2DArmy *)malloc(1000u * sizeof(W2DArmy));
    if (!s->game.cities || !s->game.movement_cities || !s->map.tiles || !s->map.armies)
        goto invalid;
    if (fread(s->map.tiles, 1, 34944u, fp) != 34944u ||
        fread(s->map.armies, sizeof(W2DArmy), 1000, fp) != 1000)
        goto invalid;
    memcpy(s->game.cities, g + 0x157d, n * sizeof(W2DCityRecord));
    for (int i = 0; i < n; ++i) {
        const uint8_t *c = s->game.cities[i].bytes;
        W2DCity *city = &s->game.movement_cities[i];
        city->position.x = word(c);
        city->position.y = word(c + 2);
        city->owner = (int8_t)c[21];
        if (city->position.x < 0 || city->position.x >= W2D_MAP_WIDTH - 1 || city->position.y < 0 ||
            city->position.y >= W2D_MAP_HEIGHT - 1 || (c[21] > 7 && c[21] != 15))
            goto invalid;
    }
    for (int i = 0; i < count; ++i) {
        W2DArmy *a = &s->map.armies[i];
        if (a->position.y >= 0 &&
            (a->position.x < 0 || a->position.x >= W2D_MAP_WIDTH || a->position.y >= W2D_MAP_HEIGHT))
            goto invalid;
    }
    for (int i = 0; i < 8; ++i) {
        s->levels[i] = word(g + 0xd0 + 2 * i);
        s->game.gold[i] = word(g + 0x185 + 20 * i);
    }
    s->game.city_count = n;
    s->map.army_count = count;
    s->turn = word(g + 0x135);
    s->world.game = &s->game;
    s->world.map = &s->map;
    s->world.side = side;
    s->world.show_ui = 1;
    s->world.player_levels = s->levels;
    s->world.panel.city = -1;
    s->production.world = &s->world;
    s->production.capacity = 1000;
    s->production.strength_bonus = word(g + 0xf0 + 2 * side);
    /* Header bytes 2..9 are the eight-character scenario resource prefix. */
    memcpy(s->scenario, header + 2, 8);
    s->scenario[8] = 0;
    free(g);
    return 1;
invalid:
    free(g);
    w2d_freeSavedCitySession(s);
    return 0;
}

int w2d_openSavedCitySession(const char *path, W2DSavedCitySession *s)
{
    FILE *fp = fopen(path, "rb");
    int result = w2d_readSavedCitySession(fp, s);
    if (fp)
        fclose(fp);
    return result;
}

int w2d_selectSavedCity(W2DSavedCitySession *s, int16_t index)
{
    if (index < 0 || index >= s->game.city_count || s->game.cities[index].bytes[21] != s->world.side)
        return 0;
    s->world.city = index;
    w2d_openOccupiedProduction(&s->world);
    return 1;
}
