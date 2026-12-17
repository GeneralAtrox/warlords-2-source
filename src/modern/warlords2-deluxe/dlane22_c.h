#ifndef WARLORDS2_DELUXE_DLANE22_C_H
#define WARLORDS2_DELUXE_DLANE22_C_H

#include <stdint.h>
#include <stdio.h>

#include "dlane22_c_calls.h"

/* The network game check of Warlords II Deluxe 2.2.4 (segment b9e0). Before a network game starts, the host sends
   a 0xb8-byte record naming the scenario, its army, city, shield and terrain sets and the saved game, with check
   sums of their files (message 0x36). Every player compares the record with its own files and answers with seven
   words (0x37); dialog 0x28 shows each player's answers and lets the host accept (0x39) or cancel (0x38). */

#define L22C_FAR(segment, offset) ((uint32_t)(uint16_t)(segment) << 16 | (uint16_t)(offset))
#define L22C_DATA(offset) L22C_FAR(0x4573, offset)
#define L22C_HANDLER(offset) L22C_FAR(0x454a, offset)

/* The check block at ds:0x9c10. */
enum {
    L22C_SIDES_AGREE = 0x00, /* no saved-game side answered twice */
    L22C_SEEN = 0x01,        /* eight bytes: a saved-game side already answered */
    L22C_ALL_AGREE = 0x09,
    L22C_SAVED_GAME = 0x0a,
    L22C_ANSWERS = 0x0b,
    L22C_RECORD = 0x0c,      /* ds:0x9c1c, the record below */
    L22C_RECORD_DS = 0x9c1c
};

/* The record. Each set has a 10-byte name, a 20-byte title and a four-byte check sum. */
enum {
    L22C_RECORD_SIZE = 0xb8,
    L22C_SCENARIO_NAME = 0x00,
    L22C_SCENARIO_TITLE = 0x0a,
    L22C_SCENARIO_SUM = 0x1e,
    L22C_ARMY_SET = 0x22,
    L22C_CITY_SET = 0x44,
    L22C_SHIELD_SET = 0x66,
    L22C_TERRAIN_SET = 0x88,
    L22C_SET_TITLE = 0x0a,   /* from a set's name */
    L22C_SET_SUM = 0x1e,     /* from a set's name */
    L22C_SAVE_NAME = 0xaa,
    L22C_SAVE_NUMBER = 0xb4
};

enum { L22C_DIALOG = 0x28, L22C_OPEN_READ = 0x8001 };
enum { L22C_SEND_RECORD = 0x36, L22C_SEND_ANSWER = 0x37, L22C_SEND_CANCEL = 0x38, L22C_SEND_ACCEPT = 0x39 };
enum { L22C_SEND_SCENARIO = 0x34, L22C_SEND_SAVE = 0x40 };

static inline int16_t l22c_rd16(const uint8_t *p, int at)
{
    return (int16_t)(p[at] | p[at + 1] << 8);
}

static inline void l22c_wr16(uint8_t *p, int at, int16_t v)
{
    p[at] = (uint8_t)v;
    p[at + 1] = (uint8_t)((uint16_t)v >> 8);
}

static inline uint32_t l22c_rd32(const uint8_t *p, int at)
{
    return (uint32_t)(uint16_t)l22c_rd16(p, at) | (uint32_t)(uint16_t)l22c_rd16(p, at + 2) << 16;
}

static inline void l22c_wr32(uint8_t *p, int at, uint32_t v)
{
    l22c_wr16(p, at, (int16_t)(uint16_t)v);
    l22c_wr16(p, at + 2, (int16_t)(uint16_t)(v >> 16));
}

/* Borland strcpy (1000:5632). */
static inline void l22c_copy_text(uint8_t *to, const uint8_t *from)
{
    while ((*to++ = *from++) != 0) {
    }
}

/* Borland sprintf (1000:5506) into the path and text buffers (ds:0x999e, ds:0x99ee, stack paths): a file
   name from one name, or from a set's name used twice ("%s\\%s.arm"). */
static inline void l22c_format_name(uint8_t *to, const char *form, const uint8_t *name)
{
    sprintf((char *)to, form, (const char *)name);
}

static inline void l22c_format_set(uint8_t *to, const char *form, const uint8_t *name)
{
    sprintf((char *)to, form, (const char *)name, (const char *)name);
}

void w2d_checkNetworkSaveGame(const uint8_t *name, uint8_t *path, uint8_t *text, uint8_t *frame);
void w2d_announceNetworkScenario(const uint8_t *scenario, const uint8_t *save, uint8_t *check, uint8_t *text,
                                 uint8_t *frame);
void w2d_openNetworkScenarioCheck(const uint8_t *received, uint8_t *check);
void w2d_verifyNetworkScenario(const uint8_t *received, uint8_t *path, uint8_t *text, uint8_t *frame);
void w2d_recordNetworkCheckReply(int16_t player, const int16_t *reply, uint8_t *check, const int16_t *icons);
void w2d_cancelNetworkScenarioCheck(void);
void w2d_acceptNetworkScenarioCheck(const uint8_t *save, const uint8_t *record);
void w2d_drawNetworkScenarioCheck(const uint8_t *save, uint8_t *text);
void w2d_networkCheckLegal(void);
int16_t w2d_networkCheckEvent(const int16_t *event);
void w2d_networkCheckCursor(void);
void w2d_networkCheckPrePost(int16_t phase);
void w2d_networkCheckDraw(void);

#endif
