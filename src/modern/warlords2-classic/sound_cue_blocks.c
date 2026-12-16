#include "sound_cue_blocks.h"
#include "lane4_calls.h"
#include <string.h>

/* The file name groups of FILE.DAT the cues use. */
enum { GROUP_SONG_PATH = 7, GROUP_DRAMATIC = 0x25, GROUP_WAR, GROUP_SPLASH, GROUP_TURN = 0x3f,
    GROUP_SAMPLES = 0x40, GROUP_SOUND_OPTIONS = 0x44 };

static void play_song(int group, int which, int loop)
{
    uint32_t song = W2C_CALL(w2c_l4FileText)((int16_t)group, (int16_t)which);
    uint32_t path = W2C_CALL(w2c_l4FileText)(GROUP_SONG_PATH, 0);
    W2C_CALL(w2c_l4MusicLoad)(path, song);
    W2C_CALL(w2c_l4MusicPlay)(0, (int16_t)loop);
}

static int human_plays(const uint8_t *sides)
{
    for (int side = 0; side < 8; ++side)
        if (l4_word(sides, 0x67 + side * 2) && !l4_word(sides, side * 2)) return 1;
    return 0;
}

void w2c_playMusicCueBlock(int16_t cue, const uint8_t *music_on, uint8_t *current, const uint8_t *sides)
{
    /* Song group and number per cue; -1 picks one of the group at random. */
    static const int8_t songs[12][2] = {{8, 0}, {10, -1}, {11, -1}, {9, -1}, {12, 0}, {13, -1}, {14, -1}, {15, 0},
        {16, 0}, {17, 0}, {18, 0}, {19, 0}};
    if (!l4_word(music_on, 0)) return;
    if (cue == l4_word(current, 0) && W2C_CALL(w2c_l4MusicPlaying)()) return;
    l4_put(current, 0, cue);
    if (W2C_CALL(w2c_l4MusicPlaying)()) W2C_CALL(w2c_l4MusicStop)();
    if (cue < 0 || cue > 11) return;
    int group = songs[cue][0];
    if (cue == 2 && !human_plays(sides)) {
        int roll = W2C_CALL(w2c_l4Dice)(1, 100, 0);
        if (roll < 6) group = 12;
        else if (roll >= 53) group = 10;
    }
    play_song(group, songs[cue][1], cue != 2);
}

void w2c_playCasualtySoundBlock(int16_t kind, const uint8_t *sound_on, const uint8_t *samples)
{
    if (l4_word(sound_on, 0)) W2C_CALL(w2c_l4SamplePlay)(l4_word(samples, kind ? 10 : 0), 0);
}

/* Loads one named sample over the last one and plays it. */
static int play_named(const uint8_t *sound_on, int group, int which)
{
    if (!l4_word(sound_on, 0)) return 0;
    int16_t sample = W2C_CALL(w2c_l4SampleLoad)(W2C_CALL(w2c_l4FileText)((int16_t)group, (int16_t)which));
    if (sample < 0) return 0;
    W2C_CALL(w2c_l4SamplePlay)(sample, 2);
    return 1;
}

void w2c_playDramaticSoundBlock(int16_t second, const uint8_t *sound_on)
{
    if (play_named(sound_on, GROUP_DRAMATIC, second != 0)) W2C_CALL(w2c_l4SampleWait)();
}

void w2c_playWarSoundBlock(const uint8_t *sound_on)
{
    if (play_named(sound_on, GROUP_WAR, 0)) W2C_CALL(w2c_l4SampleWait)();
}

void w2c_playSplashSoundBlock(const uint8_t *sound_on)
{
    play_named(sound_on, GROUP_SPLASH, 0);
}

void w2c_playTurnSoundBlock(const uint8_t *sound_on)
{
    play_named(sound_on, GROUP_TURN, 0);
}

void w2c_playChordSoundBlock(const uint8_t *sound_on, const uint8_t *samples)
{
    if (l4_word(sound_on, 0)) W2C_CALL(w2c_l4SamplePlay)(l4_word(samples, 4), 0);
}

void w2c_playDingSoundBlock(const uint8_t *sound_on, const uint8_t *samples)
{
    if (l4_word(sound_on, 0)) W2C_CALL(w2c_l4SamplePlay)(l4_word(samples, 2), 0);
}

void w2c_loadSoundOptionsBlock(const uint8_t *drivers, uint8_t *flags, uint8_t *speech_off, uint8_t *samples,
    const uint8_t *defaults, uint8_t *work)
{
    static const uint8_t slot[4][2] = {{0, 0}, {1, 2}, {2, 4}, {5, 10}};
    int16_t file = W2C_CALL(w2c_l4Open)(W2C_CALL(w2c_l4FileText)(GROUP_SOUND_OPTIONS, 0), 2);
    memcpy(work, defaults, 4);
    if (file >= 0) {
        W2C_CALL(w2c_l4ReadInto)(file, work, 3);
        W2C_CALL(w2c_l4Close)(file);
    }
    l4_put(flags, 2, drivers[1] ? (int8_t)work[0] - '0' : 0);
    l4_put(flags, 0, drivers[0] ? (int8_t)work[1] - '0' : 0);
    l4_put(speech_off, 0, l4_word(speech_off, 0) ? 1 : work[2] == '0');
    if (drivers[0])
        for (int i = 0; i < 4; ++i)
            l4_put(samples, slot[i][1], W2C_CALL(w2c_l4SampleLoad)(W2C_CALL(w2c_l4FileText)(GROUP_SAMPLES, slot[i][0])));
    memset(work, 0, 4);
}

void w2c_noopSoundInitHook(void)
{
}

void w2c_noopSoundShutdownAHook(void)
{
}

void w2c_noopSoundShutdownBHook(void)
{
}

void w2c_noopMusicTickHook(void)
{
}
