#ifndef WARLORDS2_DELUXE_DLANE22_A_H
#define WARLORDS2_DELUXE_DLANE22_A_H

#include <stdint.h>

#include "dlane22_a_calls.h"

/* Lane 22 group a (research/check-specs-deluxe-lane22a.tsv), Deluxe 2.2.4: the network chat log of overlay segment
   970d and the network version check (dialog 0x2b) of overlay segment 986f. Each routine takes the original's
   globals as blocks in the original byte layout; the original callees are bound through dlane22_a_calls.c.
   chat is the log behind the far pointer ds:0x2070 (count, senders +2, turns +0x14, 100-byte texts +0x26, send
   flags +0x3aa), handle its EMS handle ds:0x2074, ready ds:0x2076, offline ds:0x1e22, levels 3ba8:0xd0.
   deadline is ds:0x8d0c, ok ds:0x8d10, seen ds:0x8d11 (eight bytes), count ds:0x8d19, text ds:0x99ee. */

/* dlane22_a_chat.c */
void w2d_scrollChatLog(const int16_t *handle, uint8_t *chat);
int16_t w2d_initChat(uint8_t *cell, int16_t *handle, int16_t *ready, uint8_t *chat);
void w2d_drawChat(const uint8_t *offline, const int16_t *handle, const uint8_t *chat, const int16_t *levels);

/* dlane22_a_verify.c */
uint8_t w2d_openVerify(uint8_t *deadline, uint8_t *ok, int16_t *count);
void w2d_msgVergameData(int16_t player, const uint8_t *version, uint8_t *seen, uint8_t *ok, int16_t *count);
void w2d_drawVerify(uint8_t *text);
void w2d_verifyLegal(void);
int16_t w2d_verifyEvent(const int16_t *event, uint8_t *ok, const int16_t *count, uint8_t *deadline);
void w2d_verifyCursor(void);
void w2d_verifyPrePost(int16_t phase);
void w2d_verifyDraw(void);

#endif
