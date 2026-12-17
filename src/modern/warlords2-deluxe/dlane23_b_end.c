#include "dlane23_b.h"

#include <string.h>

/* The end-of-game check run after each turn (Deluxe 2.2.4, segment 91a2). game is the game-state segment 3ba8:
   city count 0x157b and 65-byte city records from 0x157d (x, y), tile classes 0x710, the won flag 0x15b and the
   surrender flag 0x15d; tiles the map words of segment 2dc1 (224 bytes a row, the tile in the low byte); counts
   the cities per side (ds:0x8274) 81e1:0428 counts; strings the string file handle ds:0xaf; work stands for the
   original's 94-byte stack text and is cleared again. */

enum { SIDES = 8, HUMAN = 0, COMPUTER = 1, SIDE_NAME = 20, WORK_BYTES = 0x5e };
enum { CITY_COUNT = 0x157b, CITIES = 0x157d, CITY_SIZE = 65, TILE_CLASSES = 0x710, CITY_TILE = 10, ROW_BYTES = 0xe0 };
enum { WON = 0x15b, SURRENDER = 0x15d, WON_EVENT = 7, ALL_GONE = 13, HUMANS_GONE = 14, WINNER_TEXT = 16 };
enum { WON_NOTE = 0x1e95, WINNER_NOTE = 0x1e96, GAME_SEGMENT = 0x3ba8 };

static uint32_t text(const int16_t *strings, int16_t group, int16_t item)
{
    return W2D_CALL(w2d_l23_b_text)(*strings, group, item);
}

/* The two two-line messages of a string-file group: items 0 and 1, then 2 and 3 (each pair fetched second
   line first). */
static void group_messages(const int16_t *strings, int16_t group)
{
    for (int16_t first = 0; first <= 2; first += 2) {
        const uint32_t second = text(strings, group, (int16_t)(first + 1));
        W2D_CALL(w2d_l23_b_message)(text(strings, group, first), second);
    }
}

static int16_t side_word(const uint8_t *game, unsigned table, int side)
{
    return l23b_rd16(game, table + 2u * (unsigned)side);
}

/* Cities standing on a city tile. */
static int16_t standing_cities(const uint8_t *game, const uint8_t *tiles)
{
    int16_t standing = 0;
    for (int16_t i = 0; l23b_rd16(game, CITY_COUNT) > i; ++i) {
        const uint8_t *city = game + CITIES + CITY_SIZE * i;
        const uint16_t at = (uint16_t)(l23b_rd16(city, 2) * ROW_BYTES + l23b_rd16(city, 0) * 2);
        if (game[TILE_CLASSES + tiles[at]] == CITY_TILE)
            ++standing;
    }
    return standing;
}

/* One computer left and no human: it wins, its name goes in text 16, and it becomes the human player. */
static void computer_wins(uint8_t *game, const int16_t *strings, uint8_t *work)
{
    int16_t winner = 0;
    while (winner < SIDES && !side_word(game, L23B_ALIVE, winner))
        ++winner;
    const uint32_t format = text(strings, WINNER_TEXT, 0);
    W2D_CALL(w2d_l23_b_format)(work, format, L23B_FAR(GAME_SEGMENT, SIDE_NAME * winner));
    W2D_CALL(w2d_l23_b_messageText)(work, 0);
    l23b_wr16(game, L23B_LEVELS + 2u * (uint16_t)winner, HUMAN);
    W2D_CALL(w2d_l23_b_addEvent)(winner, WON_EVENT, winner, 0, L23B_DATA(WINNER_NOTE));
}

/* One human against computers: the surrender flag once it holds more than half the cities and more than the
   strongest computer plus an eighth of them. */
static void offer_surrender(uint8_t *game, const int16_t *counts, int16_t human)
{
    int16_t strongest = 0;
    for (int side = 0; side < SIDES; ++side) {
        if (side_word(game, L23B_ALIVE, side) && side_word(game, L23B_LEVELS, side) == COMPUTER &&
            counts[side] > strongest)
            strongest = counts[side];
    }
    const int16_t cities = l23b_rd16(game, CITY_COUNT);
    if (counts[human] > cities / 2 && (int16_t)(strongest + cities / 8) < counts[human])
        l23b_wr16(game, SURRENDER, 1);
}

/* 2.2.4 91a2:2749: answers 1 when no side is left alive (after messages 13); otherwise decides whether the game is
   won (0x15b) or a surrender is due (0x15d) and answers 0. Dead human sides become computers on the way. */
uint8_t w2d_checkGameEnd(uint8_t *game, const uint8_t *tiles, const int16_t *counts, const int16_t *strings,
    uint8_t *work)
{
    W2D_CALL(w2d_l23_b_countCities)();
    const int16_t standing = standing_cities(game, tiles);
    int any_alive = 0, had_human = 0;
    int16_t humans = 0, computers = 0, human = 0;
    for (int side = SIDES - 1; side >= 0; --side) {
        const int16_t alive = side_word(game, L23B_ALIVE, side);
        if (alive)
            any_alive = 1;
        if (side_word(game, L23B_LEVELS, side) == HUMAN && !alive) {
            had_human = 1;
            l23b_wr16(game, L23B_LEVELS + 2u * (unsigned)side, COMPUTER);
        }
        if (alive && side_word(game, L23B_LEVELS, side) == HUMAN) {
            had_human = 1;
            ++humans;
            human = (int16_t)side;
        }
        if (alive && side_word(game, L23B_LEVELS, side) == COMPUTER)
            ++computers;
    }
    if (!any_alive) {
        group_messages(strings, ALL_GONE);
        W2D_CALL(w2d_l23_b_clearHandler)();
        return 1;
    }
    if (!l23b_rd16(game, WON) && humans == 0 && had_human)
        group_messages(strings, HUMANS_GONE);
    if (!l23b_rd16(game, WON) && humans == 1 && computers == 0 && counts[human] > standing / 2) {
        l23b_wr16(game, WON, 1);
        W2D_CALL(w2d_l23_b_addEvent)(human, WON_EVENT, human, 0, L23B_DATA(WON_NOTE));
    }
    if (!l23b_rd16(game, WON) && humans == 0 && computers == 1) {
        l23b_wr16(game, WON, 1);
        computer_wins(game, strings, work);
    }
    if (!l23b_rd16(game, WON) && humans == 1 && computers >= 1 && !l23b_rd16(game, SURRENDER))
        offer_surrender(game, counts, human);
    memset(work, 0, WORK_BYTES);
    return 0;
}
