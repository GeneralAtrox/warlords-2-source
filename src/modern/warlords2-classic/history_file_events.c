#include "history_file_events.h"
#include "lane4_calls.h"
#include <string.h>

/* A turn's record, and the events of one side in the scenario. */
enum { GOLD_AT = 2, WINNING_AT = 18, CITIES_AT = 34, OWNERS_AT = 50, EVENT_BYTES = 22 };
enum { SIDE_EVENTS = 0x13e3, SIDE_EVENT_BYTES = 43, KIND_AT = 1, FIRST_AT = 3, SECOND_AT = 7, TEXT_AT = 11 };
enum { CITY_COUNT = 0x157b, CITIES = 0x157d, CITY_BYTES = 65, CITY_NAMES = 0x1581, TILE_CLASS = 0x710, CITY_CLASS = 10,
    MAP_ROW_BYTES = 0xe0, LAST_TURN = 201, HISTORY = 6 };
/* state, from ds:0x4422 */
enum { UNDER_MARKER = 14, HISTORY_AT = 18, HISTORY_HANDLE = 22 };
/* where the file writer keeps its record */
enum { LENGTH = 0, RECORD_LENGTH = 4, EVENT_SIZE = 6, EVENT_COUNT = 8, WINNING = 10, GOLD = 26, OWNERS = 42, EVENTS = 144 };

static int16_t open_history(int16_t mode)
{
    return W2C_CALL(w2c_l4Open)(W2C_CALL(w2c_l4FileText)(HISTORY, 0), mode);
}

/* Starts a new file before the first record. */
static int start_file(uint8_t *work)
{
    int16_t file = open_history(9);
    if (file < 0) return 0;
    l4_putLong(work, LENGTH, 4);
    W2C_CALL(w2c_l4Write)(file, work, 4);
    W2C_CALL(w2c_l4Close)(file);
    return 1;
}

static void fill_record(uint8_t *work, uint8_t *scenario, const uint8_t *terrain)
{
    int cities = l4_word(scenario, CITY_COUNT);
    for (int i = 0; i < cities; ++i) {
        const uint8_t *city = scenario + CITIES + CITY_BYTES * i;
        int tile = terrain[MAP_ROW_BYTES * l4_word(city, 2) + 2 * l4_word(city, 0)];
        work[OWNERS + i] = scenario[TILE_CLASS + tile] == CITY_CLASS ? city[21] : 0xff;
    }
    for (int side = 0; side < 8; ++side) l4_put(work, GOLD + 2 * side, l4_word(scenario, 0x185 + 20 * side));
    W2C_CALL(w2c_l4Standings)(&work[WINNING]);
    W2C_CALL(w2c_l4CountCities)();
    l4_put(work, EVENT_COUNT, w2c_recordHistoryEvent(&work[EVENTS], &work[EVENT_SIZE], scenario));
}

void w2c_appendTurnToHistoryFile(uint8_t *scenario, const uint8_t *terrain, const uint8_t *cities, uint8_t *work)
{
    if (W2C_CALL(w2c_l4GameTurn)() == 2) {
        if (!start_file(work)) return;
    } else if (W2C_CALL(w2c_l4GameTurn)() > LAST_TURN) return;
    int16_t file = open_history(2);
    W2C_CALL(w2c_l4ReadSome)(file, work, 4);
    W2C_CALL(w2c_l4Close)(file);
    uint32_t buffer = W2C_CALL(w2c_l4Alloc)(l4_word(work, LENGTH));
    if (buffer) {
        file = open_history(1);
        W2C_CALL(w2c_l4ReadSome)(file, work, 4);
        W2C_CALL(w2c_l4ReadSomeFar)(file, buffer, (uint16_t)l4_word(work, LENGTH));
        W2C_CALL(w2c_l4Free)(buffer);
        fill_record(work, scenario, terrain);
        int count = l4_word(scenario, CITY_COUNT);
        int owners = count + (count & 1), size = owners + l4_word(work, EVENT_SIZE) + OWNERS_AT + 2;
        l4_put(work, RECORD_LENGTH, size);
        W2C_CALL(w2c_l4Write)(file, &work[RECORD_LENGTH], 2);
        W2C_CALL(w2c_l4Write)(file, &work[GOLD], 16);
        W2C_CALL(w2c_l4Write)(file, &work[WINNING], 16);
        W2C_CALL(w2c_l4Write)(file, cities, 16);
        W2C_CALL(w2c_l4Write)(file, &work[OWNERS], (uint16_t)owners);
        W2C_CALL(w2c_l4Write)(file, &work[EVENT_COUNT], 2);
        W2C_CALL(w2c_l4Write)(file, &work[EVENTS], (uint16_t)l4_word(work, EVENT_SIZE));
        l4_putLong(work, LENGTH, l4_long(work, LENGTH) + (uint32_t)size);
        W2C_CALL(w2c_l4Seek)(file, 0, 0);
        W2C_CALL(w2c_l4Write)(file, work, 4);
        W2C_CALL(w2c_l4Close)(file);
        W2C_CALL(w2c_l4ClearEvents)();
    }
    memset(work, 0, EVENTS + 10 * EVENT_BYTES);
}

void w2c_loadHistoryFile(const uint8_t *layout, uint8_t *state, uint8_t *work)
{
    int16_t file = open_history(2);
    if (file < 0) return;
    W2C_CALL(w2c_l4Seek)(file, 0, 0);
    W2C_CALL(w2c_l4ReadSome)(file, work, 4);
    uint32_t length = l4_long(work, 0) - 4;
    uint32_t handle = W2C_CALL(w2c_l4MemAlloc)(length, 0, 0x4d2, 0);
    l4_putLong(state, HISTORY_HANDLE, handle);
    l4_putLong(state, HISTORY_AT, W2C_CALL(w2c_l4MemLock)(handle));
    W2C_CALL(w2c_l4Seek)(file, 4, 0);
    W2C_CALL(w2c_l4ReadSomeFar)(file, l4_long(state, HISTORY_AT), (uint16_t)length);
    W2C_CALL(w2c_l4Close)(file);
    l4_putLong(state, UNDER_MARKER, W2C_CALL(w2c_l4Alloc)(l4_word(layout, 8) + 10));
    memset(work, 0, 4);
}

void w2c_freeHistoryBuffers(const uint8_t *under, uint8_t *history)
{
    w2c_blockFree(history);
    W2C_CALL(w2c_l4Free)(l4_long(under, 0));
}

int w2c_historyTurn(const uint8_t *turns, int turn)
{
    int at = 0;
    for (int i = 1; i < turn; ++i) at += l4_word(turns, at) / 2 * 2;
    return at;
}

/* The far address of a part of a turn's record. */
static uint32_t part_of(const uint8_t *state, const uint8_t *turns, int turn, int part)
{
    return l4_long(state, HISTORY_AT) + (uint32_t)(w2c_historyTurn(turns, turn) + part);
}

uint32_t w2c_seekHistoryTurnRecordA(int16_t turn, const uint8_t *state, const uint8_t *turns)
{
    return part_of(state, turns, turn, CITIES_AT);
}

uint32_t w2c_seekHistoryTurnRecordB(int16_t turn, const uint8_t *state, const uint8_t *turns)
{
    return part_of(state, turns, turn, OWNERS_AT);
}

uint32_t w2c_seekHistoryTurnRecordC(int16_t turn, const uint8_t *state, const uint8_t *turns)
{
    return part_of(state, turns, turn, WINNING_AT);
}

uint32_t w2c_seekHistoryTurnRecordD(int16_t turn, const uint8_t *state, const uint8_t *turns)
{
    return part_of(state, turns, turn, GOLD_AT);
}

uint32_t w2c_seekHistoryTurnEvents(int16_t turn, const uint8_t *state, const uint8_t *turns, const uint8_t *city_count)
{
    return part_of(state, turns, turn, OWNERS_AT + (l4_word(city_count, 0) + 1) / 2 * 2);
}

void w2c_clearTurnHistoryEvents(uint8_t *scenario)
{
    for (int side = 0; side < 8; ++side) scenario[SIDE_EVENTS + SIDE_EVENT_BYTES * side] = 0;
}

int16_t w2c_recordHistoryEvent(uint8_t *events, uint8_t *size, uint8_t *scenario)
{
    int taken = 0;
    int16_t count = 0;
    for (int side = 0; side < 8; ++side) count += scenario[SIDE_EVENTS + SIDE_EVENT_BYTES * side] != 0;
    for (int side = 0; side < 8; ++side) {
        uint8_t *kept = scenario + SIDE_EVENTS + SIDE_EVENT_BYTES * side;
        if (*kept < 2) continue;
        if (count < 10) ++count;
        else *kept = 1;
    }
    for (int side = 0; side < 8; ++side) {
        const uint8_t *kept = scenario + SIDE_EVENTS + SIDE_EVENT_BYTES * side;
        for (int i = 0; i < (*kept > 2 ? 2 : *kept); ++i) {
            uint8_t *event = events + EVENT_BYTES * taken++;
            event[0] = (uint8_t)side;
            event[1] = kept[KIND_AT + i];
            memcpy(event + 2, kept + FIRST_AT + 2 * i, 2);
            memcpy(event + 4, kept + SECOND_AT + 2 * i, 2);
            strcpy((char *)event + 6, (const char *)kept + TEXT_AT + 16 * i);
        }
    }
    l4_put(size, 0, count * EVENT_BYTES);
    return count;
}

#define LINE_AT 0x31255c38u

static uint32_t one_name(uint8_t *line, int16_t text, uint32_t name)
{
    W2C_CALL(w2c_l4FormatOneFar)(line, W2C_CALL(w2c_l4Text)(0x5e, text), name);
    return LINE_AT;
}

static uint32_t two_names(uint8_t *line, int16_t text, uint32_t name, uint32_t other)
{
    W2C_CALL(w2c_l4FormatTwo)(line, W2C_CALL(w2c_l4Text)(0x5e, text), name, other);
    return LINE_AT;
}

uint32_t w2c_formatHistoryEventLine(int16_t kind, int16_t first, int16_t second, uint32_t name, uint8_t *line,
    const uint8_t *scenario)
{
    uint32_t side_a = L4_SCENARIO + (uint16_t)(SCN_NAME_BYTES * first), side_b = L4_SCENARIO + SCN_NAME_BYTES * second;
    uint32_t city_a = L4_SCENARIO + (uint16_t)(CITY_NAMES + CITY_BYTES * first);
    uint32_t city_b = L4_SCENARIO + (uint16_t)(CITY_NAMES + CITY_BYTES * second);
    (void)scenario;
    switch ((int8_t)kind) {
    case 0: return two_names(line, 0, name, city_a);
    case 1: return first == -1 ? one_name(line, 1, name) : first == -2 ? one_name(line, 2, name) :
        two_names(line, 3, name, city_a);
    case 2: return one_name(line, 4, name);
    case 3: return one_name(line, 5, name);
    case 4: return one_name(line, 6, side_a);
    case 5: return first == -1 ? two_names(line, 7, name, city_b) : two_names(line, 8, side_a, city_b);
    case 6: return two_names(line, 9, name, first >= 100 && first <= 102 ? W2C_CALL(w2c_l4Text)(0x5e, first - 87) :
        L4_SCENARIO + (uint16_t)(SCN_ITEMS + SCN_ITEM_BYTES * first));
    case 7: return one_name(line, 10, side_a);
    case 8: return two_names(line, 16, side_a, side_b);
    case 9: return two_names(line, 11, side_a, side_b);
    case 10: return two_names(line, 12, side_a, side_b);
    default: return LINE_AT;
    }
}

/* A side's small shield from picture 9. */
static void small_shield(int side, int16_t x, int16_t y)
{
    W2C_CALL(w2c_l4Sprite)(9, (int16_t)(side / 4 * 16 + 0x70), (int16_t)(side % 4 * 14 + 0x5e), 16, 14, x, y);
}

void w2c_drawHistoryEventsPage(const uint8_t *state, const uint8_t *turns, const uint8_t *city_count)
{
    int at = w2c_historyTurn(turns, l4_word(state, 0x1c)) + OWNERS_AT + (l4_word(city_count, 0) + 1) / 2 * 2;
    W2C_CALL(w2c_l4RestoreArea)(0, 0x54, 0x160, 0xaf);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    for (int i = 0; i < l4_word(turns, at); ++i) {
        const uint8_t *event = turns + at + 2 + EVENT_BYTES * i;
        uint32_t name = l4_long(state, HISTORY_AT) + (uint32_t)(event + 6 - turns);
        int16_t y = (int16_t)(0x96 + 17 * i);
        small_shield((int8_t)event[0], 0x108, y);
        uint32_t line = W2C_CALL(w2c_l4FormatEvent)(event[1], l4_word(event, 2), l4_word(event, 4), name);
        W2C_CALL(w2c_l4TextAt)(0x118, y - 1, line);
        if (event[1] >= 8 && event[1] <= 10)
            small_shield(l4_word(event, 4), (int16_t)(0x118 + W2C_CALL(w2c_l4TextWidth)(line) / 8 * 8 + 16), y);
    }
}
