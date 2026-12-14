#ifndef WARLORDS2_CLASSIC_FE_DEVICES_H
#define WARLORDS2_CLASSIC_FE_DEVICES_H
#include <stdint.h>

/* Front-end devices in block form: the EGA/VGA card the Classic game drives (planar 16-colour modes, ports
   3C0h-3DAh, the A000h window), the mouse and keyboard as a scripted input queue, the clock and the sound driver.
   Rebuilt front-end functions take these blocks the way they take globals. The checker drives the ORIGINAL code
   through the same functions (tools/check_devices.py: port, A000h window, 0040:006C and INT 33h/16h/21h/1Ah/66h
   hooks), so both sides run one device model and their device blocks are compared byte for byte after the call.

   Not modelled: chain-4 and odd/even addressing, CRTC timing beyond the retrace bit, the attribute
   controller's effect on output, mouse motion between polls (each status read takes the next sample; the
   motion counters read 0), the BIOS clock's midnight wrap, the sound itself (calls are logged, never heard). */

typedef struct W2cVga {
    uint8_t seqIndex, gcIndex, attrIndex, attrFlip, crtcIndex, dacWrite, dacRead, dacStep; /* 0 */
    uint8_t misc, pelMask, featureControl, reserved;                                       /* 8 */
    uint16_t statusReads, unknownPorts;                                                    /* 12 */
    uint8_t seq[8];                                                                         /* 16 */
    uint8_t gc[16];                                                                         /* 24 */
    uint8_t attr[32];                                                                       /* 40 */
    uint8_t crtc[32];                                                                       /* 72 */
    uint8_t latch[4];                                                                       /* 104 */
    uint8_t dac[768];                                                                       /* 108 */
    uint8_t planes[4][65536];                                                               /* 876 */
} W2cVga;

/* Past the end of the script keys read as Esc and the mouse button alternates pressed/released at the last
   position, so waits that accept them end; every read or poll past the end counts in pastEnd (the checker stops
   a case whose original goes past its limit as "waits for input"). */
#define W2C_INPUT_SAMPLES 32
typedef struct W2cInput {
    uint16_t mouseCount, mouseNext, keyCount, keyNext;   /* 0 */
    uint16_t pending, pastEnd, cursor, unknownCalls;     /* 8: pending = 0x100 | scan of an extended key */
    uint16_t setX, setY, minX, maxX, minY, maxY;         /* 16: INT 33h AX=4, 7, 8 */
    uint16_t mickeyX, mickeyY, hotX, hotY;               /* 28: AX=0Fh, AX=9 */
    uint16_t mouse[W2C_INPUT_SAMPLES][3];                /* 36: buttons, x, y */
    uint16_t keys[W2C_INPUT_SAMPLES];                    /* 228: scan << 8 | ascii */
} W2cInput;

/* The clock: the BIOS tick count advances by one on every read (0040:006Ch, INT 1Ah AH=0, INT 21h AH=2Ch), so
   delay and animation loops end; the timer byte (ports 40h-42h) falls by one per read. */
typedef struct W2cClock {
    uint32_t ticks;           /* 0 */
    uint16_t reads;           /* 4 */
    uint8_t timer, pad;       /* 6 */
} W2cClock;

/* The sound driver (MIDPAK/DIGPAK on INT 66h) as no driver: every call answers AX=0 and is logged. */
#define W2C_SOUND_LOG 16
typedef struct W2cSound {
    uint16_t calls, audible;              /* 0: audible = calls other than status queries */
    uint16_t log[W2C_SOUND_LOG][4];       /* 4: AX, BX, CX, DX of the first calls */
} W2cSound;

uint8_t w2c_vgaIn(W2cVga *vga, uint16_t port);
void w2c_vgaOut(W2cVga *vga, uint16_t port, uint8_t value);
void w2c_vgaOutWord(W2cVga *vga, uint16_t port, uint16_t value);
uint8_t w2c_vgaRead(W2cVga *vga, uint16_t offset);
void w2c_vgaWrite(W2cVga *vga, uint16_t offset, uint8_t value);

/* regs = AX, BX, CX, DX in and out; *zf the zero flag after the call (INT 16h AH=01h, INT 21h AH=06h). */
void w2c_mouseInt(W2cInput *in, uint16_t regs[4]);
void w2c_keyboardInt(W2cInput *in, uint16_t regs[4], uint16_t *zf);
int16_t w2c_dosConsoleInt(W2cInput *in, uint16_t regs[4], uint16_t *zf); /* 0 when AH is not a console call */

/* Borland's kbhit (1000:38dc) and getch (1000:3708) on the ungetch byte pair at ds:0x3ebe. */
int16_t w2c_kbhitBlock(W2cInput *in, const uint8_t *unget);
uint16_t w2c_getchBlock(W2cInput *in, uint8_t *unget);

uint32_t w2c_clockBiosTicks(W2cClock *clock);                     /* a read of 0040:006Ch */
void w2c_clockInt(W2cClock *clock, uint16_t regs[4]);             /* INT 1Ah */
int16_t w2c_clockDosInt(W2cClock *clock, uint16_t regs[4]);       /* INT 21h 2Ah/2Ch; 0 for any other AH */
uint8_t w2c_clockPortIn(W2cClock *clock, uint16_t port);          /* ports 40h-42h */
void w2c_soundInt(W2cSound *sound, uint16_t regs[4]);             /* INT 66h */

#endif
