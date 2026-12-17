#include "dlane22_d.h"

/* The network 'everyone ready' handshake of Deluxe 2.2.4, segment bebe. ready is the table at ds:0xa584: a row of
   8 message bytes per player, set when that player has answered the message. */

enum { READY_COMMAND = 0x50, PACKET_BYTES = 4, ROW_BYTES = 8 };

static uint8_t *cell(uint8_t *ready, int16_t player, int16_t message)
{
    return ready + (uint16_t)(player * ROW_BYTES + message);
}

/* 2.2.4 bebe:0000: tells the other players this one reached `message`, then polls until every player has. */
void w2d_waitForPlayersReady(int16_t message, uint8_t *ready)
{
    uint32_t packet;
    int16_t mine = W2D_CALL(w2d_l22_d_myNumber)();
    int16_t players;
    int16_t i;
    uint8_t all;

    /* The packet is two words, this player's number then the message (little-endian, as on the original stack). */
    packet = (uint32_t)(uint16_t)mine | (uint32_t)(uint16_t)message << 16;
    W2D_CALL(w2d_l22_d_sendData)(READY_COMMAND, &packet, PACKET_BYTES);
    players = W2D_CALL(w2d_l22_d_playerCount)();
    do {
        all = 1;
        for (i = 0; i < players; i++) {
            if (*cell(ready, i, message) == 0) {
                all = 0;
                break;
            }
        }
        W2D_CALL(w2d_l22_d_pollEvents)();
        W2D_CALL(w2d_l22_d_commPoll)();
    } while (!all);
    for (i = 0; i < players; i++)
        *cell(ready, i, message) = 0;
}

/* 2.2.4 bebe:0087: another player answered `message`. */
void w2d_markPlayerReady(int16_t player, int16_t message, uint8_t *ready)
{
    *cell(ready, player, message) = 1;
}
