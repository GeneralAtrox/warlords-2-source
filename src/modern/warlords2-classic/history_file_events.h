#ifndef WARLORDS2_CLASSIC_HISTORY_FILE_EVENTS_H
#define WARLORDS2_CLASSIC_HISTORY_FILE_EVENTS_H

#include <stdint.h>

/* The history file and its events (6d51, WARLORD2.EXE 1.02). The file is its own length, then a record a turn:
 * length, gold, winning and cities of the eight sides, an owner per city, the number of events and 22 bytes for each. */

/* 6d51:0d60: Adds the turn to the history file. */
void w2c_appendTurnToHistoryFile(uint8_t *scenario, const uint8_t *terrain, const uint8_t *cities, uint8_t *work);
/* 6d51:1009: Reads the whole history into memory. */
void w2c_loadHistoryFile(const uint8_t *layout, uint8_t *state, uint8_t *work);
/* 6d51:10bf: Gives that memory back. */
void w2c_freeHistoryBuffers(const uint8_t *under, uint8_t *history);
/* 6d51:10eb: Where a turn's number of cities per side is. */
uint32_t w2c_seekHistoryTurnRecordA(int16_t turn, const uint8_t *state, const uint8_t *turns);
/* 6d51:1126: Where a turn's city owners are. */
uint32_t w2c_seekHistoryTurnRecordB(int16_t turn, const uint8_t *state, const uint8_t *turns);
/* 6d51:1161: Where a turn's winning values are. */
uint32_t w2c_seekHistoryTurnRecordC(int16_t turn, const uint8_t *state, const uint8_t *turns);
/* 6d51:119c: Where a turn's gold is. */
uint32_t w2c_seekHistoryTurnRecordD(int16_t turn, const uint8_t *state, const uint8_t *turns);
/* 6d51:11d7: Where a turn's events are. */
uint32_t w2c_seekHistoryTurnEvents(int16_t turn, const uint8_t *state, const uint8_t *turns,
    const uint8_t *city_count);
/* 6d51:1225: Forgets the turn's events. */
void w2c_clearTurnHistoryEvents(uint8_t *scenario);
/* 6d51:132f: Collects the sides' events, at most ten; a second one of a side counts only while there is room. */
int16_t w2c_recordHistoryEvent(uint8_t *events, uint8_t *size, uint8_t *scenario);
/* 6d51:1516: One event as a line of text. */
uint32_t w2c_formatHistoryEventLine(int16_t kind, int16_t first, int16_t second, uint32_t name, uint8_t *line,
    const uint8_t *scenario);
/* 6d51:16ba: Lists the events of the turn shown, with the shields of both sides for war, peace and fallen sides. */
void w2c_drawHistoryEventsPage(const uint8_t *state, const uint8_t *turns, const uint8_t *city_count);

/* The offset of a turn's record in the loaded history. */
int w2c_historyTurn(const uint8_t *turns, int turn);

#endif
