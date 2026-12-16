#ifndef WARLORDS2_CLASSIC_SOUND_CUE_BLOCKS_H
#define WARLORDS2_CLASSIC_SOUND_CUE_BLOCKS_H

#include <stdint.h>

/* The music and sound cues of 7dda in block form: flags, sample handles and the cue map. */

/* 7dda:0000: Starts the music of a cue, unless it already plays. Cue 2 depends on whether a human plays. */
void w2c_playMusicCueBlock(int16_t cue, const uint8_t *music_on, uint8_t *current, const uint8_t *sides);
/* 7dda:0181: Plays the short or the long casualty sample. */
void w2c_playCasualtySoundBlock(int16_t kind, const uint8_t *sound_on, const uint8_t *samples);
/* 7dda:01a9: Plays one of the two dramatic samples and waits for it. */
void w2c_playDramaticSoundBlock(int16_t second, const uint8_t *sound_on);
/* 7dda:0206: Plays the war declaration sample and waits for it. */
void w2c_playWarSoundBlock(const uint8_t *sound_on);
/* 7dda:023d: Plays the splash sample in the background. */
void w2c_playSplashSoundBlock(const uint8_t *sound_on);
/* 7dda:0b93: Plays the turn sample in the background. */
void w2c_playTurnSoundBlock(const uint8_t *sound_on);
/* 7dda:0b5f: Plays the chord. */
void w2c_playChordSoundBlock(const uint8_t *sound_on, const uint8_t *samples);
/* 7dda:0b79: Plays the ding. */
void w2c_playDingSoundBlock(const uint8_t *sound_on, const uint8_t *samples);
/* 7dda:0bc5: Reads the saved music, sound and speech switches and loads the four interface samples. */
void w2c_loadSoundOptionsBlock(const uint8_t *drivers, uint8_t *flags, uint8_t *speech_off, uint8_t *samples,
    const uint8_t *defaults, uint8_t *work);
/* 7dda:0ceb: Does nothing in 1.02. */
void w2c_noopSoundInitHook(void);
/* 7dda:0cf7: Does nothing in 1.02. */
void w2c_noopSoundShutdownAHook(void);
/* 7dda:0cfc: Does nothing in 1.02. */
void w2c_noopSoundShutdownBHook(void);
/* 7dda:0b53: Does nothing in 1.02. */
void w2c_noopMusicTickHook(void);

#endif
