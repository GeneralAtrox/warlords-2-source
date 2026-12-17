#ifndef W2D_DLANE9_LOCAL_H
#define W2D_DLANE9_LOCAL_H

#include <string.h>

#include "dlane9_calls.h"
#include "dlane9_ui.h"

/* An event: type, long message, long data, two words, then the pointer's place. */
enum { EVENT_TYPE = 0, EVENT_MESSAGE = 1, EVENT_DATA = 3, EVENT_X = 7, EVENT_Y = 8 };
enum { EVENT_KEY = 5, EVENT_BUTTON = 9, EVENT_PAD_DOWN = 11, EVENT_PAD_MOVE = 13, EVENT_HELP = 18 };
enum { KEY_CAPTURE = 0xf1 };                      /* saves a picture of the screen */
enum { BUTTON_UP = 0, BUTTON_OFF = 2, BUTTON_HELD = 10 };
enum { PHASE_OPENED = 2, PHASE_CLOSED = 8, PHASE_ON_TOP = 16 };
enum { CURSOR_POINTER = 1 };
enum { FACE = 0x7f, EDGE = 0x23, SHADOW = 0x28, STYLE = 0x20, SMALL_FONT = 3 }; /* report text */
enum { ALIGN_LEFT, ALIGN_CENTRE, ALIGN_RIGHT };

enum { SIDES = 8, HERO_UNIT = 0x1c };
enum { PLAYER_SIZE = 20, HERO_SIZE = 20, CITY_SIZE = 65 };
enum { CITY_X = 0, CITY_Y = 2, CITY_NAME = 4, CITY_OWNER = 21 };

/* One event of a side's turn, as the history keeps it: side, kind, two values and a name. */
enum { TURN_EVENT_SIZE = 22, EVENT_SIDE = 0, EVENT_KIND = 1, EVENT_A = 2, EVENT_B = 4, EVENT_NAME = 6 };
enum {
    EVENT_NEW_HERO = 0, EVENT_HERO_LOST = 1, EVENT_SEARCH = 5, EVENT_FOUND_ITEM = 6, EVENT_PLAYER_PAIR = 8,
    EVENT_NEW_LEVEL = 11
};

static __inline int16_t l9_word(const uint8_t *at, int offset)
{
    int16_t value;
    memcpy(&value, at + offset, sizeof value);
    return value;
}

static __inline void l9_put(uint8_t *at, int offset, int16_t value)
{
    memcpy(at + offset, &value, sizeof value);
}

static __inline int32_t l9_long(const int16_t *event, int at)
{
    int32_t value;
    memcpy(&value, event + at, sizeof value);
    return value;
}

#endif
