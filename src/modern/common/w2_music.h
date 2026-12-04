#ifndef WARLORDS2_COMMON_MUSIC_H
#define WARLORDS2_COMMON_MUSIC_H

/* XMIDI music as the original MIDPAK driver plays it: 120 ticks a second,
 * notes carrying their own lengths. Played through the Windows MIDI mapper
 * (the General MIDI synthesizer unless the user picked another device). */

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tick;      /* 1/120 s from the start */
    uint8_t message[3];
    uint8_t length;
} W2MidiEvent;

typedef struct {
    W2MidiEvent *events;
    size_t count;
    uint32_t ticks;     /* length of the song */
} W2Song;

/* Reads the first sequence of an XMIDI file. Returns 0 if it is not one. */
int w2_songParseXmi(W2Song *song, const uint8_t *data, size_t size);
int w2_songLoadXmi(W2Song *song, const char *path);
void w2_songFree(W2Song *song);

typedef struct W2Music W2Music;

/* Starts playing a copy of the song on its own thread. NULL when there is
 * no MIDI output. */
W2Music *w2_musicPlay(const W2Song *song, int loop);
int w2_musicPlaying(W2Music *music);
/* Stops at once (as MIDPAK does on exit), silences every note and frees. */
void w2_musicStop(W2Music *music);

#endif
