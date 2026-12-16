#ifndef WARLORDS2_CLASSIC_SOUND_DEVICE_H
#define WARLORDS2_CLASSIC_SOUND_DEVICE_H

#include "lane4_files.h"
#include "text_lookup.h"

/* The game program's audio: binds the Windows MIDI and wave outputs (w2_music.h, w2_sound.h) and the data files to
 * the cues of sound_cues.h. */

/* `text` holds FILE.DAT and the dice; `sides` is the scenario at 0xd0 (w2c_game.scenario + 0xd0). They and the two
 * folders must outlive w2c_soundClose. Without any output the cues stay silent. */
void w2c_soundOpen(const char *install, const char *saves, W2cText *text, const uint8_t *sides);
void w2c_soundClose(void);

/* The same file access for the save writer, with or without sound (w2c_saveRunningGame). */
const W2cDataFiles *w2c_programFiles(const char *install, const char *saves, W2cText *text);

#endif
