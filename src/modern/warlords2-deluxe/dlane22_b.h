#ifndef WARLORDS2_DELUXE_DLANE22_B_H
#define WARLORDS2_DELUXE_DLANE22_B_H

#include <stdint.h>

#include "dlane22_b_calls.h"

/* Lane 22 group b (research/check-specs-deluxe-lane22b.tsv): music cues, sound effects, sound options and the voice
   comment dialog of overlay segment ae5a of Deluxe 2.2.4. Each routine takes the original's globals as blocks in the
   original byte layout; the original callees are bound through dlane22_b_calls.c. game is the game-state segment
   3ba8, armies the 22-byte army records at 3dc1:8880, event a dialog event (word 0 its type, word 1 its message). */

/* dlane22_b_sound.c */
void w2d_playMusicCue(int16_t cue, const uint8_t *musicOn, uint8_t *current, const uint8_t *game);
void w2d_playCombatLossSound(int16_t first, const uint8_t *digiOn);
void w2d_playSearchSound(int16_t found, const uint8_t *digiOn);
void w2d_playBattleStartSound(const uint8_t *digiOn);
void w2d_playItemLostSound(const uint8_t *digiOn);
void w2d_playNoRouteSound(const uint8_t *digiOn, const uint8_t *routeShown);
void w2d_playRouteSampleFive(const uint8_t *digiOn, const uint8_t *routeShown);
void w2d_playDigiSampleTwo(const uint8_t *digiOn);
void w2d_loadSoundOptions(uint8_t *work, uint8_t *musicOn, uint8_t *digiOn, uint8_t *voicesOff, uint8_t *option,
                          const uint8_t *voiceDriver);
void w2d_refreshStackSlots(void);

/* dlane22_b_voice.c */
void w2d_playVoiceComment(int16_t kind, const uint8_t *voicesOff, const uint8_t *voiceReady, uint8_t *game,
                          const uint8_t *standing, const uint8_t *armies);
void w2d_voiceCommentLegal(void);
int16_t w2d_voiceCommentEvent(const int16_t *event);
void w2d_voiceCommentCursor(void);
void w2d_voiceCommentPrePost(void);
void w2d_voiceCommentDraw(void);

#endif
