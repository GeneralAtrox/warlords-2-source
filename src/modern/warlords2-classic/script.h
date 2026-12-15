#ifndef WARLORDS2_CLASSIC_SCRIPT_H
#define WARLORDS2_CLASSIC_SCRIPT_H

#include "ui_kit.h"

/* Scripted input for headless runs, so a run can be repeated exactly:
 *
 *   --input "1000:click 156 188;2000:key esc;3000:shot first"
 *
 * Each step is TIME_MS:COMMAND on the program's clock. Commands: click X Y
 * (left press and release 50 ms apart), down X Y, up X Y, rdown X Y, rup X
 * Y, move X Y, key NAME (a character, esc, enter, space, tab, up, down,
 * left, right, f1, ins, alt+LETTER or ctrl+LETTER) and shot NAME, which
 * saves DIR/NAME.bmp when --shots DIR is given. --input @FILE reads the
 * steps from FILE, one per line; lines starting with # are notes. */

enum { W2C_SCRIPT_SHOTS = 32 };

typedef struct {
    const char *folder;
    int count;
    double at[W2C_SCRIPT_SHOTS];
    char name[W2C_SCRIPT_SHOTS][32];
    int taken[W2C_SCRIPT_SHOTS];
    double last_ms;     /* the time of the last step */
} W2cScript;

/* Queues the script's input on the screen. Returns 0 on a bad step. */
int w2c_scriptLoad(W2cScript *script, W2Screen *screen, const char *text, const char *folder);
/* The UI tick hook: saves each shot once its time has come. */
void w2c_scriptTick(void *script, W2cUi *ui);

#endif
