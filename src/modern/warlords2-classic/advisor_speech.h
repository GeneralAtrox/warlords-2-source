#ifndef WARLORDS2_CLASSIC_ADVISOR_SPEECH_H
#define WARLORDS2_CLASSIC_ADVISOR_SPEECH_H

#include <stdint.h>

/* The advisor (7dda:026f and 7dda:0d01, WARLORD2.EXE 1.02): a portrait that speaks, or shows its words as text.
 * under is ds:0x2634, the picture block that keeps the screen behind it. */

/* 7dda:026f: The advisor greets, opens the game, marks a moment, says goodbye, or comments on the side's cities, gold
 * and heroes (kind 5). Cities are counted in fives against the number last spoken about; gold and heroes
 * come up every seventh turn. */
void w2c_playAdvisorSpeech(int16_t kind, const uint8_t *speech_off, const uint8_t *voice, uint8_t *scenario,
    const uint8_t *owned, const uint8_t *armies, uint8_t *under, uint8_t *work);
/* 7dda:0d01: Shows a text file's lines at the foot of the screen, one at a time: | ends a line, ~ the last. At most
 * five lines. */
void w2c_drawAdvisorSubtitles(uint32_t path, uint8_t *text, uint8_t *box);

#endif
