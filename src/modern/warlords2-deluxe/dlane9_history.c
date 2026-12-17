#include "dlane9_local.h"

/* A turn in the history file, from its own size on. The sites' owners, one a city, end on a whole word and are
 * followed by the event count and the events. */
enum { TURN_GOLD = 2, TURN_WINNING = 0x12, TURN_CITIES = 0x22, TURN_OWNERS = 0x32 };
enum { SIDE_EVENTS = 0x2b, EVENTS_A_SIDE = 2, TURN_EVENTS = 10 };
enum { COUNT = 0, KINDS = 1, FIRST_VALUES = 3, SECOND_VALUES = 7, NAMES = 0xb, NAME_SIZE = 16 }; /* a side's events */
enum { LAST_TURN = 0xca, TERRAIN_CITY = 10, NO_OWNER = 0xff, MAP_ROW = 0xe0 };
enum { FILE_READ = 0x8001, FILE_UPDATE = 0x8004, FILE_NEW = 0x8302, TEXT_HISTORY_FILE = 6 };
enum { NO_NAME = 0x1da9 };

static uint8_t *turn_of(uint8_t *history, int16_t turn)
{
    for (int16_t i = 1; i < turn; i++)
        history += l9_word(history, 0) / 2 * 2;
    return history;
}

/* Each side's cities, one word a side, at the start of a turn. history holds turn 1 first. */
uint8_t *w2d_getNumCitiesHistory(int16_t turn, uint8_t *history)
{
    return turn_of(history, turn) + TURN_CITIES;
}

/* Every city's owner, one byte a city. */
uint8_t *w2d_getCityHistory(int16_t turn, uint8_t *history)
{
    return turn_of(history, turn) + TURN_OWNERS;
}

uint8_t *w2d_getWinHistory(int16_t turn, uint8_t *history)
{
    return turn_of(history, turn) + TURN_WINNING;
}

uint8_t *w2d_getGoldHistory(int16_t turn, uint8_t *history)
{
    return turn_of(history, turn) + TURN_GOLD;
}

/* The turn's event count, with the events after it. */
uint8_t *w2d_getEventHistory(int16_t turn, uint8_t *history, const int16_t *cities)
{
    return turn_of(history, turn) + TURN_OWNERS + (*cities + 1) / 2 * 2;
}

/* The checker's forms: the original returns a place in the EMS page frame, which starts with the history. */
#define FRAME_PLACE(at) L9_FAR(0xf000, (at) - history)
uint32_t w2d_getNumCitiesHistoryBlock(int16_t turn, uint8_t *history)
{
    return FRAME_PLACE(w2d_getNumCitiesHistory(turn, history));
}

uint32_t w2d_getCityHistoryBlock(int16_t turn, uint8_t *history)
{
    return FRAME_PLACE(w2d_getCityHistory(turn, history));
}

uint32_t w2d_getWinHistoryBlock(int16_t turn, uint8_t *history)
{
    return FRAME_PLACE(w2d_getWinHistory(turn, history));
}

uint32_t w2d_getGoldHistoryBlock(int16_t turn, uint8_t *history)
{
    return FRAME_PLACE(w2d_getGoldHistory(turn, history));
}

uint32_t w2d_getEventHistoryBlock(int16_t turn, uint8_t *history, const int16_t *cities)
{
    return FRAME_PLACE(w2d_getEventHistory(turn, history, cities));
}

void w2d_initEventRecords(uint8_t *events)
{
    for (int side = 0; side < SIDES; side++)
        events[side * SIDE_EVENTS] = 0;                /* only the count */
}

/* Keeps an event of a side's turn. When it has two, the new one replaces the one of the higher kind, if its own
 * kind is lower. The name may be NULL. */
void w2d_addEventRecord(int16_t side, int8_t kind, int16_t a, int16_t b, const char *name, uint8_t *events)
{
    uint8_t *own = events + side * SIDE_EVENTS;
    const int8_t *kinds = (const int8_t *)own + KINDS;
    int at;
    if ((int8_t)own[COUNT] < EVENTS_A_SIDE) {
        at = (int8_t)own[COUNT]++;
    } else {
        at = kinds[1] >= kinds[0];
        if (kinds[at] <= kind) return;
    }
    own[KINDS + at] = (uint8_t)kind;
    l9_put(own, FIRST_VALUES + 2 * at, a);
    l9_put(own, SECOND_VALUES + 2 * at, b);
    strcpy((char *)own + NAMES + NAME_SIZE * at, name ? name : "");
    W2D_CALL(w2d_l9_sendEvents)(side);
}

/* Lists the turn's events and returns how many. Every side gets its first; the second ones follow side by side
 * until the turn has ten, and a side that loses its second forgets it. */
int16_t w2d_collectEventRecords(uint8_t *out, int16_t *size, uint8_t *events)
{
    uint8_t kept[SIDES] = {0};
    int16_t total = 0, written = 0;
    for (int side = 0; side < SIDES; side++)
        if ((int8_t)events[side * SIDE_EVENTS] >= 1) {
            kept[side] = 1;
            total++;
        }
    for (int side = 0; side < SIDES; side++)
        if ((int8_t)events[side * SIDE_EVENTS] >= 2 && total < TURN_EVENTS) {
            kept[side]++;
            total++;
        }
    for (int side = 0; side < SIDES; side++)
        if (kept[side] == 1) events[side * SIDE_EVENTS] = 1;
    for (int side = 0; side < SIDES; side++) {
        const uint8_t *own = events + side * SIDE_EVENTS;
        for (int at = 0; at < kept[side]; at++) {
            uint8_t *to = out + written++ * TURN_EVENT_SIZE;
            to[EVENT_SIDE] = (uint8_t)side;
            to[EVENT_KIND] = own[KINDS + at];
            l9_put(to, EVENT_A, l9_word(own, FIRST_VALUES + 2 * at));
            l9_put(to, EVENT_B, l9_word(own, SECOND_VALUES + 2 * at));
            memset(to + EVENT_NAME, 0, NAME_SIZE);
            strcpy((char *)to + EVENT_NAME, (const char *)own + NAMES + NAME_SIZE * at);
        }
    }
    *size = (int16_t)(written * TURN_EVENT_SIZE);
    return written;
}

static int16_t open_history(const int16_t *files, uint16_t mode)
{
    return W2D_CALL(w2d_l9_openFile)(W2D_CALL(w2d_l9_text)(*files, TEXT_HISTORY_FILE, 0), mode);
}

/* Reads the whole history into memory. frame and *history are the same memory here; the original keeps the page
 * frame's address beside the handle. size is the file's, then without its own four bytes. */
uint8_t w2d_loadHistory(const int16_t *files, int32_t *size, uint8_t **history, uint32_t *frame)
{
    const int16_t file = open_history(files, FILE_READ);
    if (file < 0) return 0;
    W2D_CALL(w2d_l9_seekFile)(file, 0, 0);
    W2D_CALL(w2d_l9_readFile)(file, (uint8_t *)size, sizeof *size);
    *size -= sizeof *size;
    *history = w2c_blockAlloc(0x10000);
    if (*history == NULL) {
        W2D_CALL(w2d_l9_closeFile)(file);
        return 0;
    }
    *frame = L9_FAR(0xf000, 0);
    W2D_CALL(w2d_l9_seekFile)(file, sizeof *size, 0);
    W2D_CALL(w2d_l9_readFile)(file, *history, (int16_t)*size);
    W2D_CALL(w2d_l9_closeFile)(file);
    return 1;
}

void w2d_freeHistory(uint8_t *history, uint32_t *frame)
{
    w2c_blockFree(history);
    *frame = 0;
}

/* A city that has been razed has no owner. map has two bytes a square; terrain gives each picture's kind. */
static void list_owners(uint8_t *owners, const uint8_t *cities, int16_t count, const uint8_t *map,
    const uint8_t *terrain)
{
    for (int16_t i = 0; i < count; i++) {
        const uint8_t *city = cities + i * CITY_SIZE;
        const uint8_t picture = map[l9_word(city, CITY_Y) * MAP_ROW + l9_word(city, CITY_X) * 2];
        owners[i] = terrain[picture] == TERRAIN_CITY ? city[CITY_OWNER] : NO_OWNER;
    }
}

/* Adds the turn that has ended to the history file: gold, how each side is doing, its cities, every city's owner and
 * the events. The file starts with its own size and is made on turn 2. work is laid out as the original's locals;
 * size and length are its file size and turn size. */
void w2d_turnUpdateHistory(const int16_t *files, int32_t *size, int16_t *length, const uint8_t *cities,
    const int16_t *cityCount, const uint8_t *map, const uint8_t *terrain, const uint8_t *players,
    uint8_t *sideCities, w2d_history_turn *work)
{
    int16_t file;
    if (W2D_CALL(w2d_l9_turn)() == 2) {
        file = open_history(files, FILE_NEW);
        if (file < 0) return;
        *size = sizeof *size;
        W2D_CALL(w2d_l9_writeFile)(file, (uint8_t *)size, sizeof *size);
        W2D_CALL(w2d_l9_closeFile)(file);
    } else if (W2D_CALL(w2d_l9_turn)() >= LAST_TURN) {
        return;
    }
    file = open_history(files, FILE_READ);
    W2D_CALL(w2d_l9_readFile)(file, (uint8_t *)size, sizeof *size);
    W2D_CALL(w2d_l9_closeFile)(file);
    file = open_history(files, FILE_UPDATE);
    W2D_CALL(w2d_l9_seekFile)(file, *size, 0);

    list_owners(work->owners, cities, *cityCount, map, terrain);
    for (int side = 0; side < SIDES; side++)
        work->gold[side] = l9_word(players, side * PLAYER_SIZE);
    W2D_CALL(w2d_l9_winning)((uint8_t *)work->winning);
    W2D_CALL(w2d_l9_countCities)();
    work->eventCount = W2D_CALL(w2d_l9_collectEvents)(work->events, (uint8_t *)&work->eventSize);
    work->ownerSize = (int16_t)(*cityCount + *cityCount % 2);
    *length = (int16_t)(work->ownerSize + work->eventSize + 0x34);

    W2D_CALL(w2d_l9_writeFile)(file, (uint8_t *)length, sizeof *length);
    W2D_CALL(w2d_l9_writeFile)(file, (uint8_t *)work->gold, sizeof work->gold);
    W2D_CALL(w2d_l9_writeFile)(file, (uint8_t *)work->winning, sizeof work->winning);
    W2D_CALL(w2d_l9_writeFile)(file, sideCities, 2 * SIDES);
    W2D_CALL(w2d_l9_writeFile)(file, work->owners, work->ownerSize);
    W2D_CALL(w2d_l9_writeFile)(file, (uint8_t *)&work->eventCount, sizeof work->eventCount);
    W2D_CALL(w2d_l9_writeFile)(file, work->events, work->eventSize);
    *size += *length;
    W2D_CALL(w2d_l9_seekFile)(file, 0, 0);
    W2D_CALL(w2d_l9_writeFile)(file, (uint8_t *)size, sizeof *size);
    W2D_CALL(w2d_l9_closeFile)(file);
    W2D_CALL(w2d_l9_initEvents)();
}
