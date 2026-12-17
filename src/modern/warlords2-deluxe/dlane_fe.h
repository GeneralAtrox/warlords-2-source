#ifndef W2D_FE_H
#define W2D_FE_H
#include "scenario.h"
#include "saved_city.h"

int w2d_startWorld(const char *install, W2DScenario *s, W2DSavedCitySession *session, uint32_t seed, int console);
int w2d_newScenario(const char *install, const char *folder, W2DSavedCitySession *session, uint32_t seed);
int w2d_isAiOnlyRequest(int argc, char **argv);
int w2d_runAiOnly(int argc, char **argv);
int w2d_stepComputerTurn(W2DSavedCitySession *s, const char *install);

#ifdef _WIN32
#include "w2_screen.h"
#include "dlane10_setup.h"
#include "map_pictures.h"

typedef struct {
    W2DSavedCitySession *session;
    W2DPoint *center;
    void (*redraw)(void *ctx, W2DPoint target);
    int (*frame)(void *ctx);
    void (*blit_present)(void *ctx);
    void (*status)(void *ctx, const char *msg, const W2DArmy *a);
    void *ctx;
} W2DFeGameHost;

int fe_handleGameKey(const W2DFeGameHost *h, int key);
void fe_handleGameClick(const W2DFeGameHost *h, W2DPoint pos, int right_click);

enum { FE_START, FE_SCENARIO, FE_SETUP, FE_SETS, FE_MAP, FE_EXIT };
enum { ARMY_SET, CITY_SET, SHIELD_SET, TERRAIN_SET, SET_COUNT };
enum { FE_ROWS = 1000, FE_VISIBLE = 10, FE_BUTTONS = 36 };
typedef struct {
    W2Screen *screen;
    const char *root, *shots;
    int page, failed, pressed, redraw, kind, canReturn, canQuit;
    uint32_t seed, table;
    uint8_t view[22 + FE_BUTTONS * 33], changed;
    char label[FE_BUTTONS][48];
    uint8_t current[85], record[85], network, busy, owners[160], dirty[8], lastEnhance[8];
    uint8_t options[11], pending[8], host;
    int16_t mode[8], control[8], present[8], enhance[8], lastMode[8], lastControl[8];
    int16_t mail, greatest, index, box[30], boxes;
    char rows[FE_ROWS][21], stats[5][33], sets[SET_COUNT][10];
    W2DScenario scenario;
    W2DSavedCitySession session;
    W2DDisplayPalette palette;
} W2DFront;

extern W2DFront fe;
int w2d_frontRequest(int argc, char **argv);
int w2d_runFrontEnd(int argc, char **argv);
int fe_map(void);
int fe_shot(const char *name);
int fe_picture(const char *group, const char *dir, const char *base, int count, int w, int h, uint8_t *out);
void fe_text(int x, int y, int width, const char *text, int color);
void fe_rect(int x, int y, int w, int h, int color);
void fe_blit(const uint8_t *data, int stride, int x, int y, int w, int h);
void fe_draw(void);
void fe_add(int id, int key, int x, int y, int w, int h, const char *label);
int fe_input(void);
void fe_list(int id);
void fe_sets(int kind);
void fe_choose(int accept);
int fe_readSetDefaults(void);
int fe_installArmy(void);
void fe_openSetup(void);
#endif
#endif
