#include "lane4_entries.h"
#include "in_game_lanes.h"

static W2cSidesRequest request;

void w2c_openInGameSidesDialog(int16_t from_game)
{
    request.pending = 1;
    request.from_game = from_game;
}

const W2cSidesRequest *w2c_sidesRequest(void)
{
    return &request;
}

void w2c_sidesRequestDone(void)
{
    request.pending = 0;
}
