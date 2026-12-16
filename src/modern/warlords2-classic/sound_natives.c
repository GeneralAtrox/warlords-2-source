#include "lane4_calls.h"
#include "lane4_files.h"
#include "sound_cues.h"

/* What the cue routines of sound_cue_blocks.c call, on the bound device. Not in the comparison library: there the
 * checker answers these calls with the original code. */

int16_t w2c_l4Dice(int16_t count, int16_t faces, int16_t adjustment)
{
    const W2cSoundDevice *d = w2c_soundBound();
    return d->dice(d->context, count, faces, adjustment);
}

void w2c_l4MusicLoad(uint32_t folder, uint32_t song)
{
    const W2cSoundDevice *d = w2c_soundBound();
    d->music_load(d->context, w2c_dataTextAt(folder), w2c_dataTextAt(song));
}

void w2c_l4MusicPlay(int16_t sequence, int16_t flags)
{
    const W2cSoundDevice *d = w2c_soundBound();
    (void)sequence; /* always the file's first */
    d->music_play(d->context, flags & 1); /* sound_poll (255e:02ab) starts it again when bit 0 is set */
}

void w2c_l4MusicStop(void)
{
    const W2cSoundDevice *d = w2c_soundBound();
    d->music_stop(d->context);
}

uint8_t w2c_l4MusicPlaying(void)
{
    const W2cSoundDevice *d = w2c_soundBound();
    return (uint8_t)(d->music_playing(d->context) != 0);
}

int16_t w2c_l4SampleLoad(uint32_t name)
{
    const W2cSoundDevice *d = w2c_soundBound();
    char path[600];
    w2c_dataPath(w2c_dataTextAt(name), 0, path, sizeof(path));
    return (int16_t)d->sample_load(d->context, path);
}

void w2c_l4SamplePlay(int16_t slot, int16_t flags)
{
    const W2cSoundDevice *d = w2c_soundBound();
    d->sample_play(d->context, slot, flags);
}

void w2c_l4SampleWait(void)
{
    const W2cSoundDevice *d = w2c_soundBound();
    d->sample_wait(d->context);
}
