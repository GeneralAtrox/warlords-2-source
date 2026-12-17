#include "dlane5_ui.h"

/* DOS events are packed: two unaligned dwords follow the type. */
static int16_t eventWord(const uint8_t *p)
{
    int16_t n;
    memcpy(&n, p, 2);
    return n;
}

static void accumulate(uint8_t *p, const uint8_t *q)
{
    uint32_t a, b;
    memcpy(&a, p, 4);
    memcpy(&b, q, 4);
    a += b;
    memcpy(p, &a, 4);
}

void w2d_xFlushEvents(int16_t *cursor)
{
    cursor[0] = cursor[1];
}

void w2d_setEventMask(uint32_t flags, uint32_t *mask)
{
    *mask = flags;
}

void w2d_enableEventMask(uint32_t flags, uint32_t *mask)
{
    *mask |= flags;
}

void w2d_disableEventMask(uint32_t flags, uint32_t *mask)
{
    *mask &= ~flags;
}

uint32_t w2d_getEventMask(uint32_t *mask)
{
    return *mask;
}

void w2d_clearEventHandler(uint32_t *handler)
{
    *handler = 0;
}

void w2d_xSetExtraEventFunction(uint16_t slot, uint32_t callback, uint32_t *handlers)
{
    if (slot <= 3)
        handlers[slot] = callback;
}

uint32_t w2d_xGetNextEvent(int16_t *cursor, const uint8_t *events, int16_t *view)
{
    int16_t pos;
    while (cursor[0] != cursor[1]) {
        pos = cursor[0];
        if (eventWord(events + 22 * pos + 20) == *view) {
            cursor[0] = (int16_t)((pos + 1) % 20);
            return 0x4573a662UL + 22u * (uint16_t)pos;
        }
        cursor[0] = (int16_t)((pos + 1) % 20);
    }
    return 0;
}

uint32_t w2d_xNextEvent(int16_t *cursor, const uint8_t *events, int16_t *view)
{
    int16_t pos;
    while (cursor[0] != cursor[1]) {
        pos = cursor[0];
        if (eventWord(events + 22 * pos + 20) == *view) {
            return 0x4573a662UL + 22u * (uint16_t)pos;
        }
        cursor[0] = (int16_t)((pos + 1) % 20);
    }
    return 0;
}

void w2d_addEvent(uint8_t *event, int16_t *cursor, uint8_t *events, int16_t *view)
{
    int16_t next = (int16_t)((cursor[1] + 1) % 20);
    int16_t type = eventWord(event), i;
    int32_t last = -1, message;
    if (next == cursor[0])
        return;
    for (i = cursor[0]; i != cursor[1]; i = (int16_t)((i + 1) % 20)) {
        uint8_t *p = events + 22 * i;
        if (eventWord(p) != type)
            continue;
        if (type == 6 || type == 21 || type == 5)
            return;
        if (type == 20)
            last = eventWord(p + 2);
        if (type == 7) {
            memcpy(p, event, 22);
            return;
        }
        if (type == 8) {
            accumulate(p + 2, event + 2);
            accumulate(p + 6, event + 6);
            return;
        }
    }
    memcpy(&message, event + 2, 4);
    if (type == 20 && last == message)
        return;
    memcpy(event + 20, view, 2);
    memcpy(events + 22 * cursor[1], event, 22);
    cursor[1] = next;
}

void w2d_enableKeyQueue(uint8_t *blocked)
{
    *blocked = 0;
}

void w2d_xFastKeysOn(uint8_t *enabled)
{
    W2D_CALL(w2d_l5_fastKeys)(1);
    *enabled = 1;
}

void w2d_xFastKeysOff(uint8_t *enabled)
{
    W2D_CALL(w2d_l5_fastKeys)(0);
    *enabled = 0;
}

void w2d_setCommPolling(int16_t enabled, uint8_t *polling)
{
    *polling = (uint8_t)enabled;
}

void w2d_pollEvents(uint8_t *polling, int16_t *depth, uint32_t *handler, uint8_t *blocked, int16_t *pos, int16_t *origin, uint32_t *mask)
{
    if (*polling)
        W2D_CALL(w2d_l5_comm)();
    ++*depth;
    if (*handler && !*blocked)
        W2D_CALL(w2d_l5_cursorFn)((int16_t)(pos[0] - origin[0]), (int16_t)(pos[1] - origin[1]));
    if ((*mask & 0x40) && *depth <= 1)
        W2D_CALL(w2d_l5_timer)();
    if ((*mask & 0x2d861f) && *depth <= 1)
        W2D_CALL(w2d_l5_mouse)();
    if ((*mask & 0x20) && *depth <= 1)
        W2D_CALL(w2d_l5_keys)();
    --*depth;
    W2D_CALL(w2d_l5_display)();
    if (*polling)
        W2D_CALL(w2d_l5_comm)();
    W2D_CALL(w2d_l5_sound)();
    W2D_CALL(w2d_l5_edit)();
    W2D_CALL(w2d_l5_controls)();
    if (*polling)
        W2D_CALL(w2d_l5_comm)();
}

int16_t w2d_xEventPump(uint32_t *extras, uint32_t *handler, const uint8_t *source, const uint8_t *empty, uint8_t *local)
{
    int16_t result = 0;
    W2D_CALL(w2d_l5_flush)();
    for (;;) {
        uint32_t address;
        W2D_CALL(w2d_l5_poll)();
        address = W2D_CALL(w2d_l5_next)();
        /* DOS copies from 0000:0000 even if the queue was empty. */
        if (address)
            memcpy(local, source + (uint16_t)(address - 0x4573a662UL), 22);
        else
            memcpy(local, empty, 22);
        if (extras[0] && W2D_CALL(w2d_l5_extra0)(local))
            continue;
        if (extras[1] && W2D_CALL(w2d_l5_extra1)(local))
            continue;
        if (extras[2] && W2D_CALL(w2d_l5_extra2)(local))
            continue;
        if (extras[3] && W2D_CALL(w2d_l5_extra3)(local))
            continue;
        if (*handler)
            result = W2D_CALL(w2d_l5_mainEvent)(local);
        if (result || !*handler)
            return result;
    }
}
