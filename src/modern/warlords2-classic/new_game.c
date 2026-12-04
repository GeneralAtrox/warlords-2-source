#include "new_game.h"
#include <stdio.h>
#include <string.h>

static int word(const uint8_t *p) { return (int16_t)(p[0] | p[1] << 8); }

void w2c_newGameDecodeSides(W2cNewGame *game)
{
    const uint8_t *s = game->scenario_data;
    for (int i = 0; i < W2C_SIDES; ++i) {
        W2cSideChoice *side = &game->sides[i];
        memcpy(side->name, s + i * 0x14, 20);
        side->name[20] = 0;
        side->body = word(s + 0xa0 + 2 * i);
        side->edge = word(s + 0xb0 + 2 * i);
        side->level = word(s + 0xc0 + 2 * i);
        side->controller = word(s + 0xd0 + 2 * i);
        side->leader = word(s + 0xe0 + 2 * i);
        side->in_play = word(s + 0x137 + 2 * i);
    }
}

int w2c_newGameLoad(const char *install, W2cNewGame *game)
{
    char relative[64], path[600];
    snprintf(relative, sizeof(relative), "%s/%s.SCN", game->record.scenario, game->record.scenario);
    w2c_installPath(path, sizeof(path), install, relative);
    FILE *f = fopen(path, "rb");
    size_t n = f ? fread(game->scenario_data, 1, W2C_SCENARIO_BYTES, f) : 0;
    if (f) fclose(f);
    if (!n) return 0;
    /* 7bab:0194: sides the scenario lacks are named "Not used", level 3. */
    for (int i = 0; i < W2C_SIDES; ++i) {
        uint8_t *s = game->scenario_data;
        if (word(s + 0x137 + 2 * i)) continue;
        memcpy(s + i * 0x14, "Not used", 9);   /* strcpy: the rest of the 20 bytes stays */
        s[0xc0 + 2 * i] = 3;
        s[0xc1 + 2 * i] = 0;
    }
    w2c_newGameDecodeSides(game);
    game->all_computer = word(game->scenario_data + 0x116);  /* 3c04:0x116, read by 7ba0:041b */
    game->loaded = 1;
    return 1;
}
