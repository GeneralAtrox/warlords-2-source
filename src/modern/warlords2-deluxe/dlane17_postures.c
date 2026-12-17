#include "dlane17.h"
#include "dlane16_terrain.h"
#include "dlane12_c.h"
#include "computer_cities.h"

/* The live turn combines 7582:0000 with a later garrison pass. Run the
   count and posture part on a session with garrison processing disabled.
   Bit 2 is an input only, preserved in the original caller's plan. */
void w2d_evaluateCityPostures(int16_t side, uint8_t *state, const uint8_t *traits,
    uint8_t *tiles, uint8_t *plan, const uint8_t *routes)
{
    int16_t previous = rmWord(state + 0x110);
    int16_t hidden = rmWord(state + 0x124);
    int16_t count = rmWord(state + 0x157b);
    W2DSavedCitySession *session;
    W2DSavedPlayer *player;
    uint8_t *working;

    /* DOS clears visibility bit 0 independently of the flyer bit 1. */
    w2d_updateHiddenStatus(&hidden, &count, plan);
    rmPutWord(state + 0x110, side);
    session = w2d_l12_c_open(state, plan, traits, 1);
    rmPutWord(state + 0x110, previous);
    player = session->player;
    player->turn_dialog = W2D_COMPUTER_STANDING_ORDERS;
    player->finder.table.tile_classes = (const int8_t *)(state + 0x710);
    session->map.finder = &player->finder;
    session->map.tiles = tiles;
    memcpy(player->city_routes, routes, sizeof player->city_routes);

    working = player->plans[side].bytes;
    for (int i = 0; i < count; ++i)
        working[0x11e + i] |= 4;
    rmPutWord(state + 0x124, 0);
    w2d_evaluateComputerCities(session);
    rmPutWord(state + 0x124, hidden);
    for (int i = 0; i < count; ++i)
        working[0x11e + i] = (uint8_t)((working[0x11e + i] & 0xfb) | (plan[0x11e + i] & 4));
    w2d_l12_c_close(plan);
}
