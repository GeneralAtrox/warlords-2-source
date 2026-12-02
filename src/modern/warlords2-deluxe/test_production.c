#include "saved_city.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x)                                                                                       \
    do {                                                                                               \
        if (!(x)) {                                                                                    \
            fprintf(stderr, "Production failed at line %d\n", __LINE__);                               \
            return 1;                                                                                  \
        }                                                                                              \
    } while (0)

static uint8_t game[12003], tiles[34944];
static W2DArmy armies[1000];
static void put(uint8_t *b, unsigned where, int16_t val)
{
    uint16_t u = (uint16_t)val;
    b[where] = (uint8_t)u;
    b[where + 1] = (uint8_t)(u >> 8);
}
int main(void)
{
    static W2DSavedCitySession s;
    uint8_t header[86] = {0};
    FILE *fp = tmpfile();
    CHECK(fp != NULL);
    CHECK(!w2d_readSavedCitySession(fp, &s));
    header[0] = 1;
    memcpy(header + 2, "SCENARIO", 8);
    put(game, 0x110, 3);
    put(game, 0x135, 6);
    put(game, 0x157b, 1);
    put(game, 0x185 + 60, 37);
    uint8_t *c = game + 0x157d;
    put(c, 0, 14);
    put(c, 2, 13);
    c[21] = 3;
    c[22] = 7;
    c[23] = 7;
    c[24] = 4;
    c[25] = 255;
    c[26] = 2;
    c[27] = 4;
    c[28] = 1;
    c[30] = 4;
    c[34] = 15;
    c[38] = 9;
    c[44] = 255;
    for (unsigned i = 0; i < 1000; ++i) {
        armies[i].owner = -1;
        armies[i].type = -1;
        armies[i].position.x = armies[i].position.y = -1;
    }
    rewind(fp);
    CHECK(fwrite(header, 1, sizeof(header), fp) == sizeof(header));
    CHECK(fwrite(game, 1, sizeof(game), fp) == sizeof(game));
    CHECK(fwrite(tiles, 1, sizeof(tiles), fp) == sizeof(tiles));
    CHECK(fwrite(armies, 22, 1000, fp) == 1000);
    rewind(fp);
    CHECK(w2d_readSavedCitySession(fp, &s));
    fclose(fp);
    CHECK(s.world.side == 3 && s.turn == 6 && s.game.gold[3] == 37 && !strcmp(s.scenario, "SCENARIO"));
    CHECK(!w2d_selectSavedCity(&s, 1) && w2d_selectSavedCity(&s, 0));
    CHECK(w2d_cityProductionInput(&s.production, 11, 7, 1));
    CHECK(s.world.panel.selected_slot == 7 && s.game.cities[0].bytes[45] == 2);
    CHECK(w2d_runLocalCityProduction(&s.production, 6) == 0 && s.game.cities[0].bytes[45] == 1);
    CHECK(w2d_runLocalCityProduction(&s.production, 7) == 1 && s.game.cities[0].bytes[45] == 2);
    CHECK(s.map.army_count == 1 && s.map.armies[0].position.x == 14 &&
          s.map.armies[0].position.y == 13);
    CHECK(s.map.armies[0].type == 7 && s.map.armies[0].movement == 15 &&
          s.map.armies[0].bytes8to11[3] == 4);
    CHECK(s.map.tiles[2 * (13 * 112 + 14) + 1] == 0x13 && s.game.gold[3] == 37);
    s.game.cities[0].bytes[49] = 1;
    CHECK(w2d_runLocalCityProduction(&s.production, 8) == -1 && s.game.cities[0].bytes[45] == 2);
    CHECK(w2d_cityProductionInput(&s.production, 9, 9, 1));
    CHECK(s.game.cities[0].bytes[49] == 0 && s.game.cities[0].bytes[51] == 255 &&
          s.game.cities[0].bytes[44] == 255);
    w2d_freeSavedCitySession(&s);
    return 0;
}
