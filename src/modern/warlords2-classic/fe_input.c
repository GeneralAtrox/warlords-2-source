#include "fe_devices.h"

/* The scripted mouse and keyboard, the clock and the silent sound driver of fe_devices.h. */

static void mouseSample(W2cInput *in, uint16_t *b, uint16_t *x, uint16_t *y)
{
    const uint16_t *s;
    if (!in->mouseCount) {
        *b = *x = *y = 0;
        in->pastEnd++;
        return;
    }
    if (in->mouseNext < in->mouseCount) {
        s = in->mouse[in->mouseNext++];
        *b = s[0];
    } else { /* Past the script: the last position, button 1 pressed and released in turn, so waits end. */
        s = in->mouse[in->mouseCount - 1];
        *b = in->pastEnd++ & 1;
    }
    *x = s[1];
    *y = s[2];
}

void w2c_mouseInt(W2cInput *in, uint16_t regs[4])
{
    switch (regs[0]) {
    case 0: regs[0] = 0xffff; regs[1] = 2; in->cursor = 0xffff; break;
    case 1: if (in->cursor != 0) in->cursor++; break;
    case 2: in->cursor--; break;
    case 3: mouseSample(in, &regs[1], &regs[2], &regs[3]); break;
    case 4: in->setX = regs[2]; in->setY = regs[3]; break;
    case 7: in->minX = regs[2]; in->maxX = regs[3]; break;
    case 8: in->minY = regs[2]; in->maxY = regs[3]; break;
    case 9: in->hotX = regs[1]; in->hotY = regs[2]; break;
    case 0x0b: regs[2] = regs[3] = 0; break; /* Motion counters: no motion between polls. */
    case 0x0f: in->mickeyX = regs[2]; in->mickeyY = regs[3]; break;
    default: in->unknownCalls++; break;
    }
}

static uint16_t biosKey(W2cInput *in)
{
    if (in->keyNext < in->keyCount)
        return in->keys[in->keyNext++];
    in->pastEnd++;
    return 0x011b; /* Past the script every read is Esc, so prompts close. */
}

void w2c_keyboardInt(W2cInput *in, uint16_t regs[4], uint16_t *zf)
{
    uint8_t ah = (uint8_t)(regs[0] >> 8);
    if (ah == 0x00 || ah == 0x10) {
        regs[0] = biosKey(in);
    } else if (ah == 0x01 || ah == 0x11) {
        *zf = in->keyNext >= in->keyCount;
        if (!*zf)
            regs[0] = in->keys[in->keyNext];
        else
            in->pastEnd++; /* A poll past the script: no key, counted as waiting. */
    } else if (ah == 0x02 || ah == 0x12) {
        regs[0] &= 0xff00;
    } else {
        in->unknownCalls++;
    }
}

static uint8_t dosKey(W2cInput *in)
{
    uint16_t key;
    if (in->pending) {
        key = in->pending & 0xff;
        in->pending = 0;
        return (uint8_t)key;
    }
    key = biosKey(in);
    if (!(key & 0xff))
        in->pending = (uint16_t)(0x100 | key >> 8);
    return (uint8_t)key;
}

int16_t w2c_dosConsoleInt(W2cInput *in, uint16_t regs[4], uint16_t *zf)
{
    uint8_t ah = (uint8_t)(regs[0] >> 8), ready = in->pending || in->keyNext < in->keyCount;
    switch (ah) {
    case 0x0b:
        regs[0] = (uint16_t)(regs[0] & 0xff00 | (ready ? 0xff : 0));
        in->pastEnd = (uint16_t)(in->pastEnd + !ready);
        return 1;
    case 0x07: case 0x08: regs[0] = (uint16_t)(regs[0] & 0xff00 | dosKey(in)); return 1;
    case 0x06:
        if ((regs[3] & 0xff) != 0xff)
            return 1; /* Console output: discarded. */
        *zf = !ready;
        if (ready) {
            regs[0] = (uint16_t)(regs[0] & 0xff00 | dosKey(in));
        } else {
            regs[0] &= 0xff00;
            in->pastEnd++;
        }
        return 1;
    case 0x0c: in->pending = 0; in->keyNext = in->keyCount; return 1;
    default: return 0;
    }
}

int16_t w2c_kbhitBlock(W2cInput *in, const uint8_t *unget)
{
    uint16_t regs[4] = {0x0b00, 0, 0, 0}, zf = 0;
    if (unget[0])
        return 1;
    w2c_dosConsoleInt(in, regs, &zf);
    return (int8_t)regs[0]; /* CBW */
}

uint16_t w2c_getchBlock(W2cInput *in, uint8_t *unget)
{
    uint16_t regs[4] = {0x0700, 0, 0, 0}, zf = 0;
    if (unget[0]) {
        unget[0] = 0;
        return unget[1];
    }
    w2c_dosConsoleInt(in, regs, &zf);
    return regs[0] & 0xff;
}

uint32_t w2c_clockBiosTicks(W2cClock *clock)
{
    clock->reads++;
    return ++clock->ticks;
}

void w2c_clockInt(W2cClock *clock, uint16_t regs[4])
{
    uint32_t ticks;
    if (regs[0] >> 8)
        return; /* Only AH=00h (read the tick count) is modelled; the rest change nothing. */
    ticks = w2c_clockBiosTicks(clock);
    regs[0] &= 0xff00; /* AL = 0: midnight not passed. */
    regs[2] = (uint16_t)(ticks >> 16);
    regs[3] = (uint16_t)ticks;
}

int16_t w2c_clockDosInt(W2cClock *clock, uint16_t regs[4])
{
    uint8_t ah = (uint8_t)(regs[0] >> 8);
    if (ah == 0x2a) { /* Saturday 1 January 1994. */
        regs[0] = 0x2a06;
        regs[2] = 1994;
        regs[3] = 0x0101;
        return 1;
    }
    if (ah == 0x2c) { /* 18.2 ticks a second: 5.49 hundredths each. */
        uint64_t hundredths = (uint64_t)w2c_clockBiosTicks(clock) * 549 / 100;
        uint32_t seconds = (uint32_t)(hundredths / 100), minutes = seconds / 60;
        regs[2] = (uint16_t)((minutes / 60 % 24) << 8 | minutes % 60);
        regs[3] = (uint16_t)((seconds % 60) << 8 | hundredths % 100);
        return 1;
    }
    return 0;
}

uint8_t w2c_clockPortIn(W2cClock *clock, uint16_t port)
{
    (void)port;
    return --clock->timer;
}

void w2c_soundInt(W2cSound *sound, uint16_t regs[4])
{
    if (sound->calls < W2C_SOUND_LOG)
        for (int i = 0; i < 4; ++i)
            sound->log[sound->calls][i] = regs[i];
    sound->calls++;
    if (regs[0] != 0x689 && regs[0] != 0x70c) /* DIGPAK and MIDPAK status queries make no sound. */
        sound->audible++;
    regs[0] = 0;
}
