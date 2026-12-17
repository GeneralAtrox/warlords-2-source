#include "dlane24.h"

#include <stdio.h>

/* The version dialog of Deluxe 2.2.4 (segment b4e1, dialog 1): program version, memory, processor, video. */

enum { BUTTON_DONE = 1, CONVENTIONAL_KB = 0x280, LINE_CHARS = 48 };
enum { TEXT_NUMBER = 0, TEXT_VESA = 1, TEXT_SOUND = 0x1b, TEXT_SPEED = 0x1c };

/* 2.2.4 b4e1:0000: opens the version dialog. */
void w2d_openAbout(void)
{
    W2D_CALL(w2d_l24_openDialog)(1, L24_FAR(0x451e, 0x34), L24_FAR(0x451e, 0x39), L24_FAR(0x451e, 0x25),
        L24_FAR(0x451e, 0x2a), L24_FAR(0x451e, 0x2f));
    W2D_CALL(w2d_l24_drawAbout)();
    W2D_CALL(w2d_l24_notifyView)();
}

/* 2.2.4 b4e1:0037: the Done button is always up. */
void w2d_aboutLegal(void)
{
    W2D_CALL(w2d_l24_setButton)(BUTTON_DONE, L24_BUTTON_UP);
    W2D_CALL(w2d_l24_refresh)();
}

/* 2.2.4 b4e1:004c: the version dialog's events: the capture key, and Done (compared as a long). */
int16_t w2d_aboutEvent(const int16_t *event)
{
    if (event[0] == L24_EVENT_KEY) {
        if (event[1] == L24_KEY_CAPTURE)
            W2D_CALL(w2d_l24_capture)();
    } else if (event[0] == L24_EVENT_BUTTON) {
        if (event[1] == BUTTON_DONE && event[2] == 0)
            W2D_CALL(w2d_l24_closeDialog)();
    }
    return 0;
}

/* 2.2.4 b4e1:0095: the pointer over the version dialog. */
void w2d_aboutCursor(void)
{
    W2D_CALL(w2d_l24_setCursor)(1);
}

/* 2.2.4 b4e1:00a2: the version dialog's phases. */
void w2d_aboutPrePost(int16_t phase)
{
    if (phase == L24_PHASE_OPENED) {
        W2D_CALL(w2d_l24_dropShadow)(1);
    } else if (phase == L24_PHASE_REDRAW) {
        W2D_CALL(w2d_l24_drawAbout)();
        W2D_CALL(w2d_l24_notifyView)();
    }
}

/* 2.2.4 b4e1:00f3: the version dialog draws no item itself (the original only loads the item number). */
void w2d_aboutDraw(void)
{
}

/* 2.2.4 b4e1:00fb: the version dialog's texts. line is the shared text ds:0x99ee, cpu and sound the original's
   stack buffers, model the memory model word ds:0x00b5. */
void w2d_drawAbout(const int16_t *model, uint8_t *line, uint8_t *cpu, uint32_t cpu_far, uint8_t *sound)
{
    const int16_t timer = W2D_CALL(w2d_l24_timerScale)();
    const int16_t video = W2D_CALL(w2d_l24_videoSpeed)();
    snprintf((char *)line, LINE_CHARS, "Version %s Memory Model(%d)", "2.2.4", *model);
    W2D_CALL(w2d_l24_setStrvf)(0xb, L24_DATA(0x99ee), 0, 0, 0, 0);
    const int16_t free_memory = (int16_t)((int32_t)W2D_CALL(w2d_l24_freeMemory)() / 1024);
    int16_t total, unused;
    W2D_CALL(w2d_l24_emsTotal)(&total);
    W2D_CALL(w2d_l24_emsFree)(&unused);
    const int16_t vesa = W2D_CALL(w2d_l24_vesaVersion)();
    const int16_t numbers[6] = { free_memory, (int16_t)(CONVENTIONAL_KB - free_memory), CONVENTIONAL_KB,
        total, (int16_t)(unused - total), unused };
    for (int16_t i = 0; i < 6; ++i)
        W2D_CALL(w2d_l24_setStrvf)((int16_t)(i + 1), W2D_CALL(w2d_l24_textLine)(1, TEXT_NUMBER), numbers[i], 0, 0, 0);
    W2D_CALL(w2d_l24_formatCpu)(cpu);
    W2D_CALL(w2d_l24_setStrv)(0xa, cpu_far);
    W2D_CALL(w2d_l24_setStrv)(7, W2D_CALL(w2d_l24_textLine)(1, (int16_t)(vesa + TEXT_VESA)));
    W2D_CALL(w2d_l24_copyText)(sound, W2D_CALL(w2d_l24_textLine)(1, TEXT_SOUND));
    W2D_CALL(w2d_l24_setStrv)(8, W2D_CALL(w2d_l24_readTextLine)(sound, 1));
    W2D_CALL(w2d_l24_setStrv)(9, W2D_CALL(w2d_l24_readTextLine)(sound, 2));
    W2D_CALL(w2d_l24_setStrv)(0xc, W2D_CALL(w2d_l24_readTextLine)(sound, 3));
    W2D_CALL(w2d_l24_setStrvf)(0xd, W2D_CALL(w2d_l24_textLine)(1, TEXT_SPEED), (int16_t)(timer / 1000),
        (int16_t)(timer % 1000), (int16_t)(video / 1000), (int16_t)(video % 1000));
    W2D_CALL(w2d_l24_refresh)();
}
