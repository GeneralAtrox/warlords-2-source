#ifndef WARLORDS2_CLASSIC_SOUND_CUES_H
#define WARLORDS2_CLASSIC_SOUND_CUES_H

#include <stdint.h>

/* The live music and sound cues: the routines of sound_cue_blocks.h on the game's own switches and samples. They
 * are silent until a device is bound, so the core library needs no audio layer; file names come through
 * w2c_bindDataFiles (lane4_files.h), to be called first. in_game_lanes.h declares
 * w2c_playMusicCue, w2c_playCasualtySound and w2c_playWarSound. */

typedef struct W2cSoundDevice {
    void *context;
    int has_music, has_samples;                       /* ds:0x37a3 and ds:0x37a2: a driver answered */
    int16_t (*dice)(void *context, int16_t count, int16_t faces, int16_t adjustment);
    int (*music_load)(void *context, const char *folder, const char *song); /* 255e:032f */
    void (*music_play)(void *context, int loop);                          /* 255e:0412 */
    void (*music_stop)(void *context);                                    /* 255e:0466 */
    int (*music_playing)(void *context);                                  /* 255e:04a8 */
    int (*sample_load)(void *context, const char *path);                  /* 255e:04e9 */
    void (*sample_play)(void *context, int slot, int flags);              /* 255e:065e */
    void (*sample_wait)(void *context);                                   /* 255e:0736 */
} W2cSoundDevice;

/* Binds a device and reads DATA\OPTIONS.SND (7dda:0bc5), or unbinds with NULL. `sides` is the scenario at 0xd0:
 * the computer flags, whose words from 0x67 on say which sides are in the game. Both stay the caller's. */
void w2c_soundBind(const W2cSoundDevice *device, const uint8_t *sides);
const W2cSoundDevice *w2c_soundBound(void);

/* The player's switches (ds:0xbee and ds:0xbec). Turning the music off stops it. */
void w2c_soundSwitches(int *music, int *sound);
void w2c_soundSetSwitches(int music, int sound);

void w2c_playDramaticSound(int16_t second); /* 7dda:01a9 */
void w2c_playSplashSound(void);             /* 7dda:023d */
void w2c_playChordSound(void);              /* 7dda:0b5f */
void w2c_playDingSound(void);               /* 7dda:0b79 */
void w2c_playTurnSound(void);               /* 7dda:0b93 */

#endif
