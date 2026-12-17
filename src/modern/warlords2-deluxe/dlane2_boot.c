#include "dlane2.h"
#include <string.h>

#include <stdio.h>

#define DATA_AT(offset) (0x45730000UL + (offset))

static uint16_t wordAt(const uint8_t *p)
{
    uint16_t value;
    memcpy(&value, p, sizeof value);
    return value;
}

static void setWord(uint8_t *p, int16_t value)
{
    memcpy(p, &value, sizeof value);
}

static int16_t memoryLevel(int16_t reserve)
{
    int16_t kb;
    if (!W2D_CALL(w2d_l2_memoryKB)(&kb))
        kb = 0;
    kb = (int16_t)(kb - 16 * reserve);
    if (kb < 0x800)
        return -1;
    if (kb < 0x1466)
        return 0;
    return kb < 0x2c00 ? 1 : 2;
}

static void runSession(uint8_t *state, uint8_t *network, uint8_t disc)
{
    static const struct {
        int16_t group;
        uint16_t file, message, detail;
    } checks[] = {
        {6, 0x461, 0x476, 0x4a1}, {2, 0x4d6, 0x4ea, 0x515},
        {4, 0x54a, 0x55e, 0x589}, {1, 0x5c2, 0x5d2, 0x600},
        {8, 0x633, 0x63e, 0x661}
    };
    int i;
    if ((int16_t)wordAt(state + 12) == -1) {
        W2D_CALL(w2d_l2_missing)(DATA_AT(0x3fe), DATA_AT(0x431));
        return;
    }
    for (i = 0; i < (disc ? 4 : 5); ++i) {
        if (!W2D_CALL(w2d_l2_required)(checks[i].group, DATA_AT(checks[i].file))) {
            W2D_CALL(w2d_l2_missing)(DATA_AT(checks[i].message), DATA_AT(checks[i].detail));
            return;
        }
    }
    W2D_CALL(w2d_l2_startupA)();
    W2D_CALL(w2d_l2_startupB)();
    setWord(state + 6, W2D_CALL(w2d_l2_openData)(DATA_AT(0x685), 1));
    setWord(state + 8, W2D_CALL(w2d_l2_openData)(DATA_AT(0x695), 1));
    setWord(state + 10, W2D_CALL(w2d_l2_openData)(DATA_AT(0x6a3), 1));
    *network = (uint8_t)(W2D_CALL(w2d_l2_stations)() > 1);
    W2D_CALL(w2d_l2_launch)();
    W2D_CALL(w2d_l2_finishA)();
    W2D_CALL(w2d_l2_finishB)();
    W2D_CALL(w2d_l2_finishC)();
}

/* DOS argv points into a segment of NUL-terminated option strings. */
int16_t w2d_bootDeluxe(int16_t argc, const uint8_t *argv, const uint8_t *text, uint16_t textOffset, uint8_t *state, uint8_t *sound, uint8_t *network, const uint8_t *disc)
{
    static const uint16_t help[] = {
        0x122, 0x137, 0x157, 0x18c, 0x1b9, 0x1f4,
        0x22b, 0x262, 0x2ab, 0x2e5, 0x31d, 0x351
    };
    int16_t reserve = 0, volume = 10, level, error;
    int usage = 0, vesa = 0, i;
    for (i = 1; i < argc; ++i) {
        uint16_t offset = wordAt(argv + i * 4);
        const char *arg = (const char *)text + (uint16_t)(offset - textOffset);
        if (*arg == '-' || *arg == '/') {
            const char *option = arg + 1;
            if (strcmp(option, "ns") == 0)
                continue;
            if (strcmp(option, "?") == 0)
                usage = 1;
            else if (strcmp(option, "s") == 0)
                *sound = 0;
            else if (strcmp(option, "4") == 0)
                setWord(state + 12, 0);
            else if (strcmp(option, "8") == 0)
                setWord(state + 12, 1);
            else if (*option == 'o' || *option == 'm') {
                int16_t *value = *option == 'o' ? &reserve : &volume;
                if (!sscanf(option + 1, "%hd", value))
                    usage = 1;
            } else if (strcmp(option, "vesa") == 0 || strcmp(option, "v") == 0)
                vesa = 1;
            else
                goto unknown;
            continue;
        }
unknown:
        W2D_CALL(w2d_l2_console)(DATA_AT(0x109), offset | ((uint32_t)wordAt(argv + i * 4 + 2) << 16), 0);
        usage = 1;
    }
    if (usage) {
        for (i = 0; i < 12; ++i)
            W2D_CALL(w2d_l2_console)(DATA_AT(help[i]), 0, 0);
        return 0;
    }
    if (vesa)
        W2D_CALL(w2d_l2_vesa)();
    W2D_CALL(w2d_l2_reserve)(reserve);
    volume = (int16_t)((int16_t)(volume * 255) / 10);
    level = (int16_t)wordAt(state + 12);
    if (level == -1) {
        level = memoryLevel(reserve);
        setWord(state + 12, level);
    }
    W2D_CALL(w2d_l2_videoOptions)(1, 1);
    W2D_CALL(w2d_l2_setRoot)(DATA_AT(0x399));
    W2D_CALL(w2d_l2_setLevel)(level == -1 ? 0 : level);
    W2D_CALL(w2d_l2_bindExit)(0x07620008UL);
    W2D_CALL(w2d_l2_bindStart)(0x06050aa9UL);
    W2D_CALL(w2d_l2_setRate)(42);
    error = W2D_CALL(w2d_l2_sageInit)();
    if (error) {
        W2D_CALL(w2d_l2_sageDone)();
        if (error == 29)
            W2D_CALL(w2d_l2_console)(DATA_AT(0x3a5), 0, 0);
        else {
            W2D_CALL(w2d_l2_console)(DATA_AT(0x3d9), (uint16_t)error, 0);
            W2D_CALL(w2d_l2_console)(DATA_AT(0x3e3), W2D_CALL(w2d_l2_errorText)(error), 0);
        }
        W2D_CALL(w2d_l2_resetMode)();
        return 0;
    }
    W2D_CALL(w2d_l2_setColour)(4, 255, 0, 0, 0);
    W2D_CALL(w2d_l2_openScreen)(320, 200, DATA_AT(0x3ef));
    W2D_CALL(w2d_l2_selectFont)(14);
    *state = 1;
    W2D_CALL(w2d_l2_volume)(volume);
    W2D_CALL(w2d_l2_paths)();
    W2D_CALL(w2d_l2_setOrigin)(0, 0, 0);
    W2D_CALL(w2d_l2_enableMouse)(1);
    runSession(state, network, *disc);
    for (i = 0; i < 3; ++i)
        W2D_CALL(w2d_l2_closeData)((int16_t)wordAt(state + 6 + 2 * i));
    W2D_CALL(w2d_l2_teardown)();
    W2D_CALL(w2d_l2_waitTicks)(20);
    W2D_CALL(w2d_l2_sageDone)();
    W2D_CALL(w2d_l2_console)(DATA_AT(0x6b2), DATA_AT(0x6ec), (int16_t)wordAt(state + 12));
    return 0;
}
