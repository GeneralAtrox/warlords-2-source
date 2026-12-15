/* Reading the Classic world's files into w2c_game: scenario files, the item
 * pool and saved games (moved from scenario_start.c unchanged). */
#include "game_world.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

static W2cGame *const g = &w2c_game;

static int16_t word(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | (uint16_t)p[1] << 8);
}

static W2cPoint point(const uint8_t *p)
{
    W2cPoint result;
    result.x = word(p);
    result.y = word(p + 2);
    return result;
}

int w2c_gameReadFile(const char *path, void *data, size_t length)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Cannot open %s\n", path);
        return 0;
    }
    int ok = fread(data, 1, length, f) == length && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    if (!ok)
        fprintf(stderr, "Incorrect file size for %s\n", path);
    return ok;
}

int w2c_gameReadScenarioFile(const char *prefix, const char *ext, void *data, size_t length)
{
    char path[512];
    if (strlen(prefix) + strlen(ext) >= sizeof(path)) {
        fputs("Scenario path too long\n", stderr);
        return 0;
    }
    strcpy(path, prefix);
    strcat(path, ext);
    return w2c_gameReadFile(path, data, length);
}

int w2c_gameReadItems(const char *prefix)
{
    char path[512];
    if (strlen(prefix) + 4 >= sizeof(path))
        return 0;
    strcpy(path, prefix);
    strcat(path, ".ITM");
    FILE *f = fopen(path, "rb");
    if (!f)
        return errno == ENOENT;
    g->item_pool_bytes = fread(g->item_pool, 1, sizeof(g->item_pool), f);
    int ok = g->item_pool_bytes > 0 && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    if (!ok)
        fprintf(stderr, "Invalid Classic item file: %s\n", path);
    return ok;
}

/* The loader embeds two length-prefixed files, or four for custom maps, before
 * the optional strategy data. Human battles need the final 56 opponent words
 * of each 1,068-byte player record. The first 956 bytes belong to AI orders. */
static int w2c_readSavedOpponents(FILE *f)
{
    int chunks = word(g->scenario + 0x120) ? 4 : 2;
    for (int i = 0; i < chunks; ++i) {
        uint8_t size[4];
        if (fread(size, 1, sizeof(size), f) != sizeof(size))
            return 0;
        uint32_t n = (uint32_t)size[0] | (uint32_t)size[1] << 8 | (uint32_t)size[2] << 16 |
                     (uint32_t)size[3] << 24;
        if (n > 65535 || fseek(f, (long)n, SEEK_CUR))
            return 0;
    }
    for (int player = 0; player < 8; ++player) {
        uint8_t opponents[112];
        if (fseek(f, 956L, SEEK_CUR) || fread(opponents, 1, sizeof(opponents), f) != sizeof(opponents))
            return 0;
        for (int k = 0; k < 7; ++k)
            for (int side = 0; side < 8; ++side)
                g->computer.player[player].opponent[k][side] = word(opponents + 2 * (8 * k + side));
    }
    return 1;
}

int w2c_gameReadSave(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Cannot open %s\n", path);
        return 0;
    }
    int ok = fseek(f, 84, SEEK_SET) == 0 && fread(g->scenario, 1, sizeof(g->scenario), f) == sizeof(g->scenario) &&
             fread(g->tiles, sizeof(*g->tiles), W2C_GAME_CELLS, f) == W2C_GAME_CELLS;
    uint8_t row[22];
    for (int i = 0; ok && i < 1000; ++i) {
        if (fread(row, 1, 22, f) != 22) {
            ok = 0;
            break;
        }
        W2cSelectedArmy *a = &g->armies[i];
        a->position = point(row);
        a->type = row[4];
        a->owner = row[5];
        a->base_movement = (int8_t)row[6];
        a->movement_points = (int8_t)row[7];
        a->strength = (int8_t)row[8];
        a->home_city = (int8_t)row[9];
        a->experience = (int8_t)row[10];
        a->upkeep = (int8_t)row[11];
        a->flags = (uint16_t)word(row + 12);
        a->orders = row[14];
        a->vector = row[15];
        a->arrival = row[16];
        a->reserved = row[17];
        a->destination = point(row + 18);
        if (i < word(g->scenario + 0x181) && a->owner != 255) {
            if ((a->owner > 7 && a->owner != 15) || a->type >= 29)
                ok = 0;
            if (!w2c_gameInMap(a->position, 0) &&
                !(a->position.y == -1 && (a->position.x == -1 || a->position.x == -2)))
                ok = 0;
        }
    }
    if (ok)
        ok = fread(g->overlay, 1, W2C_GAME_CELLS, f) == W2C_GAME_CELLS && fread(g->new_world.explored, 1, W2C_GAME_CELLS, f) == W2C_GAME_CELLS;
    if (ok)
        g->saved_opponent_records = w2c_readSavedOpponents(f);
    fclose(f);
    return ok;
}
