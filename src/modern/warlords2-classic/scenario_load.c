#include "scenario_load.h"
#include <stdio.h>
#include <string.h>

int w2c_scnWord(const W2cNewGame *game, int offset)
{
    const uint8_t *p = game->scenario_data + offset;
    return (int16_t)(p[0] | p[1] << 8);
}

void w2c_scnSetWord(W2cNewGame *game, int offset, int value)
{
    game->scenario_data[offset] = (uint8_t)value;
    game->scenario_data[offset + 1] = (uint8_t)(value >> 8);
}

static long file_size(const char *install, const char *folder, const char *ext, uint8_t *into, size_t max)
{
    char relative[64], path[600];
    snprintf(relative, sizeof(relative), "%s/%s.%s", folder, folder, ext);
    w2c_installPath(path, sizeof(path), install, relative);
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    long n = 0;
    if (into) n = (long)fread(into, 1, max, f);
    else if (!fseek(f, 0, SEEK_END)) n = ftell(f);
    fclose(f);
    return n;
}

int w2c_scnRead(const char *install, W2cNewGame *game)
{
    return file_size(install, game->record.scenario, "SCN", game->scenario_data, W2C_SCENARIO_BYTES) ==
           W2C_SCENARIO_BYTES;
}

int w2c_scnCheckMap(const char *install, const W2cNewGame *game)
{
    return file_size(install, game->record.scenario, "MAP", NULL, 0) >= 0x8880 &&
           file_size(install, game->record.scenario, "RD", NULL, 0) >= 0x4440;
}

int w2c_scnCityAt(const W2cNewGame *game, int x, int y)
{
    int count = w2c_scnWord(game, W2C_SCN_CITY_COUNT);
    for (int i = 0; i < count && i < 100; ++i) {
        int cx = w2c_scnWord(game, W2C_SCN_CITIES + i * 0x41), cy = w2c_scnWord(game, W2C_SCN_CITIES + 2 + i * 0x41);
        if ((cx == x || cx == x - 1) && (cy == y || cy == y - 1)) return i;
    }
    return -1;
}

void w2c_newGameEncodeSides(W2cNewGame *game)
{
    for (int i = 0; i < W2C_SIDES; ++i) {
        const W2cSideChoice *side = &game->sides[i];
        size_t n = strlen(side->name);
        memcpy(game->scenario_data + i * 0x14, side->name, (n < 19 ? n : 19) + 1);
        w2c_scnSetWord(game, 0xa0 + 2 * i, side->body);
        w2c_scnSetWord(game, 0xb0 + 2 * i, side->edge);
        w2c_scnSetWord(game, 0xc0 + 2 * i, side->level);
        w2c_scnSetWord(game, 0xd0 + 2 * i, side->controller);
        w2c_scnSetWord(game, 0xe0 + 2 * i, side->leader);
        w2c_scnSetWord(game, 0x137 + 2 * i, side->in_play);
    }
}

int w2c_writeOptions(const char *install, W2cSearchEdition edition, const int16_t *options)
{
    char path[600];
    uint8_t out[2 * W2C_OPTION_CAPACITY];
    int count = w2c_optionWordCount(edition);
    w2c_installPath(path, sizeof(path), install, "DATA/OPTIONS.DAT");
    for (int i = 0; i < count; ++i) {
        int index = w2c_optionIndex(edition, i);
        out[2 * i] = (uint8_t)options[index];
        out[2 * i + 1] = (uint8_t)((uint16_t)options[index] >> 8);
    }
    FILE *f = fopen(path, "r+b");
    if (!f) return 0;
    int ok = fwrite(out, 2, (size_t)count, f) == (size_t)count;
    return fclose(f) == 0 && ok;
}

int w2c_leaderCards(const char *install, int level)
{
    char relative[32], path[600];
    int n = 0;
    for (; n < 30; ++n) {
        snprintf(relative, sizeof(relative), "CARDS/%c%03d.DSC", "KLW"[level < 0 || level > 2 ? 0 : level], n);
        w2c_installPath(path, sizeof(path), install, relative);
        FILE *f = fopen(path, "rb");
        if (!f) break;
        fclose(f);
    }
    return n;
}
