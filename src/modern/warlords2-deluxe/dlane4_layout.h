#ifndef WARLORDS2_DELUXE_DLANE4_LAYOUT_H
#define WARLORDS2_DELUXE_DLANE4_LAYOUT_H

#include <stdint.h>

/* Lane 4 (SAGE sound and files, W2.EXE 2.2.4 segments 1a7f and 1f05): the data the rebuilt routines share.
 * Each routine takes the original's globals as byte blocks with the original layout (block form). */

/* The sound state at ds:0x3840. */
enum {
    DL4_MUSIC_BUFFER = 0x00,   /* far pointer: the 15000-byte music buffer */
    DL4_SEQUENCE = 0x04,       /* word: the sequence playing, -1 none */
    DL4_MIDI_DISABLED = 0x06,  /* byte: music switched off for good (no driver) */
    DL4_DIGI_DISABLED = 0x07,  /* byte: digital sound switched off for good */
    DL4_MUSIC_FLAGS = 0x08,    /* word: bit 0 loop, bit 1 unload when stopped */
    DL4_NO_DIGI_DRIVER = 0x0a, /* byte: SOUND.DAT names no digital driver */
    DL4_MIDI_MT32 = 0x0b,      /* bytes 0x0b-0x0e: the music driver's kind (1, 2, 3, other) */
    DL4_DIGI_STEREO = 0x0f,    /* byte */
    DL4_DIGI_ON = 0x1c,        /* byte: digital sound on */
    DL4_MUSIC_ON = 0x1d,       /* byte: music on */
    DL4_DIGI_RATE = 0x1e,      /* byte */
    DL4_MIDI_VOLUME = 0x1f,    /* word: the music volume */
    DL4_MUSIC_ID = 0x21,       /* word: the resource id of the music loaded */
    DL4_HOUSEKEEPING = 0x23,   /* byte: _xSndHousekeep is running */
    DL4_CHANNEL_FRESH = 0x24,  /* 4 bytes: per channel, the stream's second half is not yet refilled */
    DL4_SAMPLE_SKIP = 0x28,    /* 3 words: bytes to skip at the start of a sample file, by kind */
    DL4_SAMPLE_HEAD = 0x2e,    /* 3 words: header bytes a sample file of that kind has */
    DL4_SOUND_BYTES = 0x34
};

/* The four digital channels at ds:0xbac6, 20 bytes each, then the music length (a long). */
enum {
    DL4_CHANNEL_BYTES = 20,
    DL4_CHANNELS = 4,
    DL4_CH_KIND = 0x00,        /* byte: how the sample is held; 4 streams from its file */
    DL4_CH_ACTIVE = 0x01,      /* byte */
    DL4_CH_ID = 0x02,          /* word: the sample's resource id */
    DL4_CH_SIZE = 0x04,        /* long */
    DL4_CH_FILE = 0x08,        /* word: the open file of a streamed sample */
    DL4_CH_BLOCK = 0x0a,       /* word: the EMS block that holds the sample */
    DL4_CH_HALF = 0x0c,        /* far pointer: the half of the stream buffer playing */
    DL4_CH_START = 0x10,       /* far pointer: the buffer */
    DL4_MUSIC_LENGTH = 0x50,   /* long: bytes of music loaded */
    DL4_CHANNEL_TABLE_BYTES = 0x54
};

/* A far address in DGROUP (runtime segment 4573h in the checker's 2.2.4 image), for text the original passes
 * from its data segment to a routine the rebuilt code also calls. */
#define DL4_DS(offset) (0x45730000u | (uint16_t)(offset))

static inline int16_t dl4_word(const uint8_t *p, int at)
{
    return (int16_t)(p[at] | p[at + 1] << 8);
}

static inline void dl4_put(uint8_t *p, int at, int value)
{
    p[at] = (uint8_t)value;
    p[at + 1] = (uint8_t)(value >> 8);
}

static inline uint32_t dl4_long(const uint8_t *p, int at)
{
    return (uint16_t)dl4_word(p, at) | (uint32_t)(uint16_t)dl4_word(p, at + 2) << 16;
}

static inline void dl4_putLong(uint8_t *p, int at, uint32_t value)
{
    dl4_put(p, at, (int)(value & 0xffff));
    dl4_put(p, at + 2, (int)(value >> 16));
}

#endif
