#include "sound_cues.h"
#include "in_game_lanes.h"
#include "sound_cue_blocks.h"
#include <string.h>

/* The original's sound globals, with its byte layout. */
static struct {
    const W2cSoundDevice *device;
    const uint8_t *sides;
    uint8_t flags[4];       /* ds:0xbec sound on, ds:0xbee music on */
    uint8_t cue[2];         /* ds:0x2632, the cue being played */
    uint8_t speech_off[2];  /* ds:0x26c8 */
    uint8_t samples[12];    /* ds:0x5974, the interface samples' slots */
} sound;

const W2cSoundDevice *w2c_soundBound(void)
{
    return sound.device;
}

void w2c_soundBind(const W2cSoundDevice *device, const uint8_t *sides)
{
    static const uint8_t defaults[4] = {'0', '0', '0', 0}; /* ds:0x266f: all off without the file */
    uint8_t drivers[2], work[4];
    memset(&sound, 0, sizeof(sound));
    if (!device || !sides) return;
    sound.device = device;
    sound.sides = sides;
    sound.cue[0] = sound.cue[1] = 0xff;
    drivers[0] = (uint8_t)(device->has_samples != 0);
    drivers[1] = (uint8_t)(device->has_music != 0);
    w2c_loadSoundOptionsBlock(drivers, sound.flags, sound.speech_off, sound.samples, defaults, work);
}

void w2c_soundSwitches(int *music, int *on)
{
    *music = sound.flags[2] != 0;
    *on = sound.flags[0] != 0;
}

void w2c_soundSetSwitches(int music, int on)
{
    if (!sound.device) return;
    sound.flags[2] = (uint8_t)(music && sound.device->has_music);
    sound.flags[0] = (uint8_t)(on && sound.device->has_samples);
    if (!sound.flags[2] && sound.device->music_playing(sound.device->context))
        sound.device->music_stop(sound.device->context);
}

void w2c_playMusicCue(int16_t cue)
{
    if (sound.device) w2c_playMusicCueBlock(cue, sound.flags + 2, sound.cue, sound.sides);
}

void w2c_playCasualtySound(int16_t kind)
{
    if (sound.device) w2c_playCasualtySoundBlock(kind, sound.flags, sound.samples);
}

void w2c_playDramaticSound(int16_t second)
{
    if (sound.device) w2c_playDramaticSoundBlock(second, sound.flags);
}

void w2c_playWarSound(void)
{
    if (sound.device) w2c_playWarSoundBlock(sound.flags);
}

void w2c_playSplashSound(void)
{
    if (sound.device) w2c_playSplashSoundBlock(sound.flags);
}

void w2c_playChordSound(void)
{
    if (sound.device) w2c_playChordSoundBlock(sound.flags, sound.samples);
}

void w2c_playDingSound(void)
{
    if (sound.device) w2c_playDingSoundBlock(sound.flags, sound.samples);
}

void w2c_playTurnSound(void)
{
    if (sound.device) w2c_playTurnSoundBlock(sound.flags);
}
