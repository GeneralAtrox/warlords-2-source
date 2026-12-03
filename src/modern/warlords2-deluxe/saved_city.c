#include "saved_city.h"
#include "saved_player.h"
#include "tutorial.h"
#include <stdlib.h>
#include <string.h>

int16_t w2d_savedWord(const uint8_t *data)
{
    uint16_t value = data[0] | ((uint16_t)data[1] << 8);
    return value <= 32767 ? (int16_t)value : (int16_t)((int32_t)value - 65536);
}

void w2d_freeSavedCitySession(W2DSavedCitySession *s)
{
    w2d_freeSavedPlayer(s->player);
    free(s->game.cities);
    free(s->game.movement_cities);
    free(s->map.armies);
    free(s->map.tiles);
    memset(s, 0, sizeof(*s));
}

int w2d_bindLocalPosition(W2DSavedCitySession *s, const char prefix[8])
{
    uint8_t *g = s->player->state;
    int16_t n = w2d_savedWord(g + 0x157b), count = w2d_savedWord(g + 0x181), side = w2d_savedWord(g + 0x110);
    if (n <= 0 || n > 100 || count < 0 || count > 1000 || side < 0 || side > 7 || w2d_savedWord(g + 0x135) < 1)
        return 0;
    s->game.cities = (W2DCityRecord *)malloc(n * sizeof(W2DCityRecord));
    s->game.movement_cities = (W2DCity *)malloc(n * sizeof(W2DCity));
    if (!s->game.cities || !s->game.movement_cities) return 0;
    memcpy(s->game.cities, g + 0x157d, n * sizeof(W2DCityRecord));
    for (int i = 0; i < n; ++i) {
        const uint8_t *c = s->game.cities[i].bytes;
        W2DCity *city = &s->game.movement_cities[i];
        city->position.x = w2d_savedWord(c);
        city->position.y = w2d_savedWord(c + 2);
        city->owner = (int8_t)c[21];
        if (city->position.x < 0 || city->position.x >= W2D_MAP_WIDTH - 1 || city->position.y < 0 ||
            city->position.y >= W2D_MAP_HEIGHT - 1 || (c[21] > 7 && c[21] != 15))
            return 0;
    }
    for (int i = 0; i < count; ++i) {
        W2DArmy *a = &s->map.armies[i];
        if (a->position.y >= 0 &&
            (a->position.x < 0 || a->position.x >= W2D_MAP_WIDTH || a->position.y >= W2D_MAP_HEIGHT))
            return 0;
    }
    for (int i = 0; i < 8; ++i) {
        s->levels[i] = w2d_savedWord(g + 0xd0 + 2 * i);
        s->game.gold[i] = w2d_savedWord(g + 0x185 + 20 * i);
    }
    s->game.city_count = n;
    s->map.army_count = count;
    s->turn = w2d_savedWord(g + 0x135);
    s->world.game = &s->game;
    s->world.map = &s->map;
    s->world.side = side;
    s->world.show_ui = 1;
    s->world.player_levels = s->levels;
    s->world.panel.city = -1;
    s->production.world = &s->world;
    s->production.capacity = 1000;
    s->production.items = g + 0xce9;
    s->production.roads = s->player->roads;
    s->production.strength_bonus = w2d_savedWord(g + 0xf0 + 2 * side);
    memcpy(s->scenario, prefix, 8);
    s->scenario[8] = 0;
    s->player->seed = 1;
    return 1;
}

/* After visibility, DOS reads two length-prefixed history files. The low word
 * of each 32-bit length is the file reader's 16-bit count. */
static int read_saved_plans(FILE *fp, W2DSavedPlayer *player)
{
    uint8_t length[4];
    for (int i=0; i<2; ++i) {
        if (fread(length,1,4,fp) != 4 || fseek(fp,(long)(uint16_t)w2d_savedWord(length),SEEK_CUR)) return 0;
    }
    W2DComputerPlan *plans = malloc(8*sizeof(*plans));
    if (!plans) return -1;
    if (fread(plans,sizeof(*plans),8,fp) != 8) {
        free(plans);
        return 0;
    }
    player->plans=plans;
    return 1;
}

int w2d_readSavedCitySession(FILE *fp, W2DSavedCitySession *s)
{
    uint8_t header[86];
    memset(s, 0, sizeof(*s));
    if (!fp || sizeof(W2DArmy) != 22 || fread(header, 1, sizeof(header), fp) != sizeof(header) ||
        (w2d_savedWord(header) != 0 && w2d_savedWord(header) != 1))
        return 0;
    s->player = (W2DSavedPlayer *)calloc(1, sizeof(W2DSavedPlayer));
    if (!s->player) return 0;
    uint8_t *g = s->player->state = (uint8_t *)malloc(12003);
    if (!g || fread(g, 1, 12003, fp) != 12003)
        goto invalid;
    s->map.tiles = (uint8_t *)malloc(34944u);
    s->map.armies = (W2DArmy *)malloc(1000u * sizeof(W2DArmy));
    if (!s->map.tiles || !s->map.armies)
        goto invalid;
    if (fread(s->map.tiles, 1, 34944u, fp) != 34944u ||
        fread(s->map.armies, sizeof(W2DArmy), 1000, fp) != 1000)
        goto invalid;
    s->player->roads = (uint8_t *)malloc(17472u);
    if (!s->player->roads) goto invalid;
    if (fread(s->player->roads, 1, 17472u, fp) != 17472u) {
        free(s->player->roads);
        s->player->roads = NULL;
    } else {
        s->player->visibility = (uint8_t *)malloc(17472u);
        if (!s->player->visibility) goto invalid;
        if (fread(s->player->visibility,1,17472u,fp) != 17472u) {
            free(s->player->visibility);
            s->player->visibility = NULL;
        } else if (read_saved_plans(fp,s->player) < 0) goto invalid;
    }
    if (!w2d_bindLocalPosition(s, (const char *)header + 2)) goto invalid;
    return 1;
invalid:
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
    w2d_tutorialProduction(s);
    return 1;
}
