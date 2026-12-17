#ifndef WARLORDS2_DELUXE_DLANE4_SOUND_H
#define WARLORDS2_DELUXE_DLANE4_SOUND_H

#include <stdint.h>

/* SAGE music and digital sound (W2.EXE 2.2.4 segment 1a7f). Blocks, by parameter name:
 *   snd     the sound state at ds:0x3840 (dlane4_layout.h)
 *   chan    the channel table at ds:0xbac6 (dlane4_layout.h)
 *   frame   the EMS page frame, a far pointer at ds:0xdc58
 *   pathfn  the far routine pointer at ds:0x33c4 that maps a resource's path id to a folder (null: none)
 *   texts   the text a routine reached through pathfn returned (the far pointer it returns points into it)
 *   exts    the three sample file extension texts at ds:0x3874 the far pointers at snd+0x10 point at
 *   work    the original's stack locals that it passes to other routines (all zero on return) */

/* More of the sound state (ds:0x3840) and the resource records the routines read. */
enum {
    DL4S_SAMPLE_EXTS = 0x10,   /* 3 far pointers: the sample file extensions, by type */
    DL4S_EXTS_AT = 0x3874,     /* DGROUP offset of the extension texts */
    DL4S_TEXTS_AT = 0x2000,    /* offset of the texts block pathfn's results point into */

    /* A music resource record (type 0x12). */
    DL4S_MREC_PATH = 0x02,     /* text: the music file's path */
    DL4S_MREC_PATH_ID = 0x16,  /* word: the folder id pathfn maps, 0 none */
    DL4S_MREC_LOOP = 0x18,     /* byte: loop the music */
    DL4S_MREC_BYTES = 0x1a,

    /* A digital sample resource record (type 0x11). */
    DL4S_REC_ID = 0x00,        /* word */
    DL4S_REC_NAME = 0x02,      /* text: the sample file's name */
    DL4S_REC_PATH_ID = 0x16,   /* word: the folder id pathfn maps, 0 none */
    DL4S_REC_RESIDENT = 0x18,  /* byte: keep the sample loaded for good */
    DL4S_REC_WAIT = 0x19,      /* byte: playing it waits until it ends */
    DL4S_REC_LOOP = 0x1a,      /* byte: the sample loops */
    DL4S_REC_KIND = 0x1b,      /* byte: 0 not loaded, 1 resident, 2 loaded, 3 loaded and kept, 4 streamed */
    DL4S_REC_TYPE = 0x1c,      /* byte: the sample type (extension, header sizes), 0..2 */
    DL4S_REC_BLOCK = 0x1d,     /* word: the EMS block that holds it */
    DL4S_REC_DATA = 0x1f,      /* far pointer: where the block is mapped */
    DL4S_REC_FILE = 0x23,      /* word: the file a streamed sample keeps open, else -1 */
    DL4S_REC_SIZE = 0x25,      /* long: bytes loaded */
    DL4S_REC_BYTES = 0x2a,

    DL4S_STREAM_HALF = 0x7ffc, /* bytes in each half of a stream buffer */
    DL4S_MUSIC_MAX = 15000,    /* the music buffer's size */

    /* Work sizes (bytes) the routines need. */
    DL4S_LOAD_MUSIC_WORK = 0x50,
    DL4S_PLAY_MUSIC_WORK = 0x10a,
    DL4S_LOAD_SAMPLE_WORK = 0xca,
    DL4S_INIT_WORK = 0x154
};

/* dlane4_sound.c: music control, housekeeping, streaming. */
int16_t w2d_xSndUnloadMusic(const uint8_t *snd);
void w2d_xMidiOn(uint8_t *snd);
void w2d_xDigiOn(uint8_t *snd);
uint8_t w2d_xSndIsMusicPlaying(const uint8_t *snd);
uint8_t w2d_xIsDigiOn(const uint8_t *chan);
uint32_t w2d_xDigiChannel(uint32_t channels, int16_t channel);
void w2d_xSndStopMusic(uint8_t *snd);
void w2d_xSndPlayMusic(uint8_t *snd, const uint8_t *chan, int16_t sequence, int16_t flags);
void w2d_xMidiOff(uint8_t *snd);
int16_t w2d_memalloc(uint32_t size);
void w2d_memfree(int16_t paragraph);
void w2d_xStopMidi(uint8_t *snd);
uint8_t w2d_xSegueSequence(uint8_t *snd, int16_t sequence);
void w2d_xMidiAlterVolume(const uint8_t *snd, int16_t volume, int16_t time);
void w2d_xMidiVolume(uint8_t *snd, int16_t volume);
void w2d_xMidiWaitTrigger(const uint8_t *snd);
uint8_t w2d_xIsMidiOn(const uint8_t *snd);
void w2d_xSndEnd(uint8_t *snd, uint8_t *chan);
void w2d_xSndHousekeep(uint8_t *snd, uint8_t *chan, const uint8_t *frame, uint8_t *work);
void w2d_xDigiRefillStream(uint8_t *snd, uint8_t *chan, const uint8_t *frame, uint8_t *work, int16_t channel);

/* dlane4_sound2.c: start-up and loading music. */
uint8_t w2d_xSndInit(uint8_t *snd, uint8_t *chan, uint8_t *work);
void w2d_xSndMusicPath(const uint8_t *snd, const uint8_t *dir, const uint8_t *name, uint8_t *out);
uint8_t w2d_xSndLoadMusic(const uint8_t *snd, uint8_t *chan, uint8_t *work, const uint8_t *dir,
                          const uint8_t *name);
uint8_t w2d_xSndPlayMusicId(uint8_t *snd, uint8_t *chan, const uint8_t *pathfn, const uint8_t *texts,
                            uint8_t *work, int16_t id, int16_t sequence);
uint8_t w2d_xPlayMidi(uint8_t *snd, uint8_t *chan, const uint8_t *pathfn, const uint8_t *texts, uint8_t *work,
                      int16_t id);
uint8_t w2d_xSegueMidiSequence(uint8_t *snd, uint8_t *chan, const uint8_t *pathfn, const uint8_t *texts,
                               uint8_t *work, int16_t id, int16_t sequence);

/* dlane4_sound3.c: digital samples. */
int16_t w2d_xDigiLoadSample(const uint8_t *snd, const uint8_t *frame, const uint8_t *pathfn,
                            const uint8_t *texts, const uint8_t *exts, uint8_t *work, int16_t id, int16_t keep);
void w2d_xDigiUnloadSample(uint8_t *chan, uint8_t *work, int16_t id, int16_t release);
int16_t w2d_xPlayDigiAs(uint8_t *snd, uint8_t *chan, const uint8_t *frame, const uint8_t *pathfn,
                        const uint8_t *texts, const uint8_t *exts, uint8_t *work, int16_t id, int16_t rate,
                        int16_t volume);
int16_t w2d_xPlayDigi(uint8_t *snd, uint8_t *chan, const uint8_t *frame, const uint8_t *pathfn,
                      const uint8_t *texts, const uint8_t *exts, uint8_t *work, int16_t id);
int16_t w2d_xLoadDigi(const uint8_t *snd, const uint8_t *frame, const uint8_t *pathfn, const uint8_t *texts,
                      const uint8_t *exts, uint8_t *work, int16_t id);
void w2d_xUnloadDigi(uint8_t *chan, uint8_t *work, int16_t id);
void w2d_xDigiOff(uint8_t *snd, const uint8_t *chan);
void w2d_xStopDigi(const uint8_t *chan, int16_t id);
void w2d_xStopAllDigi(const uint8_t *chan);
void w2d_xDigiWaitChannel(const uint8_t *chan, int16_t channel);

#endif
