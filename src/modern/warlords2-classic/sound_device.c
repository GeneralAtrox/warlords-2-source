#include "sound_device.h"
#include "sound_cues.h"
#include "w2_music.h"
#include "w2_sound.h"
#include <stdio.h>

static struct {
    W2cText *text;
    W2Sound *samples;
    W2Song song;
    W2Music *music;
    W2cDataFiles files;
    W2cSoundDevice device;
} audio;

static const char *file_text(void *context, int16_t group, int16_t index)
{
    (void)context;
    return w2c_getFileString(audio.text, group, index);
}

const W2cDataFiles *w2c_programFiles(const char *install, const char *saves, W2cText *text)
{
    audio.text = text;
    audio.files.text = file_text;
    audio.files.install = install;
    audio.files.saves = saves;
    return &audio.files;
}

static int16_t dice(void *context, int16_t count, int16_t faces, int16_t adjustment)
{
    (void)context;
    return w2c_dice(audio.text->random, count, faces, adjustment);
}

static void music_stop(void *context)
{
    (void)context;
    if (audio.music) w2_musicStop(audio.music);
    audio.music = NULL;
}

/* The song for a General MIDI device has an R in front (255e:032f; M for MT-32, S for FM cards). */
static int music_load(void *context, const char *folder, const char *song)
{
    char name[160], path[600];
    music_stop(context);
    w2_songFree(&audio.song);
    snprintf(name, sizeof(name), "%sR%s", folder, song);
    w2c_dataPath(name, 0, path, sizeof(path));
    return w2_songLoadXmi(&audio.song, path);
}

static void music_play(void *context, int loop)
{
    music_stop(context);
    if (audio.song.count) audio.music = w2_musicPlay(&audio.song, loop);
}

static int music_playing(void *context)
{
    (void)context;
    return audio.music && w2_musicPlaying(audio.music);
}

static int sample_load(void *context, const char *path)
{
    (void)context;
    return w2_soundLoad(audio.samples, path);
}

static void sample_play(void *context, int slot, int flags)
{
    (void)context;
    w2_soundPlay(audio.samples, slot, flags);
}

static void sample_wait(void *context)
{
    (void)context;
    w2_soundWait(audio.samples);
}

void w2c_soundOpen(const char *install, const char *saves, W2cText *text, const uint8_t *sides)
{
    w2c_soundClose();
    w2c_bindDataFiles(w2c_programFiles(install, saves, text));
    audio.samples = w2_soundOpen();
    W2cSoundDevice device = {NULL, 1, audio.samples != NULL, dice, music_load, music_play, music_stop, music_playing,
        sample_load, sample_play, sample_wait};
    audio.device = device;
    w2c_soundBind(&audio.device, sides);
}

void w2c_soundClose(void)
{
    w2c_soundBind(NULL, NULL);
    music_stop(NULL);
    w2_songFree(&audio.song);
    w2_soundClose(audio.samples);
    audio.samples = NULL;
}
