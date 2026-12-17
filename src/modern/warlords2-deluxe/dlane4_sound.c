#include <string.h>

#include "dlane4_sound.h"
#include "dlane4_calls.h"
#include "dlane4_layout.h"

/* 1a7f:04ee: whether music is on (this release's _xSndUnloadMusic keeps the music loaded). */
int16_t w2d_xSndUnloadMusic(const uint8_t *snd)
{
    return snd[DL4_MUSIC_ON];
}

/* 1a7f:0593: music back on, unless it is off for good. */
void w2d_xMidiOn(uint8_t *snd)
{
    if (!snd[DL4_MIDI_DISABLED])
        snd[DL4_MUSIC_ON] = 1;
}

/* 1a7f:0c40: digital sound back on, unless it is off for good. */
void w2d_xDigiOn(uint8_t *snd)
{
    if (!snd[DL4_DIGI_DISABLED])
        snd[DL4_DIGI_ON] = 1;
}

/* 1a7f:0575: music is on and MIDPAK reports the sequence playing (status 1). */
uint8_t w2d_xSndIsMusicPlaying(const uint8_t *snd)
{
    return snd[DL4_MUSIC_ON] && W2D_CALL(w2d_l4_s_SequenceStatus)() == 1;
}

/* 1a7f:0e33: any digital channel active. */
uint8_t w2d_xIsDigiOn(const uint8_t *chan)
{
    for (int i = 0; i < DL4_CHANNELS; ++i)
        if (chan[i * DL4_CHANNEL_BYTES + DL4_CH_ACTIVE])
            return 1;
    return 0;
}

/* 1a7f:0e57: the far address of channel record `channel` in the table at `channels` (no range check). */
uint32_t w2d_xDigiChannel(uint32_t channels, int16_t channel)
{
    const uint16_t offset = (uint16_t)(channels + (uint32_t)(uint16_t)channel * DL4_CHANNEL_BYTES);
    return (uint32_t)(uint16_t)(channels >> 16) << 16 | offset;
}

/* 1a7f:054a: stop the music; no sequence afterwards. */
void w2d_xSndStopMusic(uint8_t *snd)
{
    if (!snd[DL4_MUSIC_ON])
        return;
    W2D_CALL(w2d_l4_s_MidiStop)();
    /* The original then calls _xSndUnloadMusic when flags bit 1 is set: it unloads nothing in this release. */
    dl4_put(snd, DL4_SEQUENCE, -1);
    dl4_put(snd, DL4_MUSIC_FLAGS, 0);
}

/* 1a7f:04fa: play `sequence` of the music loaded in the buffer, with `flags` (bit 0 loop, bit 1 unload). */
void w2d_xSndPlayMusic(uint8_t *snd, const uint8_t *chan, int16_t sequence, int16_t flags)
{
    if (!snd[DL4_MUSIC_ON])
        return;
    if (w2d_xSndIsMusicPlaying(snd))
        w2d_xSndStopMusic(snd);
    dl4_put(snd, DL4_SEQUENCE, sequence);
    if (W2D_CALL(w2d_l4_s_RegisterXmidi)(dl4_long(snd, DL4_MUSIC_BUFFER), dl4_long(chan, DL4_MUSIC_LENGTH)) != 0) {
        W2D_CALL(w2d_l4_s_PlaySequence)(sequence);
        dl4_put(snd, DL4_MUSIC_FLAGS, flags);
    }
}

/* 1a7f:05a4: music off (stopping it), unless it is off for good already. */
void w2d_xMidiOff(uint8_t *snd)
{
    if (snd[DL4_MIDI_DISABLED])
        return;
    if (w2d_xSndIsMusicPlaying(snd))
        w2d_xSndStopMusic(snd);
    snd[DL4_MUSIC_ON] = 0;
}

/* 1a7f:05c1: far memory for MIDPAK; the block's offset over 16, or -1 when there is none. */
int16_t w2d_memalloc(uint32_t size)
{
    const uint32_t block = W2D_CALL(w2d_l4_s_farmalloc)(size);
    if (block == 0)
        return -1;
    return (int16_t)((int16_t)(uint16_t)block >> 4);
}

/* 1a7f:05f0: free what w2d_memalloc gave (the paragraph times 16, sign-extended, as the far pointer). */
void w2d_memfree(int16_t paragraph)
{
    const int16_t offset = (int16_t)(uint16_t)((uint16_t)paragraph << 4);
    W2D_CALL(w2d_l4_s_farfree)((uint32_t)(int32_t)offset);
}

/* 1a7f:0628: stop the music and forget which music is loaded. */
void w2d_xStopMidi(uint8_t *snd)
{
    w2d_xSndStopMusic(snd);
    dl4_put(snd, DL4_MUSIC_ID, 0);
}

/* 1a7f:0750: move on to `sequence` of the music playing. Always 1. */
uint8_t w2d_xSegueSequence(uint8_t *snd, int16_t sequence)
{
    if (snd[DL4_MUSIC_ON] && w2d_xIsMidiOn(snd)) {
        W2D_CALL(w2d_l4_s_SegueSequence)(sequence, -1);
        dl4_put(snd, DL4_SEQUENCE, sequence);
    }
    return 1;
}

/* 1a7f:077f: fade the music to `volume` (at most the volume set) over `time`. */
void w2d_xMidiAlterVolume(const uint8_t *snd, int16_t volume, int16_t time)
{
    if (!snd[DL4_MUSIC_ON])
        return;
    if (volume > dl4_word(snd, DL4_MIDI_VOLUME))
        volume = dl4_word(snd, DL4_MIDI_VOLUME);
    W2D_CALL(w2d_l4_s_SetRelativeVolume)(volume, time);
}

/* 1a7f:07a6: set the music volume. */
void w2d_xMidiVolume(uint8_t *snd, int16_t volume)
{
    if (!snd[DL4_MUSIC_ON])
        return;
    dl4_put(snd, DL4_MIDI_VOLUME, volume);
    W2D_CALL(w2d_l4_s_SetRelativeVolume)(volume, 100);
}

/* 1a7f:07c6: wait (pumping events) until MIDPAK reports a callback trigger or the music stops. */
void w2d_xMidiWaitTrigger(const uint8_t *snd)
{
    uint16_t trigger = 0;
    if (!snd[DL4_MUSIC_ON])
        return;
    W2D_CALL(w2d_l4_s_ResetCallbackCounter)();
    while (trigger == 0 && w2d_xIsMidiOn(snd)) {
        W2D_CALL(w2d_l4_s_PumpEvents)();
        trigger = (uint16_t)W2D_CALL(w2d_l4_s_ReportCallbackTrigger)();
    }
}

/* 1a7f:0810: music is on and playing. */
uint8_t w2d_xIsMidiOn(const uint8_t *snd)
{
    if (!snd[DL4_MUSIC_ON])
        return 0;
    return w2d_xSndIsMusicPlaying(snd);
}

/* 1a7f:02f6: shut sound down: stop everything, unload both drivers, free the music buffer. */
void w2d_xSndEnd(uint8_t *snd, uint8_t *chan)
{
    if (w2d_xSndIsMusicPlaying(snd))
        w2d_xSndStopMusic(snd);
    w2d_xStopAllDigi(chan);
    W2D_CALL(w2d_l4_s_DigPakEnd)();
    W2D_CALL(w2d_l4_s_UnLoadMidPak)();
    W2D_CALL(w2d_l4_s_UnLoadDigPak)();
    if (dl4_long(snd, DL4_MUSIC_BUFFER) != 0)
        W2D_CALL(w2d_l4_s_farfree)(dl4_long(snd, DL4_MUSIC_BUFFER));
}

/* 1a7f:0332: once per tick: restart or stop music that ended, free samples that ended, refill streams. */
void w2d_xSndHousekeep(uint8_t *snd, uint8_t *chan, const uint8_t *frame, uint8_t *work)
{
    if (snd[DL4_HOUSEKEEPING])
        return;
    snd[DL4_HOUSEKEEPING] = 1;
    if (dl4_word(snd, DL4_SEQUENCE) != -1 && !w2d_xSndIsMusicPlaying(snd)) {
        const int16_t flags = dl4_word(snd, DL4_MUSIC_FLAGS);
        if (flags & 1)
            w2d_xSndPlayMusic(snd, chan, 0, flags);
        else
            w2d_xSndStopMusic(snd);
    }
    if (snd[DL4_DIGI_ON]) {
        W2D_CALL(w2d_l4_s_DigPakPoll)();
        for (int16_t i = 0; i < DL4_CHANNELS; ++i) {
            uint8_t *c = chan + i * DL4_CHANNEL_BYTES;
            if (c[DL4_CH_ACTIVE] && W2D_CALL(w2d_l4_s_TriggerStatus)(i) == 0) {
                c[DL4_CH_ACTIVE] = 0;
                w2d_xDigiUnloadSample(chan, work, dl4_word(c, DL4_CH_ID), 0);
            } else if (c[DL4_CH_ACTIVE] && c[DL4_CH_KIND] == 4) {
                w2d_xDigiRefillStream(snd, chan, frame, work, i);
            }
        }
    }
    snd[DL4_HOUSEKEEPING] = 0;
}

/* The end of a stream's file was reached at `at` (count bytes read into the half): loop to the start of the
 * sample's data, or fill the rest with silence (0x80), first telling DIGPAK the channel ends when `notify` is
 * the channel (-1: not). Returns 1 when the stream ended (no loop). */
static int refill_tail(const uint8_t *snd, const uint8_t *c, uint8_t *rec, uint32_t at, int32_t count,
                       int16_t notify)
{
    const int16_t file = dl4_word(c, DL4_CH_FILE), block = dl4_word(c, DL4_CH_BLOCK);
    const uint32_t tail = (at & 0xffff0000u) | (uint16_t)(at + (uint32_t)count);
    int ended = 0;
    if (!W2D_CALL(w2d_l4_s_GetRecordSample)(0x11, dl4_word(c, DL4_CH_ID), rec))
        rec[DL4S_REC_LOOP] = 0;
    if (rec[DL4S_REC_LOOP]) {
        const int16_t skip = dl4_word(snd, DL4_SAMPLE_SKIP + 2 * (int8_t)rec[DL4S_REC_TYPE]);
        W2D_CALL(w2d_l4_s_xFileSeek)(file, (uint32_t)(int32_t)skip, 0);
        W2D_CALL(w2d_l4_s_xLockBlock)(block);
        W2D_CALL(w2d_l4_s_xFileReadFar)(file, tail, (uint16_t)(DL4S_STREAM_HALF - count));
    } else {
        ended = 1;
        if (notify >= 0)
            W2D_CALL(w2d_l4_s_DigPakFill)(notify, 1);
        W2D_CALL(w2d_l4_s_xLockBlock)(block);
        W2D_CALL(w2d_l4_s_memset)(tail, 0x80, (uint16_t)(DL4S_STREAM_HALF - count));
    }
    W2D_CALL(w2d_l4_s_xUnlockBlock)(block);
    return ended;
}

/* Read the next part of a stream's file into the half at `at`; the count read (sign-extended). */
static int32_t refill_read(const uint8_t *c, uint32_t at)
{
    const int16_t block = dl4_word(c, DL4_CH_BLOCK);
    int32_t count;
    W2D_CALL(w2d_l4_s_xLockBlock)(block);
    count = W2D_CALL(w2d_l4_s_xFileReadFar)(dl4_word(c, DL4_CH_FILE), at, DL4S_STREAM_HALF);
    W2D_CALL(w2d_l4_s_xUnlockBlock)(block);
    return count;
}

/* 1a7f:0e67: a streamed sample's channel: once DIGPAK plays the other half of the two-half buffer in the
 * EMS frame, refill the half just played from the file (looping or ending with silence). */
void w2d_xDigiRefillStream(uint8_t *snd, uint8_t *chan, const uint8_t *frame, uint8_t *work, int16_t channel)
{
    uint8_t *c = chan + channel * DL4_CHANNEL_BYTES;
    const uint32_t first = dl4_long(frame, 0);
    const uint32_t second = (first & 0xffff0000u) | (uint16_t)(first + DL4S_STREAM_HALF);
    uint32_t refilled;
    int32_t count;
    if (dl4_long(c, DL4_CH_HALF) == first) {
        if ((uint16_t)dl4_word(c, DL4_CH_START) >= (uint16_t)second)
            return;
        if (snd[DL4_CHANNEL_FRESH + channel]) {
            snd[DL4_CHANNEL_FRESH + channel] = 0;
            W2D_CALL(w2d_l4_s_DigPakFill)(channel, 1);
            W2D_CALL(w2d_l4_s_xLockBlock)(dl4_word(c, DL4_CH_BLOCK));
            W2D_CALL(w2d_l4_s_memset)(second, 0x80, DL4S_STREAM_HALF);
            W2D_CALL(w2d_l4_s_xUnlockBlock)(dl4_word(c, DL4_CH_BLOCK));
            return;
        }
        snd[DL4_CHANNEL_FRESH + channel] = 0;
        refilled = second;
        count = refill_read(c, second);
        if (count < DL4S_STREAM_HALF)
            refill_tail(snd, c, work, second, count, channel);
    } else {
        if ((uint16_t)dl4_word(c, DL4_CH_START) < (uint16_t)second)
            return;
        refilled = first;
        count = refill_read(c, first);
        if (count < DL4S_STREAM_HALF && refill_tail(snd, c, work, first, count, -1))
            snd[DL4_CHANNEL_FRESH + channel] = 1;
    }
    dl4_putLong(c, DL4_CH_HALF, refilled);
    memset(work, 0, DL4S_REC_BYTES);
}
