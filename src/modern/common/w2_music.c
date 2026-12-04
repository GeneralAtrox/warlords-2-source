#include "w2_music.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

static uint32_t be32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* Finds the EVNT chunk of the first XMID form, walking FORM and CAT. */
static const uint8_t *find_events(const uint8_t *p, const uint8_t *end, size_t *size)
{
    while (end - p >= 8) {
        uint32_t length = be32(p + 4);
        if (length > (size_t)(end - p) - 8) return NULL;
        if (!memcmp(p, "EVNT", 4)) {
            *size = length;
            return p + 8;
        }
        if ((!memcmp(p, "FORM", 4) || !memcmp(p, "CAT ", 4)) && length >= 4) {
            const uint8_t *found = find_events(p + 12, p + 8 + length, size);
            if (found) return found;
        }
        p += 8 + length + (length & 1);
    }
    return NULL;
}

static int read_varlen(const uint8_t **p, const uint8_t *end, uint32_t *value)
{
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        if (*p >= end) return 0;
        uint8_t b = *(*p)++;
        v = v << 7 | (b & 0x7F);
        if (!(b & 0x80)) {
            *value = v;
            return 1;
        }
    }
    return 0;
}

static int add(W2Song *s, size_t *capacity, uint32_t tick, uint8_t a, uint8_t b, uint8_t c, uint8_t length)
{
    if (s->count == *capacity) {
        size_t grown = *capacity ? *capacity * 2 : 256;
        W2MidiEvent *more = realloc(s->events, grown * sizeof(*more));
        if (!more) return 0;
        s->events = more;
        *capacity = grown;
    }
    W2MidiEvent *e = &s->events[s->count++];
    e->tick = tick;
    e->message[0] = a;
    e->message[1] = b;
    e->message[2] = c;
    e->length = length;
    if (tick > s->ticks) s->ticks = tick;
    return 1;
}

static int by_time(const void *a, const void *b)
{
    const W2MidiEvent *x = a, *y = b;
    if (x->tick != y->tick) return x->tick < y->tick ? -1 : 1;
    /* Note-offs first, so a note ending and restarting on one tick sounds. */
    int xo = (x->message[0] & 0xF0) == 0x80, yo = (y->message[0] & 0xF0) == 0x80;
    if (xo != yo) return yo - xo;
    return x < y ? -1 : x > y;
}

int w2_songParseXmi(W2Song *s, const uint8_t *data, size_t size)
{
    memset(s, 0, sizeof(*s));
    size_t length = 0, capacity = 0;
    const uint8_t *p = find_events(data, data + size, &length);
    if (!p) return 0;
    const uint8_t *end = p + length;
    uint32_t tick = 0;
    while (p < end) {
        uint8_t status = *p++;
        if (status < 0x80) {            /* a delay: consecutive bytes below 128 add up */
            tick += status;
            continue;
        }
        uint8_t kind = status & 0xF0;
        uint32_t value;
        if (status == 0xFF) {
            if (p >= end) break;
            uint8_t meta = *p++;
            if (!read_varlen(&p, end, &value) || value > (size_t)(end - p)) break;
            p += value;
            if (meta == 0x2F) break;
        } else if (status == 0xF0 || status == 0xF7) {
            if (!read_varlen(&p, end, &value) || value > (size_t)(end - p)) break;
            p += value;
        } else if (kind == 0xC0 || kind == 0xD0) {
            if (p >= end || !add(s, &capacity, tick, status, p[0], 0, 2)) break;
            p += 1;
        } else {
            if (end - p < 2) break;
            uint8_t d1 = p[0], d2 = p[1];
            p += 2;
            if (kind == 0x90) {
                if (!read_varlen(&p, end, &value)) break;
                if (!add(s, &capacity, tick, status, d1, d2, 3) ||
                    !add(s, &capacity, tick + value, (uint8_t)(0x80 | (status & 15)), d1, 0, 3)) break;
            } else if (kind == 0xB0 && d1 >= 0x6E && d1 <= 0x78) {
                /* MIDPAK's own controllers (channel locks, loops, callbacks). */
            } else if (!add(s, &capacity, tick, status, d1, d2, 3)) break;
        }
    }
    if (!s->count) {
        w2_songFree(s);
        return 0;
    }
    qsort(s->events, s->count, sizeof(*s->events), by_time);
    return 1;
}

int w2_songLoadXmi(W2Song *song, const char *path)
{
    memset(song, 0, sizeof(*song));
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    uint8_t *data = NULL;
    long size = 0;
    int ok = !fseek(f, 0, SEEK_END) && (size = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) &&
        (data = malloc((size_t)size)) != NULL && fread(data, 1, (size_t)size, f) == (size_t)size &&
        w2_songParseXmi(song, data, (size_t)size);
    fclose(f);
    free(data);
    return ok;
}

void w2_songFree(W2Song *song)
{
    free(song->events);
    memset(song, 0, sizeof(*song));
}

#ifdef _WIN32
struct W2Music {
    W2Song song;
    int loop;
    volatile LONG stop, done;
    HMIDIOUT out;
    HANDLE thread, wake;
};

static void silence(HMIDIOUT out)
{
    for (int ch = 0; ch < 16; ++ch) {
        midiOutShortMsg(out, (DWORD)(0xB0 | ch) | 123 << 8);   /* all notes off */
        midiOutShortMsg(out, (DWORD)(0xB0 | ch) | 121 << 8);   /* reset controllers */
    }
}

static DWORD WINAPI play_thread(LPVOID context)
{
    W2Music *m = context;
    LARGE_INTEGER frequency, start, now;
    QueryPerformanceFrequency(&frequency);
    timeBeginPeriod(1);
    do {
        QueryPerformanceCounter(&start);
        for (size_t i = 0; i < m->song.count && !m->stop; ++i) {
            const W2MidiEvent *e = &m->song.events[i];
            for (;;) {
                QueryPerformanceCounter(&now);
                double ms = (double)(now.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
                double due = e->tick * (1000.0 / 120.0);
                if (ms >= due || m->stop) break;
                WaitForSingleObject(m->wake, (DWORD)(due - ms > 1 ? due - ms : 1));
            }
            if (m->stop) break;
            DWORD msg = e->message[0] | (DWORD)e->message[1] << 8;
            if (e->length == 3) msg |= (DWORD)e->message[2] << 16;
            midiOutShortMsg(m->out, msg);
        }
        silence(m->out);
    } while (m->loop && !m->stop);
    timeEndPeriod(1);
    InterlockedExchange(&m->done, 1);
    return 0;
}

W2Music *w2_musicPlay(const W2Song *song, int loop)
{
    if (!song || !song->count) return NULL;
    W2Music *m = calloc(1, sizeof(*m));
    if (!m) return NULL;
    m->song.events = malloc(song->count * sizeof(*song->events));
    if (!m->song.events || midiOutOpen(&m->out, MIDI_MAPPER, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        free(m->song.events);
        free(m);
        return NULL;
    }
    memcpy(m->song.events, song->events, song->count * sizeof(*song->events));
    m->song.count = song->count;
    m->song.ticks = song->ticks;
    m->loop = loop;
    m->wake = CreateEventA(NULL, FALSE, FALSE, NULL);
    m->thread = CreateThread(NULL, 0, play_thread, m, 0, NULL);
    if (!m->thread) {
        midiOutClose(m->out);
        free(m->song.events);
        free(m);
        return NULL;
    }
    SetThreadPriority(m->thread, THREAD_PRIORITY_ABOVE_NORMAL);
    return m;
}

int w2_musicPlaying(W2Music *m) { return m && !m->done; }

void w2_musicStop(W2Music *m)
{
    if (!m) return;
    InterlockedExchange(&m->stop, 1);
    SetEvent(m->wake);
    WaitForSingleObject(m->thread, 2000);
    CloseHandle(m->thread);
    CloseHandle(m->wake);
    silence(m->out);
    midiOutReset(m->out);
    midiOutClose(m->out);
    free(m->song.events);
    free(m);
}
#else
W2Music *w2_musicPlay(const W2Song *song, int loop)
{
    (void)song;
    (void)loop;
    return NULL;
}
int w2_musicPlaying(W2Music *m) { (void)m; return 0; }
void w2_musicStop(W2Music *m) { (void)m; }
#endif
