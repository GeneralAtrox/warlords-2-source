#include "new_game.h"
#include "new_world.h"
#include "scenario_load.h"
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

void w2c_newGameAdopt(W2cNewGame *game)
{
    w2c_newGameDecodeSides(game);
    game->all_computer = word(game->scenario_data + 0x116);  /* 3c04:0x116, read by 7ba0:041b */
    game->loaded = 1;
}

int w2c_newGameLoad(const char *install, W2cNewGame *game)
{
    if (!w2c_scnRead(install, game)) return 0;
    w2c_prepareScenarioData(game->scenario_data);
    w2c_newGameAdopt(game);
    return 1;
}
