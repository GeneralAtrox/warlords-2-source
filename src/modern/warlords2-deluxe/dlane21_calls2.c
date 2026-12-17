#include "dlane21_calls.h"

static void append(uint16_t *calls, uint16_t value)
{
    if (calls[0] < 20224) {
        calls[calls[0] / 2] = value;
        calls[0] += 2;
    }
}

uint16_t w2d_l21_allocateChunk(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_loadChunk(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_decodeFrame(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_releaseChunk(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint32_t w2d_l21_clockLong(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_idle(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint32_t w2d_l21_eventLong(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_mouseUpdate(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_yieldTime(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint32_t w2d_l21_deadlineLong(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_pumpEvents(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_nextMovie(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_frameEvent(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_waitMovie(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_findFrame2(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_loopNext(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    --calls[2 * service];
    return calls[2 * service];
}

uint32_t w2d_l21_errorLong(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_cursor(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_drawPanel(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_openDialog(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6, uint16_t a7, uint16_t a8, uint16_t a9, uint16_t a10)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    append(calls, a6);
    append(calls, a7);
    append(calls, a8);
    append(calls, a9);
    append(calls, a10);
    return calls[2 * service];
}

uint16_t w2d_l21_readTopic(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    return calls[2 * service];
}

uint16_t w2d_l21_shadow(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_waitUI(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_closeDialog(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_helpPalette(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service];
}

uint16_t w2d_l21_helpImage(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    append(calls, a6);
    return calls[2 * service];
}

uint16_t w2d_l21_button(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_refresh(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_helpKey(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_canMessage(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_setLine(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service];
}

uint16_t w2d_l21_focus(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_chatUpdate(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_resetInput(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_finishEdit(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_submitMessage(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_sendMessage(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    append(calls, a6);
    return calls[2 * service];
}

uint16_t w2d_l21_currentDialog(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_openMessages(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_messageTurn(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_appendMessage(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_scrollMessages(uint16_t *calls, uint16_t service)
{
    append(calls, service);
    return calls[2 * service];
}

uint16_t w2d_l21_format(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    return calls[2 * service];
}

uint16_t w2d_l21_openIndex(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint16_t w2d_l21_readName(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    return calls[2 * service];
}

uint16_t w2d_l21_closeIndex(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}

uint32_t w2d_l21_lookupPromptLong(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    return calls[2 * service] | ((uint32_t)calls[2 * service + 1] << 16);
}

uint16_t w2d_l21_confirm(uint16_t *calls, uint16_t service, uint16_t a0, uint16_t a1, uint16_t a2, uint16_t a3, uint16_t a4, uint16_t a5, uint16_t a6, uint16_t a7, uint16_t a8, uint16_t a9)
{
    append(calls, service);
    append(calls, a0);
    append(calls, a1);
    append(calls, a2);
    append(calls, a3);
    append(calls, a4);
    append(calls, a5);
    append(calls, a6);
    append(calls, a7);
    append(calls, a8);
    append(calls, a9);
    return calls[2 * service];
}

uint16_t w2d_l21_endScreen(uint16_t *calls, uint16_t service, uint16_t a0)
{
    append(calls, service);
    append(calls, a0);
    return calls[2 * service];
}
