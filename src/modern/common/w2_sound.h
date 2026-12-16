#ifndef WARLORDS2_COMMON_SOUND_H
#define WARLORDS2_COMMON_SOUND_H

/* The sample player of Classic 1.02 (255e:04e9 sample_load, 255e:061e, 255e:065e sample_play, 255e:06f7
 * sample_finish, 255e:0736 sample_wait): ten slots, one sample heard at a time. An .8SN file has no header: it is
 * mono unsigned 8-bit PCM, played at 11000 Hz (0x2af8). */

#include <stddef.h>
#include <stdint.h>

enum { W2_SOUND_SLOTS = 10, W2_SOUND_RATE = 11000, W2_SOUND_MAX_BYTES = 0xffff };
/* w2_soundPlay flag: the slot is freed once its sample has been heard. */
enum { W2_SOUND_FREE_AFTER = 2 };

typedef struct W2Sound W2Sound;

/* Opens the default wave output. NULL when there is none; every call below accepts NULL and then does nothing,
 * as the original does without a digital driver. */
W2Sound *w2_soundOpen(void);
/* Waits for nothing: cuts off the sample being heard. */
void w2_soundClose(W2Sound *sound);

/* Reads a file into the last free slot. Returns the slot, or -1 without a device, a free slot or the file. */
int w2_soundLoad(W2Sound *sound, const char *path);
/* The same from memory. */
int w2_soundLoadBytes(W2Sound *sound, const uint8_t *samples, size_t count);
/* Cuts the slot's sample off if it is the one being heard. */
void w2_soundUnload(W2Sound *sound, int slot);

/* Waits for the previous sample to end, then starts this one and returns at once. */
void w2_soundPlay(W2Sound *sound, int slot, int flags);
int w2_soundPlaying(const W2Sound *sound);
/* Returns when the sample being heard has ended. */
void w2_soundWait(W2Sound *sound);

#endif
