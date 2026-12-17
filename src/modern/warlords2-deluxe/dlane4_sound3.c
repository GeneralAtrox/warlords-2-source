#include <stdio.h>
#include <string.h>

#include "dlane4_sound.h"
#include "dlane4_calls.h"
#include "dlane4_layout.h"

/* Work layout of w2d_xDigiLoadSample. */
enum {
    /* 0x00: the sample resource record */
    LOAD_TRY = 0x2a,        /* 0x50: the path being tried */
    LOAD_NAME = 0x7a        /* 0x50: the sample file's path */
};

/* The file extension of sample `type` (snd+0x10 holds far pointers to the texts at ds:0x3874, block exts). */
static const char *sample_ext(const uint8_t *snd, const uint8_t *exts, int type)
{
    return (const char *)exts + ((uint16_t)dl4_word(snd, DL4S_SAMPLE_EXTS + 4 * type) - DL4S_EXTS_AT);
}

/* The file of sample record `rec` (kind 0): its name, behind pathfn's folder when it has one, with the first
 * sample extension whose file exists; that extension's type goes in the record. 0 when none exists. */
static int find_sample(const uint8_t *snd, const uint8_t *pathfn, const uint8_t *texts, const uint8_t *exts,
                       uint8_t *rec, char *probe, char *name)
{
    const char *base = (const char *)rec + DL4S_REC_NAME;
    int type;
    if (dl4_word(rec, DL4S_REC_PATH_ID) != 0 && dl4_long(pathfn, 0) != 0) {
        uint32_t folder;
        sprintf(probe, "%s", base);
        folder = W2D_CALL(w2d_l4_s_PathHook)(dl4_word(rec, DL4S_REC_PATH_ID), (const uint8_t *)probe);
        sprintf(name, "%s%s", (const char *)texts + ((uint16_t)folder - DL4S_TEXTS_AT), base);
    } else {
        sprintf(name, "%s", base);
    }
    for (type = 0; type < 3; ++type) {
        sprintf(probe, "%s%s", name, sample_ext(snd, exts, type));
        if (W2D_CALL(w2d_l4_s_xFileExists)((const uint8_t *)probe)) {
            rec[DL4S_REC_TYPE] = (uint8_t)type;
            break;
        }
    }
    if (type >= 3)
        return 0;
    strcpy(name, probe);
    return 1;
}

/* 1a7f:0826: load digital sample resource `id` into an EMS block (the first 0xfff8 bytes of a longer one,
 * which then streams from its open file); `keep` keeps it loaded. The block, or 0 when it cannot load. */
int16_t w2d_xDigiLoadSample(const uint8_t *snd, const uint8_t *frame, const uint8_t *pathfn,
                            const uint8_t *texts, const uint8_t *exts, uint8_t *work, int16_t id, int16_t keep)
{
    uint8_t *const rec = work;
    char *const probe = (char *)work + LOAD_TRY, *const name = (char *)work + LOAD_NAME;
    int16_t result = 0, file, block;
    int32_t length;
    if (!W2D_CALL(w2d_l4_s_GetRecordSample)(0x11, id, rec))
        goto done;
    if (rec[DL4S_REC_WAIT] && rec[DL4S_REC_LOOP])
        rec[DL4S_REC_LOOP] = 0;
    if (rec[DL4S_REC_KIND] == 0) {
        uint8_t kind;
        if (!find_sample(snd, pathfn, texts, exts, rec, probe, name))
            goto done;
        file = W2D_CALL(w2d_l4_s_xFileOpenSample)((uint8_t *)name, 0x8001);
        if (file < 0)
            goto done;
        length = (int32_t)W2D_CALL(w2d_l4_s_xFileLength)(file) -
                 dl4_word(snd, DL4_SAMPLE_HEAD + 2 * (int8_t)rec[DL4S_REC_TYPE]);
        W2D_CALL(w2d_l4_s_xFileClose)(file);
        if (length > 0x10000 && keep)
            goto done;
        if (length > 0xfff8)
            kind = 4;
        else if (rec[DL4S_REC_RESIDENT])
            kind = 1;
        else
            kind = keep ? 3 : 2;
        rec[DL4S_REC_KIND] = kind;
    } else if (rec[DL4S_REC_KIND] == 2) {
        /* The original then opens its name buffer, which this path never set (stack left-overs). */
        if (!keep) {
            result = dl4_word(rec, DL4S_REC_BLOCK);
            goto done;
        }
        rec[DL4S_REC_KIND] = 3;
    } else {
        if (rec[DL4S_REC_KIND] == 3 || rec[DL4S_REC_KIND] == 1)
            result = dl4_word(rec, DL4S_REC_BLOCK);
        goto done;
    }
    file = W2D_CALL(w2d_l4_s_xFileOpenSample)((uint8_t *)name, 0x8001);
    if (file < 0)
        goto done;
    length = (int32_t)W2D_CALL(w2d_l4_s_xFileLength)(file) -
             dl4_word(snd, DL4_SAMPLE_HEAD + 2 * (int8_t)rec[DL4S_REC_TYPE]);
    W2D_CALL(w2d_l4_s_xFileSeek)(file, (uint32_t)(int32_t)dl4_word(snd, DL4_SAMPLE_SKIP + 2 * (int8_t)rec[DL4S_REC_TYPE]),
                                 0);
    if (rec[DL4S_REC_KIND] == 4) {
        dl4_putLong(rec, DL4S_REC_SIZE, 0xfff8);
        block = W2D_CALL(w2d_l4_s_xAllocBlock)(0xfff8);
        dl4_put(rec, DL4S_REC_BLOCK, block);
        if (block == 0) {
            W2D_CALL(w2d_l4_s_xFileClose)(file);
            goto done;
        }
        dl4_putLong(rec, DL4S_REC_DATA, dl4_long(frame, 0));
        dl4_put(rec, DL4S_REC_FILE, file);
        W2D_CALL(w2d_l4_s_xLockBlock)(block);
        W2D_CALL(w2d_l4_s_xFileReadFar)(file, dl4_long(rec, DL4S_REC_DATA), (uint16_t)dl4_word(rec, DL4S_REC_SIZE));
        W2D_CALL(w2d_l4_s_xUnlockBlock)(block);
    } else {
        block = W2D_CALL(w2d_l4_s_xAllocBlock)((uint32_t)length);
        dl4_put(rec, DL4S_REC_BLOCK, block);
        if (block == 0) {
            W2D_CALL(w2d_l4_s_xFileClose)(file);
            goto done;
        }
        dl4_putLong(rec, DL4S_REC_DATA, dl4_long(frame, 0));
        dl4_putLong(rec, DL4S_REC_SIZE, (uint32_t)length);
        dl4_put(rec, DL4S_REC_FILE, -1);
        W2D_CALL(w2d_l4_s_xLockBlock)(block);
        W2D_CALL(w2d_l4_s_xFileReadFar)(file, dl4_long(rec, DL4S_REC_DATA), (uint16_t)dl4_word(rec, DL4S_REC_SIZE));
        W2D_CALL(w2d_l4_s_xUnlockBlock)(block);
        W2D_CALL(w2d_l4_s_xFileClose)(file);
    }
    W2D_CALL(w2d_l4_s_PutRecordSample)(0x11, id, rec);
    result = dl4_word(rec, DL4S_REC_BLOCK);
done:
    memset(work, 0, DL4S_LOAD_SAMPLE_WORK);
    return result;
}

/* Stop every active channel playing sample `id`, marking the channel's sample `kind`. */
static void stop_sample(uint8_t *chan, int16_t id, uint8_t kind)
{
    for (int16_t i = 0; i < DL4_CHANNELS; ++i) {
        uint8_t *c = chan + i * DL4_CHANNEL_BYTES;
        if (c[DL4_CH_ACTIVE] && dl4_word(c, DL4_CH_ID) == id) {
            W2D_CALL(w2d_l4_s_TriggerStop)(i);
            c[DL4_CH_KIND] = kind;
        }
    }
}

/* 1a7f:0b09: let sample `id` go: a streamed one always; a resident or kept one only when `release`; one still
 * playing stays loaded (its channels are stopped when released). */
void w2d_xDigiUnloadSample(uint8_t *chan, uint8_t *work, int16_t id, int16_t release)
{
    uint8_t *const rec = work;
    int playing = 0;
    for (int i = 0; i < DL4_CHANNELS; ++i) {
        const uint8_t *c = chan + i * DL4_CHANNEL_BYTES;
        if (c[DL4_CH_ACTIVE] && dl4_word(c, DL4_CH_ID) == id) {
            playing = 1;
            break;
        }
    }
    if (!W2D_CALL(w2d_l4_s_GetRecordSample)(0x11, id, rec))
        goto done;
    if (rec[DL4S_REC_KIND] == 4) {
        W2D_CALL(w2d_l4_s_xFreeBlock)(dl4_word(rec, DL4S_REC_BLOCK));
        W2D_CALL(w2d_l4_s_xFileClose)(dl4_word(rec, DL4S_REC_FILE));
        rec[DL4S_REC_KIND] = 0;
    } else if (rec[DL4S_REC_KIND] == 1 || rec[DL4S_REC_KIND] == 3) {
        const uint8_t after = rec[DL4S_REC_KIND] == 1 ? 0 : 2;
        if (!release)
            goto done;
        rec[DL4S_REC_KIND] = after;
        if (playing) {
            stop_sample(chan, id, after);
        } else {
            W2D_CALL(w2d_l4_s_xFreeBlock)(dl4_word(rec, DL4S_REC_BLOCK));
            rec[DL4S_REC_KIND] = 0;
        }
    } else if (!playing) {
        W2D_CALL(w2d_l4_s_xFreeBlock)(dl4_word(rec, DL4S_REC_BLOCK));
        rec[DL4S_REC_KIND] = 0;
    }
    W2D_CALL(w2d_l4_s_PutRecordSample)(0x11, id, rec);
done:
    memset(work, 0, DL4S_REC_BYTES);
}

/* 1a7f:0cae: play sample `id` (loading it) on a free channel at `rate` and `volume`. The channel, or -1. */
int16_t w2d_xPlayDigiAs(uint8_t *snd, uint8_t *chan, const uint8_t *frame, const uint8_t *pathfn,
                        const uint8_t *texts, const uint8_t *exts, uint8_t *work, int16_t id, int16_t rate,
                        int16_t volume)
{
    uint8_t *const rec = work;
    int16_t channel = -1, block;
    if (snd[DL4_DIGI_DISABLED])
        return -1;
    for (int16_t i = 0; i < DL4_CHANNELS; ++i) {
        if (!chan[i * DL4_CHANNEL_BYTES + DL4_CH_ACTIVE]) {
            channel = i;
            break;
        }
    }
    if (!w2d_xDigiLoadSample(snd, frame, pathfn, texts, exts, work, id, 0))
        return -1;
    if (!W2D_CALL(w2d_l4_s_GetRecordSample)(0x11, id, rec)) {
        memset(work, 0, DL4S_REC_BYTES);
        return -1;
    }
    block = dl4_word(rec, DL4S_REC_BLOCK);
    W2D_CALL(w2d_l4_s_xLockBlock)(block);
    channel = W2D_CALL(w2d_l4_s_TriggerSoundChannel)(channel, dl4_long(rec, DL4S_REC_DATA),
                                                       dl4_word(rec, DL4S_REC_SIZE),
                                                       rec[DL4S_REC_LOOP] || rec[DL4S_REC_KIND] == 4 ? 0 : 1,
                                                       volume, rate);
    if (channel >= 0) {
        uint8_t *c = chan + channel * DL4_CHANNEL_BYTES;
        const uint32_t first = dl4_long(frame, 0);
        c[DL4_CH_ACTIVE] = 1;
        dl4_putLong(c, DL4_CH_SIZE, dl4_long(rec, DL4S_REC_SIZE));
        c[DL4_CH_KIND] = rec[DL4S_REC_KIND];
        dl4_put(c, DL4_CH_FILE, dl4_word(rec, DL4S_REC_FILE));
        dl4_put(c, DL4_CH_BLOCK, block);
        dl4_put(c, DL4_CH_ID, dl4_word(rec, DL4S_REC_ID));
        if (rec[DL4S_REC_KIND] == 4) {
            dl4_putLong(c, DL4_CH_HALF, (first & 0xffff0000u) | (uint16_t)(first + DL4S_STREAM_HALF));
            dl4_putLong(c, DL4_CH_START, first);
        }
        snd[DL4_CHANNEL_FRESH + channel] = 0;
    }
    W2D_CALL(w2d_l4_s_xUnlockBlock)(block);
    if (rec[DL4S_REC_WAIT])
        W2D_CALL(w2d_l4_s_xDigiWaitChannel)(channel);
    memset(work, 0, DL4S_REC_BYTES);
    return channel;
}

/* 1a7f:0c92: play sample `id` at the normal rate and full volume. */
int16_t w2d_xPlayDigi(uint8_t *snd, uint8_t *chan, const uint8_t *frame, const uint8_t *pathfn,
                      const uint8_t *texts, const uint8_t *exts, uint8_t *work, int16_t id)
{
    return w2d_xPlayDigiAs(snd, chan, frame, pathfn, texts, exts, work, id, 0x100, 0xff);
}

/* 1a7f:0c70: load sample `id` and keep it loaded. */
int16_t w2d_xLoadDigi(const uint8_t *snd, const uint8_t *frame, const uint8_t *pathfn, const uint8_t *texts,
                      const uint8_t *exts, uint8_t *work, int16_t id)
{
    return w2d_xDigiLoadSample(snd, frame, pathfn, texts, exts, work, id, 1);
}

/* 1a7f:0c81: release sample `id`. */
void w2d_xUnloadDigi(uint8_t *chan, uint8_t *work, int16_t id)
{
    w2d_xDigiUnloadSample(chan, work, id, 1);
}

/* 1a7f:0c51: digital sound off (stopping every channel), unless it is off for good already. */
void w2d_xDigiOff(uint8_t *snd, const uint8_t *chan)
{
    if (snd[DL4_DIGI_DISABLED])
        return;
    if (w2d_xIsDigiOn(chan))
        w2d_xStopAllDigi(chan);
    snd[DL4_DIGI_ON] = 0;
}

/* 1a7f:0ddd: stop every active channel playing sample `id`. */
void w2d_xStopDigi(const uint8_t *chan, int16_t id)
{
    for (int16_t i = 0; i < DL4_CHANNELS; ++i)
        if (chan[i * DL4_CHANNEL_BYTES + DL4_CH_ACTIVE] && dl4_word(chan, i * DL4_CHANNEL_BYTES + DL4_CH_ID) == id)
            W2D_CALL(w2d_l4_s_TriggerStop)(i);
}

/* 1a7f:0e0f: stop every active channel. */
void w2d_xStopAllDigi(const uint8_t *chan)
{
    for (int16_t i = 0; i < DL4_CHANNELS; ++i)
        if (chan[i * DL4_CHANNEL_BYTES + DL4_CH_ACTIVE])
            W2D_CALL(w2d_l4_s_TriggerStop)(i);
}

/* 1a7f:1141: wait, pumping events, until `channel` is no longer active (the housekeeping clears it). */
void w2d_xDigiWaitChannel(const uint8_t *chan, int16_t channel)
{
    while (chan[(int16_t)(channel * DL4_CHANNEL_BYTES) + DL4_CH_ACTIVE])
        W2D_CALL(w2d_l4_s_PumpEvents)();
}
