/* Showing the random scenario dialog (W2.EXE 2.2.4, a304). */
#include "dlane16_dialog.h"

/* The far address of a handler in the overlay's entry table. */
#define HANDLER(offset) (0x44950000u + (offset))

/* a304:0000 */
void w2d_openRandmap(uint8_t *dialog, const uint8_t *network)
{
    w2d_initRandmap(dialog, network);
    dialog[RANDMAP_DONE] = 0;
    W2D_CALL(w2d_l16_openDialog)(RANDMAP_DIALOG, HANDLER(0x34), 0, HANDLER(0x2f), HANDLER(0x2a), 0);
    for (int16_t button = 1; button <= 10; ++button) W2D_CALL(w2d_l16_setButton)(button, BUTTON_UP);
    for (int16_t area = 1; area <= SLIDERS; ++area) W2D_CALL(w2d_l16_enableArea)(area);
    W2D_CALL(w2d_l16_setStre)(1, dialog + RANDMAP_OPTIONS);
    if (*network) W2D_CALL(w2d_l16_disableStre)(1);
    else W2D_CALL(w2d_l16_activateStre)(1);
    W2D_CALL(w2d_l16_refresh)();
}

/* a304:01f5 */
void w2d_randmapLegal(uint8_t *dialog, uint8_t *record)
{
    static const int16_t pictures[3] = {477, 414, 351};  /* ds:0x24f0, the map of each size */
    w2d_randmapSets(dialog, record);
    int16_t size = randWord(dialog, RANDMAP_SIZE);
    int switched = randWord(dialog, RANDMAP_SWITCH) != 0;
    for (int16_t i = 0; i < 3; ++i) W2D_CALL(w2d_l16_setButton)((int16_t)(11 + i), size == i ? BUTTON_HELD : BUTTON_UP);
    W2D_CALL(w2d_l16_disableButton)(switched ? 14 : 15);
    W2D_CALL(w2d_l16_setButton)(switched ? 15 : 14, BUTTON_UP);
    W2D_CALL(w2d_l16_blit)(109, pictures[size], 0, 63, 81, 35, 101);
    w2d_drawRandmap(dialog);
    randPut(dialog, RANDMAP_PIXEL, 0);
    W2D_CALL(w2d_l16_refresh)();
}

static void drawSlider(uint8_t *dialog, int i)
{
    static const int16_t top[SLIDERS] = {103, 126, 150, 174}, knob[SLIDERS] = {2, 15, 28, 41};
    static const int16_t least[SLIDERS] = {5, 5, 0, 9}, most[SLIDERS] = {18, 18, 0, 22};
    int16_t value = randWord(dialog, RANDMAP_VALUE + 2 * i), pixel = randWord(dialog, RANDMAP_PIXEL);
    int16_t first = i == SLIDER_CITIES ? randWord(dialog, RANDMAP_LEAST) : least[i];
    int16_t last = i == SLIDER_CITIES ? randWord(dialog, RANDMAP_MOST) : most[i];
    int random = randWord(dialog, RANDMAP_RANDOM + 2 * i) != 0;
    if (value == randWord(dialog, RANDMAP_SHOWN + 2 * i)) return;
    W2D_CALL(w2d_l16_paintRect)(SLIDER_LEFT, top[i], 429, (int16_t)(top[i] + 9));
    randPut(dialog, RANDMAP_SHOWN + 2 * i, value);
    if (i == SLIDER_CITIES) randPut(dialog, RANDMAP_SIZE_CITIES + 2 * randWord(dialog, RANDMAP_SIZE), value);
    if (!pixel) pixel = (int16_t)((value - first) * (i == SLIDER_CITIES ? randWord(dialog, RANDMAP_SCALE) : 8));
    if (value == last || random) pixel = SLIDER_LAST;
    if (value == first && !random) pixel = 0;
    W2D_CALL(w2d_l16_blit)(109, 229, random ? 54 : knob[i], pixel, 9, SLIDER_LEFT, top[i]);
}

/* a304:02a1. "[?]" for a surprise, else "[%d%]" or, for the cities, "[%d]". The number is a variable
   argument: DOS passes none with "[?]". */
void w2d_drawRandmap(uint8_t *dialog)
{
    static const uint16_t surprise[SLIDERS] = {0x252e, 0x2538, 0x2542, 0x254b};
    static const uint16_t number[SLIDERS] = {0x2532, 0x253c, 0x2546, 0x254f};
    for (int i = 0; i < SLIDERS; ++i) {
        int random = randWord(dialog, RANDMAP_RANDOM + 2 * i) != 0;
        W2D_CALL(w2d_l16_setLabel)((int16_t)(i + 1), RANDMAP_DATA(random ? surprise[i] : number[i]),
                                   random ? 0 : randWord(dialog, RANDMAP_VALUE + 2 * i));
    }
    for (int i = 0; i < SLIDERS; ++i) drawSlider(dialog, i);
}

/* a304:0844. The other fourteen stages do nothing. */
void w2d_randmapPrePost(int16_t stage, const uint8_t *network)
{
    if (stage == 2) W2D_CALL(w2d_l16_dialogStage)(RANDMAP_DIALOG);
    if (stage != 16) return;
    W2D_CALL(w2d_l16_notifyView)();
    if (!*network) W2D_CALL(w2d_l16_activateStre)(1);
}

enum { TERRAIN, ARMIES, CITIES, SHIELDS };

static int16_t openIndex(int kind)
{
    switch (kind) {
    case TERRAIN: return W2D_CALL(w2d_l16_openTerrainIndex)();
    case ARMIES: return W2D_CALL(w2d_l16_openArmyIndex)();
    case CITIES: return W2D_CALL(w2d_l16_openCityIndex)();
    default: return W2D_CALL(w2d_l16_openShieldIndex)();
    }
}

static uint8_t nextIndex(int kind, int16_t file, uint8_t *record)
{
    switch (kind) {
    case TERRAIN: return W2D_CALL(w2d_l16_nextTerrainIndex)(file, record);
    case ARMIES: return W2D_CALL(w2d_l16_nextArmyIndex)(file, record);
    case CITIES: return W2D_CALL(w2d_l16_nextCityIndex)(file, record);
    default: return W2D_CALL(w2d_l16_nextShieldIndex)(file, record);
    }
}

static int sameName(const uint8_t *a, const uint8_t *b)
{
    for (;; ++a, ++b) {
        int x = *a >= 'A' && *a <= 'Z' ? *a + 32 : *a, y = *b >= 'A' && *b <= 'Z' ? *b + 32 : *b;
        if (x != y) return 0;
        if (!x) return 1;
    }
}

/* a304:09f8. Shows the title of each chosen picture set; one that is no longer installed
   gives way to the game's own. A record is a directory name of 10 bytes and a title. */
void w2d_randmapSets(uint8_t *dialog, uint8_t *record)
{
    static const struct { int16_t chosen, label; const char *name, *title; } sets[4] = {
        {RANDMAP_TERRAIN, 7, "grass", "Grassland"}, {RANDMAP_ARMIES, 5, "erythea", "Erythea"},
        {RANDMAP_CITIES, 6, "erythea", "Erythea"}, {RANDMAP_SHIELDS, 8, "erythea", "Erythea"}};
    for (int kind = TERRAIN; kind <= SHIELDS; ++kind) {
        uint8_t *title = record + RANDMAP_NAME, *chosen = &dialog[sets[kind].chosen];
        int16_t file = openIndex(kind);
        int found = 0;
        while (!found && (uint8_t)nextIndex(kind, file, record)) found = sameName(chosen, record);
        if (found) W2D_CALL(w2d_l16_setStrv)(sets[kind].label, title);
        W2D_CALL(w2d_l16_closeFile)(file);
        if (found) continue;
        strcpy((char *)chosen, sets[kind].name);
        strcpy((char *)title, sets[kind].title);
        W2D_CALL(w2d_l16_setStrv)(sets[kind].label, title);
    }
    memset(record, 0, RANDMAP_RECORD);
    W2D_CALL(w2d_l16_refresh)();
}
