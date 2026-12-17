#include "dlane19_a.h"

/* Diplomacy rules of Deluxe 2.2.4 (overlay segment 7d9b). Game state 3ba8: the side to move 0x110, active sides
   0x137, reputation words 0x10e3, relations 0x153b (8x8 bytes, row = from side: bits 0-1 the current standing, 2-3
   the requested one). */

#define FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))

enum { SIDES = 8, GAME_SEGMENT = 0x3ba8, NAME_SIZE = 20 };
enum { SIDE_TO_MOVE = 0x110, MESSAGES = 0x159, ACTIVE = 0x137, REPUTATION = 0x10e3, RELATIONS = 0x153b };
enum { WAR = 2, PEACE = 0, EVENT_WAR = 9, EVENT_PEACE = 10, NEWS_GROUP = 0x70, MESSAGE_KIND = 0x14 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static int16_t reputation(const uint8_t *game, int16_t side)
{
    return rd16(game, (uint16_t)(REPUTATION + 2 * side));
}

/* 2.2.4 7d9b:0a42: the active sides, by reputation (lowest first), and the slots they take among eight. */
void w2d_arrangeSidesByReputation(int16_t *count, int16_t *order, int16_t *slots, const uint8_t *game)
{
    static const int16_t spread[SIDES][SIDES] = {
        { 0 },
        { 0, 7 },
        { 0, 3, 7 },
        { 0, 1, 5, 7 },
        { 0, 1, 3, 5, 7 },
        { 0, 1, 3, 5, 6, 7 },
        { 0, 1, 3, 4, 5, 6, 7 },
        { 0, 1, 2, 3, 4, 5, 6, 7 },
    };
    int16_t found = 0;
    for (int16_t side = 0; side < SIDES; ++side) {
        if (rd16(game, (uint16_t)(ACTIVE + 2 * side)))
            order[found++] = side;
    }
    *count = found;
    for (int16_t i = 1; i < *count; ++i) {
        for (int16_t j = i; j > 0 && reputation(game, order[j]) < reputation(game, order[j - 1]); --j) {
            const int16_t swap = order[j];
            order[j] = order[j - 1];
            order[j - 1] = swap;
        }
    }
    if (*count < 1 || *count > SIDES)
        return;
    for (int16_t i = 0; i < *count; ++i)
        slots[i] = spread[*count - 1][i];
}

static void set_current(uint8_t *relation, int16_t standing)
{
    *relation = (uint8_t)((*relation & 0xfc) | (standing & 3));
}

static int16_t current(uint8_t relation)
{
    return (int16_t)(relation & 3);
}

static int16_t requested(uint8_t relation)
{
    return (int16_t)(relation >> 2 & 3);
}

/* The news of a new war or peace, shown when the computer acts with messages on. */
static void announce(uint8_t *game, const int16_t *strings, uint8_t *text, int16_t side, int16_t other, int16_t kind)
{
    W2D_CALL(w2d_l19_a_addEvent)(side, kind, side, other, 0);
    if (!rd16(game, MESSAGES) || !W2D_CALL(w2d_l19_a_computerActing)())
        return;
    const uint32_t format = W2D_CALL(w2d_l19_a_stringText)(*strings, NEWS_GROUP, kind == EVENT_WAR ? 1 : 0);
    W2D_CALL(w2d_l19_a_format)(text, format, FAR(GAME_SEGMENT, other * NAME_SIZE));
    W2D_CALL(w2d_l19_a_message)(text, MESSAGE_KIND, rd16(game, SIDE_TO_MOVE));
}

/* 2.2.4 7d9b:0d6b: the side to move's requests take effect. A raised request becomes the standing both ways (and
   raises the other side's request to match); a lowered one does too unless the other side asks for more. */
void w2d_checkTurnDiplomacy(uint8_t *game, const int16_t *strings, uint8_t *text)
{
    const int16_t side = rd16(game, SIDE_TO_MOVE);
    for (int16_t other = 0; other < SIDES; ++other) {
        if (other == side)
            continue;
        uint8_t *out = game + (uint16_t)(RELATIONS + SIDES * side + other);
        uint8_t *back = game + (uint16_t)(RELATIONS + SIDES * other + side);
        if (current(*out) == requested(*out))
            continue;
        if (current(*out) < requested(*out)) {
            set_current(out, requested(*out));
            set_current(back, requested(*out));
            if (requested(*back) < current(*back))
                *back = (uint8_t)((*back & 0xf3) | current(*back) << 2);
            if (requested(*out) == WAR)
                announce(game, strings, text, side, other, EVENT_WAR);
        } else {
            if (requested(*back) > requested(*out))
                continue;
            set_current(out, requested(*out));
            set_current(back, requested(*out));
            if (requested(*out) == PEACE)
                announce(game, strings, text, side, other, EVENT_PEACE);
        }
    }
}
