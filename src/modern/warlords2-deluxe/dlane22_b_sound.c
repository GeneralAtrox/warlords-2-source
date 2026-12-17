#include "dlane22_b.h"

#include <string.h>

/* Music cues, sound effects and the sound options of Deluxe 2.2.4, segment ae5a. */

enum { SIDES = 8, SIDE_STATE = 0xd0, SIDE_PRESENT = 0x137 };
enum { CUES = 13, AMBIENT_CUE = 2, VOLUME = 0xff, VOLUME_TIME = 500 };
enum { OPTION_BYTES = 4, WORK_BYTES = 28, OPEN_MODE = 0x8001 };

static int16_t rd16(const uint8_t *block, uint16_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, uint16_t at, int16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)((uint16_t)value >> 8);
}

static int16_t roll(int16_t count, int16_t sides, int16_t add)
{
    return W2D_CALL(w2d_l22_b_dice)(count, sides, add);
}

/* Cue 2: with a human side playing one of the seven tunes from 9; with computers only a d100 picks tune 17, one of
   the tunes from 9 or one of the tunes from 2. */
static int16_t ambientTune(const uint8_t *game)
{
    int16_t computersOnly = 1;
    int16_t side;
    int16_t chance;

    for (side = 0; side < SIDES; side++) {
        if (rd16(game, (uint16_t)(SIDE_PRESENT + 2 * side)) != 0 && rd16(game, (uint16_t)(SIDE_STATE + 2 * side)) == 0) {
            computersOnly = 0;
            break;
        }
    }
    if (!computersOnly)
        return (int16_t)(roll(1, 7, -1) + 9);
    chance = roll(1, 100, 0);
    if (chance < 6)
        return 0x11;
    if (chance < 0x35)
        return (int16_t)(roll(1, 7, -1) + 9);
    return (int16_t)(roll(1, 7, -1) + 2);
}

/* 2.2.4 ae5a:0000: starts the tune of a cue (jump table ae5a:0150), unless music is off or the cue already plays;
   cue -1 repeats the current cue. Every cue, known or not, then sets the music volume. */
void w2d_playMusicCue(int16_t cue, const uint8_t *musicOn, uint8_t *current, const uint8_t *game)
{
    static const int8_t tunes[CUES] = {1, 0, 0, 0x10, 0x11, 0x12, 0x16, 0x17, 0x17, 0x13, 0x14, 0x16, 0x15};

    if (*musicOn == 0)
        return;
    if (cue == rd16(current, 0) && W2D_CALL(w2d_l22_b_musicPlaying)())
        return;
    if (cue == -1)
        cue = rd16(current, 0);
    wr16(current, 0, cue);
    if ((uint16_t)cue < CUES) {
        int16_t tune = tunes[cue];
        if (cue == 1)
            tune = (int16_t)(roll(1, 7, -1) + 2);
        else if (cue == AMBIENT_CUE)
            tune = ambientTune(game);
        W2D_CALL(w2d_l22_b_playMidi)(tune);
    }
    W2D_CALL(w2d_l22_b_alterVolume)(VOLUME, VOLUME_TIME);
}

/* 2.2.4 ae5a:016a: a combat loss: sample 4 for the first kind, 3 otherwise. */
void w2d_playCombatLossSound(int16_t first, const uint8_t *digiOn)
{
    if (*digiOn != 0)
        W2D_CALL(w2d_l22_b_playDigi)(first == 0 ? 4 : 3);
}

/* 2.2.4 ae5a:018b: a search's outcome: sample 7 for nothing found, 8 otherwise. */
void w2d_playSearchSound(int16_t found, const uint8_t *digiOn)
{
    if (*digiOn != 0)
        W2D_CALL(w2d_l22_b_playDigi)(found == 0 ? 7 : 8);
}

/* 2.2.4 ae5a:01ac: the battle opening sample. */
void w2d_playBattleStartSound(const uint8_t *digiOn)
{
    if (*digiOn != 0)
        W2D_CALL(w2d_l22_b_playDigiAs)(1, 0x100, 0x40);
}

/* 2.2.4 ae5a:01c7: an item is dropped or lost. */
void w2d_playItemLostSound(const uint8_t *digiOn)
{
    if (*digiOn != 0)
        W2D_CALL(w2d_l22_b_playDigi)(10);
}

/* 2.2.4 ae5a:07d2: no route, when the route is shown. */
void w2d_playNoRouteSound(const uint8_t *digiOn, const uint8_t *routeShown)
{
    if (*digiOn != 0 && *routeShown != 0)
        W2D_CALL(w2d_l22_b_playDigi)(6);
}

/* 2.2.4 ae5a:07ed: sample 5, when the route is shown. */
void w2d_playRouteSampleFive(const uint8_t *digiOn, const uint8_t *routeShown)
{
    if (*digiOn != 0 && *routeShown != 0)
        W2D_CALL(w2d_l22_b_playDigi)(5);
}

/* 2.2.4 ae5a:0808: sample 2 (no callers). */
void w2d_playDigiSampleTwo(const uint8_t *digiOn)
{
    if (*digiOn != 0)
        W2D_CALL(w2d_l22_b_playDigi)(2);
}

static int16_t optionDigit(const uint8_t *text, int16_t at)
{
    return (int16_t)((int8_t)text[at] - '0');
}

/* 2.2.4 ae5a:081c: the four option characters, "1111" unless the options file opens. work stands for the original's
   stack buffer and is cleared afterwards. */
void w2d_loadSoundOptions(uint8_t *work, uint8_t *musicOn, uint8_t *digiOn, uint8_t *voicesOff, uint8_t *option,
                          const uint8_t *voiceDriver)
{
    uint32_t name = W2D_CALL(w2d_l22_b_textLine)(2, 1);
    int16_t file = W2D_CALL(w2d_l22_b_fileOpen)(name, OPEN_MODE);

    memcpy(work, "1111", sizeof "1111");
    if (file >= 0) {
        W2D_CALL(w2d_l22_b_fileRead)(file, work, OPTION_BYTES);
        W2D_CALL(w2d_l22_b_fileClose)(file);
    }
    *musicOn = (uint8_t)optionDigit(work, 0);
    *digiOn = (uint8_t)optionDigit(work, 1);
    *voicesOff = (uint8_t)(optionDigit(work, 2) == 0);
    *option = (uint8_t)(optionDigit(work, 3) == 0);
    if (*voiceDriver == 0)
        *voicesOff = 1;
    memset(work, 0, WORK_BYTES);
}

/* 2.2.4 ae5a:0930, really aeed:0000: NOP; PUSH CS; CALL near aeed:11e9, the stack slot builder. */
void w2d_refreshStackSlots(void)
{
    W2D_CALL(w2d_l22_b_stackSlots)();
}
