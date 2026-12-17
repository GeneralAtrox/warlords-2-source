#include "dlane17.h"
#include "dlane16_terrain.h"
#include <stdio.h>

void w2d_rmCreateScenario(const uint8_t *input, uint8_t *cfg, uint8_t *path)
{
    static const char *files[] = {"cityname", "armyname", "shldname", "terrname"};
    static const int offsets[] = {40, 30, 50, 60};
    memcpy(cfg, input, 82);
    W2D_CALL(w2d_l17_findScenario)(cfg);
    sprintf((char *)path, "scenario\\%s", cfg);
    W2D_CALL(w2d_l17_makeDirectory)(path);
    for (int i = 0; i < 4; ++i) {
        int16_t file;
        const uint8_t *name = cfg + offsets[i];
        sprintf((char *)path, "scenario\\%s\\%s.dat", cfg, files[i]);
        file = W2D_CALL(w2d_l17_createFile)(path, 0x8302);
        if (file >= 0) {
            W2D_CALL(w2d_l17_writeName)(file, name, (uint16_t)(strlen((const char *)name) + 1));
            W2D_CALL(w2d_l17_closeData)(file);
        }
    }
    W2D_CALL(w2d_l17_generateScenario)();
    W2D_CALL(w2d_l17_findScenario)(cfg);
}

void w2d_rmGenerateScenario(const uint8_t *cfg, const int16_t *file, uint8_t *terrain,
    uint8_t *scenario, uint8_t *selection, const uint8_t *title)
{
    uint32_t labels[4];
    int16_t method = rmWord(cfg + 10);
    W2D_CALL(w2d_l17_openDialog)(37, 0x44c8002f, 0x44c80034, 0x44c80020, 0x44c80025, 0x44c8002a);
    for (int16_t i = 4; i > 0; --i)
        labels[i - 1] = W2D_CALL(w2d_l17_text)(*file, 137, i);
    W2D_CALL(w2d_l17_showLabels)(0x4573263e, labels[0], labels[1], labels[2], labels[3], 0x4573263f, 0x45732640);
    strcpy((char *)terrain, (const char *)cfg + 60);
    strcpy((char *)scenario, (const char *)cfg);
    W2D_CALL(w2d_l17_generate)(rmWord(cfg + 22), rmWord(cfg + 24), rmWord(cfg + 70 + method * 2),
        rmWord(cfg + 28), method, rmWord(cfg + 12));
    W2D_CALL(w2d_l17_reindex)();
    strcpy((char *)selection, (const char *)title);
    W2D_CALL(w2d_l17_closeDialog)();
}
