#include "dlane11b.h"
#include "victory.h"
#include <string.h>

/* Deluxe 2.2.4 1762:21e9, 1762:227f and 1762:2318: the conquest senders. Each rolls its penalty, sends the
 * command with _xSendData (1def:0074) carrying side, city and penalty, then the sync tail (0x4a and 1def:01eb)
 * when the side to move (gs 0x110) is human and, in a network game, the session byte is set.
 * net is ds:0x783f (session byte, then the network byte), gs the game-state segment and work the six bytes the
 * original builds on its stack, cleared again before the return.
 * The live sender also delivers its command at once (the 0x51/0x52/0x53 receiver), which the original leaves to
 * the comm loopback inside 1def:01eb; that delivery is given a scratch city table with no production slots and no
 * map city, so only its report events reach the context, which ignores them. */

enum { L11B_CITIES = 100 };

typedef struct {
    uint8_t *work;
    int16_t side, city;
} L11BSend;

static void l11b_forward(void *context, W2DVictoryEvent kind, int16_t a, int16_t b)
{
    L11BSend *send = (L11BSend *)context;
    if (kind == W2D_VICTORY_COMMAND) {
        l11b_wr16(send->work, (uint16_t)send->side);
        l11b_wr16(send->work + 2, (uint16_t)send->city);
        l11b_wr16(send->work + 4, (uint16_t)b);
        W2D_CALL(w2d_l11_bSendData)(a, send->work, 6);
        memset(send->work, 0, 6);
    } else if (kind == W2D_VICTORY_COMMIT) {
        W2D_CALL(w2d_l11_bSendData)(0x4a, NULL, 0);
        W2D_CALL(w2d_l11_bCommUpdateAll)();
    }
}

typedef struct {
    W2DCityRecord cities[L11B_CITIES];
    W2DAssaultState game;
    W2DVictory v;
    int16_t levels[8];
    L11BSend send;
} L11BSender;

static W2DVictory *l11b_victory(L11BSender *s, int16_t side, int16_t city, const uint8_t *net, const uint8_t *gs,
                                uint32_t *seed, uint8_t *work)
{
    memset(s, 0, sizeof(*s));
    memset(s->cities, 0xff, sizeof(s->cities));
    for (int i = 0; i < 8; ++i)
        s->levels[i] = (int16_t)l11b_rd16(gs + 0xd0 + 2 * i);
    s->game.cities = s->cities;
    s->send.work = work;
    s->send.side = side;
    s->send.city = city;
    s->v.game = &s->game;
    s->v.seed = seed;
    s->v.player_levels = s->levels;
    s->v.side = (int16_t)l11b_rd16(gs + 0x110);
    s->v.network = net[1];
    s->v.show_ui = net[0];
    s->v.context = &s->send;
    s->v.event = l11b_forward;
    return &s->v;
}

void w2d_sendPillageOrderBlocks(int16_t side, int16_t city, const uint8_t *net, const uint8_t *gs, uint32_t *seed,
                                uint8_t *work)
{
    L11BSender s;
    w2d_sendPillageOrder(l11b_victory(&s, side, city, net, gs, seed, work), side, city);
}

void w2d_sendSackOrderBlocks(int16_t side, int16_t city, const uint8_t *net, const uint8_t *gs, uint32_t *seed,
                             uint8_t *work)
{
    L11BSender s;
    w2d_sendSackOrder(l11b_victory(&s, side, city, net, gs, seed, work), side, city);
}

void w2d_sendRazeOrderBlocks(int16_t side, int16_t city, int16_t captured, const uint8_t *net, const uint8_t *gs,
                             uint32_t *seed, uint8_t *work)
{
    L11BSender s;
    w2d_sendRazeOrder(l11b_victory(&s, side, city, net, gs, seed, work), side, city, captured);
}
