#include "dlane9_local.h"

enum { PLAYERS = 0, ITEMS = 0xce9, ITEM_SIZE = 29, CITIES = 0x1581, EVENT_TEXTS = 0x5f, GAINS_LEVEL = 0x1daa };
/* An item event's first value when the find was no item */
enum { FOUND_GOLD = 100, FOUND_ALLIES = 101, FOUND_OTHER = 102, TEXT_FOUND_GOLD = 13 };

static uint32_t event_line(const int16_t *files, int16_t index)
{
    return W2D_CALL(w2d_l9_text)(*files, EVENT_TEXTS, index);
}

static uint32_t player_name(int16_t side)
{
    return L9_GAME(PLAYERS + side * PLAYER_SIZE);
}

static uint32_t city_name(int16_t city)
{
    return L9_GAME(CITIES + city * CITY_SIZE);
}

/* Words an event of w2d_addEventRecord into text and returns the text's far address. files holds the string table's
 * handle. A kind it does not know leaves the last text. */
uint32_t w2d_eventText(int8_t kind, int16_t a, int16_t b, const uint8_t *name, const int16_t *files, uint8_t *text)
{
    uint32_t found;
    switch (kind) {
    case 0:
        W2D_CALL(w2d_l9_sprintfText)(text, event_line(files, 0), name, city_name(a));
        break;
    case 1:
        if (a == -1) W2D_CALL(w2d_l9_sprintf1)(text, event_line(files, 1), name);
        else if (a == -2) W2D_CALL(w2d_l9_sprintf1)(text, event_line(files, 2), name);
        else W2D_CALL(w2d_l9_sprintfText)(text, event_line(files, 3), name, city_name(a));
        break;
    case 2: case 3:
        W2D_CALL(w2d_l9_sprintf1)(text, event_line(files, (int16_t)(kind + 2)), name);
        break;
    case 4:
        W2D_CALL(w2d_l9_sprintfPlayer)(text, event_line(files, 6), player_name(a));
        break;
    case 5:
        if (a == -1) W2D_CALL(w2d_l9_sprintfText)(text, event_line(files, 7), name, city_name(b));
        else W2D_CALL(w2d_l9_sprintfPair)(text, event_line(files, 8), player_name(a), city_name(b));
        break;
    case 6:
        found = a >= FOUND_GOLD && a <= FOUND_OTHER ? event_line(files, (int16_t)(a - FOUND_GOLD + TEXT_FOUND_GOLD))
                                                    : L9_GAME(ITEMS + a * ITEM_SIZE);
        W2D_CALL(w2d_l9_sprintfText)(text, event_line(files, 9), name, found);
        break;
    case 7:
        W2D_CALL(w2d_l9_sprintfPlayer)(text, event_line(files, 10), player_name(a));
        break;
    case 8:
        W2D_CALL(w2d_l9_sprintfPair)(text, event_line(files, 16), player_name(a), player_name(b));
        break;
    case 9: case 10:
        W2D_CALL(w2d_l9_sprintfPair)(text, event_line(files, (int16_t)(kind + 2)), player_name(a), player_name(b));
        break;
    case 11:
        W2D_CALL(w2d_l9_sprintf1)(text, L9_DATA(GAINS_LEVEL), name);
        break;
    }
    return L9_DATA(0x999e);
}
