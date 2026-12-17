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

/* 34ca:0001  Sage4.1/flic.cpp:664. Skip relative to previous run, zero count means 256 colors, three bytes each. */
void w2d_flicDecodeColor(uint8_t *data, uint16_t *calls)
{
    uint16_t start = 0, off = 2;
    for (int j = 0; j < S(data, 0); ++j) {
        start += data[off++];
        uint16_t count = data[off++];
        if (!count)
            count = 256;
        w2d_l21_paletteRun(calls, 1, start, LO(16 + off), 0xc500, count);
        off += LO(3 * count);
        start += count;
    }
}

/* 34ca:0066  Select palette writer 3482:01fb for the shared packet decoder. */
void w2d_flicPalette256(uint32_t data, uint32_t screen, uint16_t *calls)
{
    w2d_l21_decodeColors(calls, 1, LO(data), HI(data), LO(screen), HI(screen), 0x1fb, 0x2482);
}

/* 34ca:0080  Select palette writer 3482:027f for the shared packet decoder. */
void w2d_flicPalette64(uint32_t data, uint32_t screen, uint16_t *calls)
{
    w2d_l21_decodeColors(calls, 1, LO(data), HI(data), LO(screen), HI(screen), 0x27f, 0x2482);
}

/* 34ca:009a  Sage4.1/flic.cpp:692. Ignore packet count, stop at width, negative size copies literal pixels. */
void w2d_flicDecodeByteRun(uint8_t *data, uint8_t *movie, uint16_t *calls)
{
    int off = 0;
    for (int line = 0; line < S(movie, 10); ++line) {
        uint16_t x = W(movie, 136), y = W(movie, 138);
        y += LO(line);
        ++off;
        while ((int16_t)x < (int16_t)(W(movie, 136) + W(movie, 8))) {
            int size = (int8_t)data[off++];
            if (size < 0) {
                size = -size;
                w2d_l21_literal(calls, 1, x, y, LO(off & 15), LO(0xc501 + off / 16), LO(size));
                off += size;
            } else {
                w2d_l21_fillPixels(calls, 2, x, y, data[off++], LO(size));
            }
            x += LO(size);
        }
    }
}

/* 34ca:0189  Byte delta. Initial skipped lines, per-row packet count, negative runs repeat a byte. */
void w2d_flicDecodeLineDelta(uint8_t *data, uint8_t *movie, uint16_t *calls)
{
    int off = 4;
    for (int line = 0; line < S(data, 2); ++line) {
        uint16_t x = W(movie, 136), y = W(movie, 138);
        y += LO(W(data, 0) + line);
        int packets = data[off++];
        for (int j = 0; j < packets; ++j) {
            x += data[off++];
            int size = (int8_t)data[off++];
            if (size < 0) {
                size = -size;
                w2d_l21_fillPixels(calls, 2, x, y, data[off++], LO(size));
            } else {
                w2d_l21_literal(calls, 1, x, y, LO(off & 15), LO(0xc501 + off / 16), LO(size));
                off += size;
            }
            x += LO(size);
        }
    }
}

/* 34ca:02c3  Sage4.1/flic.cpp:734. Signed line skips, odd trailing pixel and signed word-sized runs. DOS passes low Y in AL. */
void w2d_flicDecodeDelta(uint8_t *data, uint8_t *movie, uint16_t *calls)
{
    uint16_t x = W(movie, 136), y = W(movie, 138);
    int off = 2, lines = S(data, 0);
    do {
        int packets = S(data, off);
        off += 2;
        if (packets < 0) {
            if (packets & 0x4000) {
                y -= LO(packets);
                continue;
            }
            w2d_l21_putPixel(calls, 3, LO(packets & 255), LO(x + W(movie, 8) - 1), LO((packets & 0xff00) | (y & 255)));
            packets = S(data, off);
            off += 2;
        }
        uint16_t col = x;
        while (packets-- > 0) {
            col += data[off++];
            int run = (int8_t)data[off++];
            if (run < 0) {
                w2d_l21_fillPairs(calls, 2, col, y, W(data, off), LO(-run));
                off += 2;
                col += LO(-2 * run);
            } else {
                w2d_l21_literal(calls, 1, col, y, LO(off & 15), LO(0xc501 + off / 16), LO(run * 2));
                off += run * 2;
                col += LO(run * 2);
            }
        }
        ++y;
        --lines;
    } while (lines > 0);
}

/* 34ca:043e  Sage4.1/flic.cpp:812. Zero word pairs per row, odd width emits a final black pixel, screen origin applied. */
void w2d_flicDecodeBlack(uint8_t *movie, uint16_t *calls)
{
    uint16_t x = W(movie, 136), y = W(movie, 138);
    int w = S(movie, 8);
    for (int j = 0; j < S(movie, 10); ++j) {
        w2d_l21_fillPairs(calls, 1, x, LO(y + j), 0, LO(w / 2));
        if (w & 1)
            w2d_l21_putPixel(calls, 2, LO(x + w - 1), LO(y + j), 0);
    }
}

/* 34ca:04b3  Sage4.1/flic.cpp:838. One copy per row, source stride equals width, destination Y increments. */
void w2d_flicDecodeLiteral(uint32_t data, uint8_t *movie, uint16_t *calls)
{
    uint16_t x = W(movie, 136), y = W(movie, 138);
    int w = S(movie, 8);
    for (int j = 0; j < S(movie, 10); ++j) {
        w2d_l21_literal(calls, 1, x, LO(y + j), LO(data), HI(data), LO(w));
        uint32_t sum = LO(data) + (uint32_t)w;
        data = ((HI(data) + (sum >> 4)) << 16) | (sum & 15);
    }
}

/* 34ca:051e  _flic_open in linked-donor-symbols.tsv. Sage4.1/flic.cpp:511. Read 128-byte header and seek AF12. DOS also converts AF11 ticks at 70 Hz. */
int16_t w2d_flicOpen(uint8_t *movie, uint32_t path, uint8_t *aborted, uint16_t *width, uint16_t *calls)
{
    *aborted = 0;
    memset(movie, 0, 140);
    int16_t status = (int16_t)w2d_l21_openFile(calls, 1, LO(path), HI(path));
    W(movie, 128) = calls[60];
    if (status < 0)
        return status;
    status = (int16_t)w2d_l21_readHeader(calls, 2, W(movie, 128));
    memcpy(movie, &calls[64], 128);
    if (status >= 0) {
        *width = W(movie, 8);
        D(movie, 132) = path;
        if (W(movie, 4) == 0xaf12) {
            w2d_l21_seekMovie(calls, 3, W(movie, 128), W(movie, 80), W(movie, 82), 0);
            return 0;
        }
        if (W(movie, 4) == 0xaf11) {
            D(movie, 80) = 128;
            D(movie, 16) = (uint32_t)((int32_t)(D(movie, 16) * 1000u) / 70);
            return 0;
        }
        status = -3;
    }
    w2d_l21_closeMovie(calls, 4);
    return status;
}

/* 34ca:05f2  _flic_close in linked-donor-symbols.tsv. Sage4.1/flic.cpp:266. Close the handle at +128 then clear the 140-byte DOS movie record. */
void w2d_flicClose(uint8_t *movie, uint16_t *calls)
{
    w2d_l21_closeFile(calls, 1, W(movie, 128));
    memset(movie, 0, 140);
}

/* 34ca:0617  Sage4.1/flic.cpp:627. Advance by chunk length, dispatch type at +4, pass payload at +6 then blit the frame. */
int16_t w2d_flicDecodeFrame(uint8_t *data, uint8_t *movie, uint8_t *frame, uint8_t *buffer, uint16_t *handle, uint16_t *width, uint16_t *calls)
{
    int off = 0;
    for (int i = 0; i < S(frame, 6); ++i) {
        if (buffer[0])
            w2d_l21_mapPage(calls, 1, W(buffer, 1));
        uint16_t payload = LO((off + 6) & 15), page = LO(0xc501 + (off + 6) / 16);
        switch (W(data, off + 4)) {
        case 4: w2d_l21_palette256(calls, 2, payload, page); break;
        case 7: w2d_l21_delta(calls, 3, payload, page); break;
        case 11: w2d_l21_palette64(calls, 4, payload, page); break;
        case 12: w2d_l21_lineDelta(calls, 5, payload, page); break;
        case 13: w2d_l21_black(calls, 6, payload, page); break;
        case 15: w2d_l21_byteRun(calls, 7, payload, page); break;
        case 16: w2d_l21_uncompressed(calls, 8, payload, page); break;
        }
        off += (int)D(data, off);
    }
    w2d_l21_position(calls, 9, W(movie, 136), W(movie, 138));
    uint32_t src = w2d_l21_frameAddressLong(calls, 10, *handle);
    w2d_l21_blit(calls, 11, LO(src), HI(src), *width, W(movie, 10), 0);
    return 0;
}

/* 34ca:07ae  _flic_next_frame in linked-donor-symbols.tsv. Sage4.1/flic.cpp:575. Require F1FA, subtract the 16-byte frame header and release the payload after reading. */
int16_t w2d_flicNextFrame(uint8_t *movie, uint32_t *current, uint16_t *calls)
{
    int16_t status = (int16_t)w2d_l21_readFrame(calls, 1, W(movie, 128));
    if (status < 0)
        return status;
    if (calls[62] != 0xf1fa)
        return -4;
    int32_t bytes = (int32_t)D(calls, 60) - 16;
    if (bytes <= 0)
        return status;
    status = (int16_t)w2d_l21_allocateChunk(calls, 2, LO(bytes), HI(bytes));
    if (status < 0)
        return status;
    status = (int16_t)w2d_l21_loadChunk(calls, 3, W(movie, 128));
    if (status >= 0) {
        *current = 0xb200fdde;
        status = (int16_t)w2d_l21_decodeFrame(calls, 4);
    }
    w2d_l21_releaseChunk(calls, 5);
    return status;
}

/* 34ca:085a  Multiply milliseconds by tick frequency with 32-bit wrap before unsigned division. */
uint32_t w2d_flicDeadline(uint32_t delay, uint32_t *rate, uint16_t *calls)
{
    uint32_t now = w2d_l21_clockLong(calls, 1, 0x6c0c, 0x4573);
    return now + delay * *rate / 1000u;
}

/* 34ca:0894  Poll while below deadline. Input events 5 and 1 interrupt enabled playback. */
int16_t w2d_flicWait(uint32_t until, uint8_t *enabled, uint16_t *kind, uint16_t *calls)
{
    do {
        w2d_l21_idle(calls, 1);
        if (*enabled) {
            uint32_t event = w2d_l21_eventLong(calls, 2);
            if (event && (*kind == 5 || *kind == 1))
                return -10;
            w2d_l21_mouseUpdate(calls, 3);
            w2d_l21_yieldTime(calls, 4);
        }
    } while (w2d_l21_clockLong(calls, 5, 0x6c0c, 0x4573) < until);
    return 0;
}

/* 34ca:08f3  _flic_play_once in linked-donor-symbols.tsv. Schedule, decode, notify and wait for each frame. Only wait failures set the abort byte. */
int16_t w2d_flicPlayOnce(uint8_t *movie, uint8_t *aborted, uint16_t *calls)
{
    int16_t status = 0;
    for (uint16_t i = 0; i < W(movie, 6); ++i) {
        uint32_t deadline = w2d_l21_deadlineLong(calls, 1, W(movie, 16), W(movie, 18));
        w2d_l21_pumpEvents(calls, 2);
        status = (int16_t)w2d_l21_nextMovie(calls, 3);
        if (status < 0)
            break;
        w2d_l21_pumpEvents(calls, 2);
        w2d_l21_frameEvent(calls, 4, i);
        status = (int16_t)w2d_l21_waitMovie(calls, 5, LO(deadline), HI(deadline));
        if (status < 0) {
            *aborted = 1;
            break;
        }
    }
    return status;
}

/* 34ca:0960  Sage4.1/flic.cpp:552. Seek to frame one, read its header, add its length to obtain the next offset. */
int16_t w2d_flicFillFrame2(uint8_t *movie, uint16_t *calls)
{
    w2d_l21_seekMovie(calls, 1, W(movie, 128), W(movie, 80), W(movie, 82), 0);
    int16_t status = (int16_t)w2d_l21_readFrame(calls, 2, W(movie, 128));
    if (status < 0)
        return status;
    D(movie, 84) = D(movie, 80) + D(calls, 60);
    return 0;
}

/* 34ca:09b0  _flic_play_loop in linked-donor-symbols.tsv. Play the first frame once, loop from the second offset until interrupted or decoding fails. */
int16_t w2d_flicPlayLoop(uint8_t *movie, uint8_t *aborted, uint16_t *calls)
{
    if (!D(movie, 84))
        w2d_l21_findFrame2(calls, 1);
    w2d_l21_seekMovie(calls, 2, W(movie, 128), W(movie, 80), W(movie, 82), 0);
    uint32_t deadline = w2d_l21_deadlineLong(calls, 3, W(movie, 16), W(movie, 18));
    int16_t status = (int16_t)w2d_l21_loopNext(calls, 4);
    if (status < 0)
        return status;
    w2d_l21_frameEvent(calls, 5, 0);
    for (;;) {
        w2d_l21_seekMovie(calls, 2, W(movie, 128), W(movie, 84), W(movie, 86), 0);
        for (uint16_t i = 0; i < W(movie, 6); ++i) {
            w2d_l21_pumpEvents(calls, 6);
            if ((int16_t)w2d_l21_waitMovie(calls, 7, LO(deadline), HI(deadline)) < 0) {
                *aborted = 1;
                return 0;
            }
            status = (int16_t)w2d_l21_loopNext(calls, 4);
            if (status < 0)
                return status;
            w2d_l21_frameEvent(calls, 5, i);
            deadline = w2d_l21_deadlineLong(calls, 3, W(movie, 16), W(movie, 18));
        }
    }
}

/* 34ca:0a8e  Sage4.1/flic.cpp:488. DOS status -5 and -6 use errno, other negatives index a table of far pointers. */
uint32_t w2d_flicErrorString(int16_t status, uint16_t *errorCode, uint32_t *table, uint16_t *calls)
{
    if (status >= 0)
        return 0x45736cbd;
    if (status == -5 || status == -6)
        return w2d_l21_errorLong(calls, 1, *errorCode);
    int index = -status - 1;
    return index > 9 ? 0x45736cc5 : table[index];
}
