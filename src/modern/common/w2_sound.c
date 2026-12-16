#include "w2_sound.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

struct W2Sound {
    HWAVEOUT out;
    HANDLE done;       /* set by the driver whenever it returns a buffer */
    WAVEHDR header;    /* the sample being heard */
    int heard, flags;  /* its slot (-1 for none) and how it was started: ds:0x37a0 and ds:0x37a7 */
    uint8_t *samples[W2_SOUND_SLOTS];
    size_t count[W2_SOUND_SLOTS];
};

W2Sound *w2_soundOpen(void)
{
    W2Sound *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    WAVEFORMATEX format = {WAVE_FORMAT_PCM, 1, W2_SOUND_RATE, W2_SOUND_RATE, 1, 8, 0};
    s->heard = -1;
    s->done = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (s->done && waveOutOpen(&s->out, WAVE_MAPPER, &format, (DWORD_PTR)s->done, 0, CALLBACK_EVENT) ==
        MMSYSERR_NOERROR) return s;
    if (s->done) CloseHandle(s->done);
    free(s);
    return NULL;
}

/* 255e:06f7 once the driver is done with the buffer. */
static void finish(W2Sound *s)
{
    int slot = s->heard;
    if (slot < 0) return;
    waveOutUnprepareHeader(s->out, &s->header, sizeof(s->header));
    memset(&s->header, 0, sizeof(s->header));
    s->heard = -1;
    if (s->flags & W2_SOUND_FREE_AFTER) w2_soundUnload(s, slot);
    s->flags = 0;
}

static void cut_off(W2Sound *s)
{
    if (s->heard < 0) return;
    waveOutReset(s->out);   /* returns the buffer before it comes back */
    finish(s);
}

void w2_soundClose(W2Sound *s)
{
    if (!s) return;
    cut_off(s);
    waveOutClose(s->out);
    CloseHandle(s->done);
    for (int i = 0; i < W2_SOUND_SLOTS; ++i) free(s->samples[i]);
    free(s);
}

int w2_soundLoadBytes(W2Sound *s, const uint8_t *samples, size_t count)
{
    if (!s || !samples || !count) return -1;
    if (s->heard >= 0 && !w2_soundPlaying(s)) finish(s);
    int slot = W2_SOUND_SLOTS - 1;
    while (slot >= 0 && s->samples[slot]) --slot;
    if (slot < 0) return -1;
    if (count > W2_SOUND_MAX_BYTES) count = W2_SOUND_MAX_BYTES;   /* the length is a word in the original */
    s->samples[slot] = malloc(count);
    if (!s->samples[slot]) return -1;
    memcpy(s->samples[slot], samples, count);
    s->count[slot] = count;
    return slot;
}

void w2_soundUnload(W2Sound *s, int slot)
{
    if (!s || slot < 0 || slot >= W2_SOUND_SLOTS) return;
    if (slot == s->heard) {
        s->flags = 0;
        cut_off(s);
    }
    free(s->samples[slot]);
    s->samples[slot] = NULL;
    s->count[slot] = 0;
}

int w2_soundPlaying(const W2Sound *s)
{
    return s && s->heard >= 0 && !(s->header.dwFlags & WHDR_DONE);
}

void w2_soundWait(W2Sound *s)
{
    if (!s || s->heard < 0) return;
    /* A device that stops answering (unplugged) must not hang the game: give up a second after the end. */
    DWORD limit = (DWORD)(s->count[s->heard] * 1000 / W2_SOUND_RATE) + 1000, start = GetTickCount();
    while (w2_soundPlaying(s)) {
        DWORD passed = GetTickCount() - start;
        if (passed >= limit) break;
        WaitForSingleObject(s->done, limit - passed);
    }
    if (w2_soundPlaying(s)) cut_off(s);
    else finish(s);
}

void w2_soundPlay(W2Sound *s, int slot, int flags)
{
    if (!s || slot < 0 || slot >= W2_SOUND_SLOTS || !s->samples[slot]) return;
    w2_soundWait(s);
    if (!s->samples[slot]) return;   /* the wait freed this very slot */
    s->header.lpData = (LPSTR)s->samples[slot];
    s->header.dwBufferLength = (DWORD)s->count[slot];
    s->heard = slot;
    s->flags = flags;
    if (waveOutPrepareHeader(s->out, &s->header, sizeof(s->header)) != MMSYSERR_NOERROR ||
        waveOutWrite(s->out, &s->header, sizeof(s->header)) != MMSYSERR_NOERROR) finish(s);
}

#else

/* No wave output outside Windows yet: no device, so nothing is ever loaded. */
W2Sound *w2_soundOpen(void) { return NULL; }
void w2_soundClose(W2Sound *sound) { (void)sound; }
int w2_soundLoadBytes(W2Sound *sound, const uint8_t *samples, size_t count)
{
    (void)sound, (void)samples, (void)count;
    return -1;
}
void w2_soundUnload(W2Sound *sound, int slot) { (void)sound, (void)slot; }
void w2_soundPlay(W2Sound *sound, int slot, int flags) { (void)sound, (void)slot, (void)flags; }
int w2_soundPlaying(const W2Sound *sound) { (void)sound; return 0; }
void w2_soundWait(W2Sound *sound) { (void)sound; }

#endif

int w2_soundLoad(W2Sound *sound, const char *path)
{
    if (!sound) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    uint8_t *bytes = malloc(W2_SOUND_MAX_BYTES);
    size_t count = bytes ? fread(bytes, 1, W2_SOUND_MAX_BYTES, f) : 0;
    fclose(f);
    int slot = w2_soundLoadBytes(sound, bytes, count);
    free(bytes);
    return slot;
}
