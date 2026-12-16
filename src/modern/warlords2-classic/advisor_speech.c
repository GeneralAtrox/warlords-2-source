#include "advisor_speech.h"
#include "lane4_calls.h"
#include <string.h>

#define UNDER_AT 0x31252634u /* ds:0x2634 */

enum { MOMENT = 0, BEGIN, GREET, QUIET, GOODBYE, ADVICE };
enum { PORTRAIT = 0x32, EYES = 0x33, PORTRAIT_X = 0x98, PORTRAIT_Y = 15, PORTRAIT_WIDTH = 0x160, PORTRAIT_HEIGHT = 0x1ba };
/* FILE.DAT: the spoken files, and the same advice as text 30 groups on. */
enum { LOSING = 0x28, GAINING = 0x2e, POOR = 0x36, RICH, NO_HERO, MANY_HEROES, ANY_MESSAGE, GREETING = 0x3b, TEXTS = 30 };
/* Per side in the scenario: which way its cities went when last spoken about, and how many it had then. */
enum { WENT = 0x100, LAST = 0x108, GOLD = 0x185, SIDE_BYTES = 20, ARMY_COUNT = 0x181, ARMY_BYTES = 22, HERO_TYPE = 28 };
enum { SUBTITLE_X = 0x138, SUBTITLE_Y = 0x198, SUBTITLE_HEIGHT = 17, SUBTITLE_BYTES = 0x80 };

/* The FILE.DAT group of the advice, or 0 for none. */
static int advice(uint8_t *scenario, const uint8_t *owned, int heroes)
{
    int side = l4_word(scenario, SCN_SIDE), cities = l4_word(owned, 2 * side), fives = cities / 5;
    int last = (int8_t)scenario[LAST + side], gold = l4_word(scenario, GOLD + SIDE_BYTES * side);
    if (last > cities || last + 5 <= cities) {
        int lost = last > cities;
        scenario[WENT + side] = lost ? 2 : 1;
        scenario[LAST + side] = (uint8_t)(5 * fives);
        if (lost) return LOSING + (fives > 6 ? 6 : fives);
        return fives >= 2 && fives <= 7 ? GAINING + fives : GAINING + 1;
    }
    if (W2C_CALL(w2c_l4GameTurn)() % 7) return 0;
    if (gold < 100) return POOR;
    if (gold > 2800) return RICH;
    if (heroes <= 0) return NO_HERO;
    if (heroes >= 5) return MANY_HEROES;
    return W2C_CALL(w2c_l4Dice)(1, 5, 0) == 1 ? ANY_MESSAGE : 0;
}

static void start_speaking(int16_t kind, int voice, const uint8_t *text)
{
    static const int8_t file[] = {GREETING + 1, GREETING + 2, GREETING, 0, GREETING + 3};
    if ((uint16_t)kind > ADVICE || kind == QUIET) return;
    if (!voice) {
        if (kind == ADVICE) W2C_CALL(w2c_l4Subtitles)(text);
        else W2C_CALL(w2c_l4SubtitlesAt)(W2C_CALL(w2c_l4FileText)(file[kind], 1));
        return;
    }
    if (kind != GREET) W2C_CALL(w2c_l4SampleWait)();
    int16_t sample = kind == ADVICE ? W2C_CALL(w2c_l4SampleLoadOwn)(text) :
        W2C_CALL(w2c_l4SampleLoad)(W2C_CALL(w2c_l4FileText)(file[kind], 0));
    if (sample >= 0) W2C_CALL(w2c_l4SamplePlay)(sample, 2);
}

/* One blink: half closed, closed, half closed, open. */
static void blink(void)
{
    static const int16_t row[4] = {47, 94, 47, 0};
    for (int i = 0; i < 4; ++i) {
        if (i) W2C_CALL(w2c_l4Wait)(2);
        W2C_CALL(w2c_l4Retrace)();
        W2C_CALL(w2c_l4Part)(EYES, 0, row[i], 160, 47, 232, 261);
    }
}

static void lock_under(uint8_t *under)
{
    for (int i = 0; i < l4_planes(under); ++i)
        l4_putLong(under, L4_PLANE_AT + 4 * i, W2C_CALL(w2c_l4LockPlane)(l4_long(under, L4_PLANE_HANDLES + 4 * i)));
}

void w2c_playAdvisorSpeech(int16_t kind, const uint8_t *speech_off, const uint8_t *voice, uint8_t *scenario,
    const uint8_t *owned, const uint8_t *armies, uint8_t *under, uint8_t *work)
{
    int speaks = l4_word(voice, 0) != 0;
    if (l4_word(speech_off, 0)) return;
    W2C_CALL(w2c_l4MemoryTrim)();
    if (kind == ADVICE) {
        int side = l4_word(scenario, SCN_SIDE), heroes = 0;
        if (l4_word(owned, 2 * side) >= 40) return;
        for (int i = l4_word(scenario, ARMY_COUNT) - 1; i >= 0; --i)
            heroes += armies[ARMY_BYTES * i + 4] == HERO_TYPE && (int8_t)armies[ARMY_BYTES * i + 5] == side;
        int group = advice(scenario, owned, heroes);
        if (!group) return;
        uint32_t name = W2C_CALL(w2c_l4FileText)((int16_t)(speaks ? group : group + TEXTS), -1);
        if (group == ANY_MESSAGE) W2C_CALL(w2c_l4FormatText)(work, name);
        else W2C_CALL(w2c_l4StrCopy)(work, name);
        if (W2C_CALL(w2c_l4GameTurn)() == 1) {
            memset(work, 0, 0x50);
            return;
        }
    }
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4SampleWait)();
    if (W2C_CALL(w2c_l4BoxAlloc)(UNDER_AT, PORTRAIT_WIDTH, PORTRAIT_HEIGHT)) {
        lock_under(under);
        W2C_CALL(w2c_l4CopyRect)(L4_SCREEN, PORTRAIT_X, PORTRAIT_Y, PORTRAIT_WIDTH, PORTRAIT_HEIGHT, UNDER_AT, 0, 0);
        for (int i = 0; i < l4_planes(under); ++i) W2C_CALL(w2c_l4MemUnlock)(l4_long(under, L4_PLANE_HANDLES + 4 * i));
        W2C_CALL(w2c_l4Retrace)();
        W2C_CALL(w2c_l4Sprite)(PORTRAIT, 0, 0, PORTRAIT_WIDTH, PORTRAIT_HEIGHT, PORTRAIT_X, PORTRAIT_Y);
        start_speaking(kind, speaks, work);
        int ticks = W2C_CALL(w2c_l4Dice)(1, 30, 10);
        while (W2C_CALL(w2c_l4SamplePlaying)() && speaks) {
            W2C_CALL(w2c_l4Wait)(1);
            if (++ticks > 40) {
                ticks = 0;
                blink();
            }
        }
        W2C_CALL(w2c_l4SampleWait)();
        if (speaks) W2C_CALL(w2c_l4Wait)(6);
        lock_under(under);
        W2C_CALL(w2c_l4Retrace)();
        W2C_CALL(w2c_l4CopyRect)(UNDER_AT, 0, 0, PORTRAIT_WIDTH, PORTRAIT_HEIGHT, L4_SCREEN, PORTRAIT_X, PORTRAIT_Y);
        W2C_CALL(w2c_l4BoxFree)(UNDER_AT);
        W2C_CALL(w2c_l4MouseShow)();
        W2C_CALL(w2c_l4MemoryTrim)();
    }
    memset(work, 0, 0x50);
}

/* Shows one line until a key or 40 ticks. Returns 0 without memory for what is behind it. */
static int show_line(const uint8_t *text, uint8_t *box)
{
    int16_t width = (int16_t)(W2C_CALL(w2c_l4TextWidthOwn)(text) / 16 * 16 + 16);
    if (!W2C_CALL(w2c_l4BoxAllocOwn)(box, width, SUBTITLE_HEIGHT)) return 0;
    W2C_CALL(w2c_l4MemoryTrim)();
    lock_under(box);
    W2C_CALL(w2c_l4SaveUnder)(L4_SCREEN, SUBTITLE_X - width / 2, SUBTITLE_Y, width, SUBTITLE_HEIGHT, box, 0, 0);
    for (int i = 0; i < l4_planes(box); ++i) W2C_CALL(w2c_l4MemUnlock)(l4_long(box, L4_PLANE_HANDLES + 4 * i));
    W2C_CALL(w2c_l4TextCentredOwn)(SUBTITLE_X, SUBTITLE_Y, text);
    W2C_CALL(w2c_l4WaitForKey)(40);
    W2C_CALL(w2c_l4PutBack)(box, 0, 0, width, SUBTITLE_HEIGHT, L4_SCREEN, SUBTITLE_X - width / 2, SUBTITLE_Y);
    W2C_CALL(w2c_l4BoxFreeOwn)(box);
    return 1;
}

void w2c_drawAdvisorSubtitles(uint32_t path, uint8_t *text, uint8_t *box)
{
    int16_t file = W2C_CALL(w2c_l4OpenSubtitles)(path, 2);
    if (file < 0) return;
    W2C_CALL(w2c_l4ReadSubtitles)(file, text, SUBTITLE_BYTES);
    W2C_CALL(w2c_l4Close)(file);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    int at = 0, last = 0, shown = 1;
    for (int line = 0; line < 5 && !last && shown; ++line) {
        int from = at, end = 0;
        while (at < SUBTITLE_BYTES && !end) {
            end = text[at] == '|' || text[at] == '~';
            last = text[at] == '~';
            if (end) text[at] = 0;
            ++at;
        }
        W2C_CALL(w2c_l4MemoryTrim)();
        shown = show_line(text + from, box);
    }
    if (shown) W2C_CALL(w2c_l4MemoryTrim)();
    memset(text, 0, SUBTITLE_BYTES);
    memset(box, 0, 0x38);
}
