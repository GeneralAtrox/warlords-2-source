#include "dlane21_api.h"
#include "block_hooks.h"
#include "dlane21_calls.h"
#include <string.h>

/* DOS records use little-endian, often unaligned fields. */
#define W(p, off) (*(uint16_t *)(void *)(&(p)[off]))
#define S(p, off) ((int16_t)W(p, off))
#define D(p, off) (*(uint32_t *)(void *)(&(p)[off]))
#define LO(x) ((uint16_t)(x))
#define HI(x) ((uint16_t)((uint32_t)(x) >> 16))
#include "dlane7_api.h"

/* 970d:0000  War3/Chat.cpp:53. Open dialog 44 and initialize the eight recipients by side type or connected player count. */
void w2d_openMessagePanel(uint8_t modal, uint16_t *handle, uint8_t *network, uint8_t *sides, uint8_t *messages, uint16_t *calls)
{
    if (!w2d_l21_canMessage(calls, 1))
        return;
    w2d_l21_openDialog(calls, 2, 44, 0, 0, 0, 0, 0x2a, 0x443b, 0x2f, 0x443b, 0, 0);
    w2d_l21_drawPanel(calls, 3, 44);
    w2d_l21_setLine(calls, 4, 1, 0x2078, 0x4573);
    w2d_l21_focus(calls, 5, 1);
    w2d_l21_showMouse(calls, 6);
    w2d_l21_cursor(calls, 7, 1);
    w2d_l21_mapPage(calls, 8, *handle);
    for (int i = 0; i < 8; ++i)
        messages[938 + i] = (uint8_t)(*network ? !W(sides, i * 2) : (int16_t)w2d_l21_playerCount(calls, 9) > i);
    w2d_l21_chatUpdate(calls, 10);
    w2d_l21_shadow(calls, 11);
    w2d_l21_refresh(calls, 12);
    w2d_l21_resetInput(calls, 13);
    if (modal) {
        w2d_l21_waitUI(calls, 14);
        w2d_l21_closeDialog(calls, 15);
    }
}

/* 970d:00ef  War3/Chat.cpp:86. Key F1, recipient buttons 2..9, close button 1, and submit event 14. */
int16_t w2d_messagePanelEvent(uint16_t *event, uint16_t *handle, uint8_t *messages, uint16_t *calls)
{
    if (event[0] == 5 && D(event, 1) == 0xf1) {
        w2d_l21_helpKey(calls, 1);
    } else if (event[0] == 9) {
        uint32_t item = D(event, 1);
        if (item == 1) {
            w2d_l21_finishEdit(calls, 2);
            w2d_l21_closeDialog(calls, 3);
        } else if (item >= 2 && item <= 9) {
            w2d_l21_mapPage(calls, 4, *handle);
            messages[936 + item] = (uint8_t)!messages[936 + item];
            w2d_l21_chatUpdate(calls, 5);
            w2d_l21_shadow(calls, 6);
            w2d_l21_refresh(calls, 7);
        }
    } else if (event[0] == 14) {
        w2d_l21_submitMessage(calls, 8);
    }
    return 0;
}

/* 970d:0220  War3/Chat.cpp:381. Skip empty input. Copy eight recipients before clearing the edit and sending with local ID. */
void w2d_submitMessage(uint16_t *handle, uint8_t *messages, uint8_t *network, uint16_t *side, uint8_t *input, uint16_t *calls)
{
    if (!*input)
        return;
    w2d_l21_mapPage(calls, 1, *handle);
    uint16_t to[4];
    memcpy(to, &messages[938], 8);
    w2d_l21_setLine(calls, 2, 1, 0x2079, 0x4573);
    w2d_l21_refresh(calls, 3);
    w2d_l21_focus(calls, 4, 1);
    uint16_t sender = *network ? *side : w2d_l21_myNumber(calls, 5);
    w2d_l21_sendMessage(calls, 6, 0xa81a, 0x4573, to[0], to[1], to[2], to[3], sender);
}

/* 970d:0299  War3/Chat.cpp:182. Set controls 2..9 to absent, available or local and enable control 1. */
void w2d_messageRecipientLegal(uint8_t *network, uint8_t *sides, uint8_t *owners, uint16_t *calls)
{
    for (uint16_t i = 0; i < 8; ++i) {
        uint16_t state = 2;
        if (*network) {
            if (!W(sides, 2 * i))
                state = owners[20 * i] == w2d_l21_myNumber(calls, 2) ? 10 : 0;
        } else if ((int16_t)w2d_l21_playerCount(calls, 1) > i) {
            state = w2d_l21_myNumber(calls, 2) == i ? 10 : 0;
        }
        w2d_l21_button(calls, 3, LO(i + 2), state);
    }
    w2d_l21_button(calls, 3, 1, 0);
    w2d_l21_refresh(calls, 4);
}

/* 970d:0355  War3/Chat.cpp:342. Test local addressee, open unless already in dialog 47, append the line and update human recipients. */
void w2d_receiveMessage(uint32_t message, uint8_t *to, uint16_t sender, uint8_t *network, uint8_t *sides, uint16_t *active, uint16_t *side, uint16_t *calls)
{
    int human = !W(sides, *active * 2);
    int show = human && w2d_l21_currentDialog(calls, 1) != 47;
    if (!to[*network ? *side : w2d_l21_myNumber(calls, 2)])
        return;
    if (show)
        w2d_l21_openMessages(calls, 3, 0);
    uint16_t turn = *network ? w2d_l21_messageTurn(calls, 4) : 0;
    w2d_l21_appendMessage(calls, 5, LO(message), HI(message), turn, sender);
    if (human)
        w2d_l21_chatUpdate(calls, 6);
}

/* 970d:040b  War3/Chat.cpp:342. Nine lines, two parallel word arrays, 100 bytes per line. Offline sender stored as -2-id. */
void w2d_appendMessage(uint8_t *message, uint16_t turn, uint16_t sender, uint8_t *network, uint16_t *handle, uint8_t *messages, uint16_t *calls)
{
    w2d_l21_mapPage(calls, 1, *handle);
    if (S(messages, 0) >= 9) {
        w2d_l21_scrollMessages(calls, 2);
        W(messages, 0) = 8;
    }
    int line = S(messages, 0);
    W(messages, 2 + 2 * line) = *network ? sender : LO(-sender - 2);
    W(messages, 20 + 2 * line) = turn;
    strcpy((char *)&messages[38 + 100 * line], (char *)message);
    ++W(messages, 0);
}
