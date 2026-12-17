/* The files of a random world (W2.EXE 2.2.4, 951c). */
#include "dlane16_world.h"
#include <ctype.h>
#include <stdio.h>

/* Literals of the original's data segment, 1fbe "random.itm" and 1fe2 "random.pcx". */
#define DATA(offset) (0x45730000u + (offset))

void rmNamedFile(uint8_t *path, const uint8_t *name, const char *extension)
{
    snprintf((char *)path, RM_PATH, "%s\\%s.%s", (const char *)name, (const char *)name, extension);
}

static void scenarioFile(uint8_t *path, const uint8_t *name, const char *file)
{
    snprintf((char *)path, RM_PATH, "scenario\\%s%s", (const char *)name, file);
}

static void cannot(const uint8_t *path, int16_t strings, int16_t group, const uint8_t *format, uint8_t *text)
{
    W2D_CALL(w2d_l16_stringText)(strings, group, 0);
    snprintf((char *)text, 2 * RM_PATH, (const char *)format, (const char *)path);
    W2D_CALL(w2d_l16_message)(text, 0, 0);
}

static int save(const uint8_t *path, const uint8_t *data, uint16_t size)
{
    int16_t file = W2D_CALL(w2d_l16_openResource)(RM_SCENARIO_FILE, path, RM_WRITE);
    if (file < 0) return 0;
    W2D_CALL(w2d_l16_writeFile)(file, data, size);
    W2D_CALL(w2d_l16_closeFile)(file);
    return 1;
}

/* 951c:0014. The old scenario's computer file and strategy pictures go first. frame is
   RM_FRAME_BYTES of cleared scratch, cleared again afterwards. */
void w2d_rmSaveWorld(uint8_t *ws, uint8_t *map, uint8_t *roads, const uint8_t *state, uint32_t *seed, const uint8_t *name,
                     const int16_t *strings, const uint8_t *format, uint8_t *text, uint8_t *signs, uint8_t *frame)
{
    static const char *const old[4] = {"\\ai.dat", "\\strat0.pcx", "\\strat1.pcx", "\\strat2.pcx"};
    scenarioFile(text, name, "");
    W2D_CALL(w2d_l16_makeDirectory)(text);
    for (int i = 0; i < 4; ++i) {
        scenarioFile(text, name, old[i]);
        W2D_CALL(w2d_l16_deleteFile)(text);
    }
    w2d_rmFinishRoads(ws, map, roads, state, seed);
    W2D_CALL(w2d_l16_showProgress)(92);
    W2D_CALL(w2d_l16_finishCities)();
    W2D_CALL(w2d_l16_finishAreas)();
    W2D_CALL(w2d_l16_showProgress)(94);
    W2D_CALL(w2d_l16_finishSpecials)();
    W2D_CALL(w2d_l16_showProgress)(96);
    w2d_rmMakeSigns(ws, map, roads, state, seed, name, text, signs);
    W2D_CALL(w2d_l16_showProgress)(98);
    w2d_rmWriteWorld(ws, map, roads, state, name, strings, format, text, frame);
    memset(frame, 0, RM_FRAME_BYTES);
    w2d_rmWriteState(state, name, strings, frame);
}

/* scenario.dat: a title and its lower case key, a description, and the counts the chooser shows. */
static void describe(uint8_t *info, const uint8_t *name, const uint8_t *state)
{
    snprintf((char *)info, 20, "%.19s", (const char *)name);
    snprintf((char *)info + 0x14, 8, "%.7s", (const char *)name);
    info[0] = (uint8_t)toupper(info[0]);
    memcpy(info + 0x1c, "A Random World", 15);
    rmPutWord(info + 0x3a, (int)strlen((const char *)info + 0x14));
    snprintf((char *)info + 0x3c, 8, "%.7s", (const char *)name);
    snprintf((char *)info + 0x44, 8, "%.7s", (const char *)name);
    rmPutWord(info + 0x4c, rmWord(state + STATE_CITIES));
    rmPutWord(info + 0x4e, rmWord(state + STATE_SIDES));
    rmPutWord(info + 0x50, 8);
    rmPutWord(info + 0x52, rmWord(state + STATE_SCENARIO));
}

/* 951c:032d. frame is DOS's own locals, cleared: the author record, the scenario record two bytes
   behind it and the path. DOS never clears them, so its two files carry stray stack bytes. */
void w2d_rmWriteWorld(const uint8_t *ws, const uint8_t *map, const uint8_t *roads, const uint8_t *state,
                      const uint8_t *name, const int16_t *strings, const uint8_t *format, uint8_t *text, uint8_t *frame)
{
    uint8_t *author = frame, *info = frame + RM_INFO_BYTES + 2, *path = info + RM_INFO_BYTES;
    const struct { const char *extension; const uint8_t *data; uint16_t size; } parts[4] = {
        {"map", map, RM_MAP_BYTES}, {"rd", roads, RM_ROAD_BYTES},
        {"cty", ws + RM_CITY_FILE, (uint16_t)rmWord(ws + RM_CITY_FILE_BYTES)},
        {"spc", ws + RM_SPECIAL_FILE, (uint16_t)rmWord(ws + RM_SPECIAL_FILE_BYTES)}};
    int saved = 1;
    for (int i = 0; i < 4 && saved; ++i) {
        rmNamedFile(path, name, parts[i].extension);
        saved = save(path, parts[i].data, parts[i].size);
    }
    if (saved) {
        snprintf((char *)path, RM_PATH, "scenario\\%s\\%s.itm", (const char *)name, (const char *)name);
        W2D_CALL(w2d_l16_copyResource)(8, DATA(0x1fbe), path);
        scenarioFile(path, name, "\\scenario.pcx");
        W2D_CALL(w2d_l16_copyResource)(8, DATA(0x1fe2), path);
        describe(info, name, state);
        snprintf((char *)path, RM_PATH, "%s\\scenario.dat", (const char *)name);
        saved = save(path, info, RM_INFO_BYTES);
    }
    if (saved) {
        memcpy(author, "The Diceman", 12);
        for (int i = 0; i < 5; ++i) author[0x14 + i * 0x1e] = 0;
        snprintf((char *)path, RM_PATH, "%s\\sceninfo.dat", (const char *)name);
        saved = save(path, author, RM_INFO_BYTES);
    }
    if (!saved) cannot(path, *strings, 1, format, text);
}

/* 951c:1265. The game state starts from the installed scenario with the wanted number, or Erythea.
   record is RM_INFO_BYTES of scratch and path RM_PATH bytes, both cleared afterwards. */
uint8_t w2d_rmLoadTemplate(const int16_t *scenario, const int16_t *strings, const uint8_t *format, uint8_t *text,
                           uint8_t *state, uint8_t *record, uint8_t *path)
{
    uint8_t name[RM_INFO_BYTES] = "Erythea";
    for (int16_t i = 0; *scenario && W2D_CALL(w2d_l16_readScenario)(i, record); ++i)
        if (rmWord(record + 0x52) == *scenario) {
            strcpy((char *)name, (const char *)record + 0x14);
            break;
        }
    memset(record, 0, RM_INFO_BYTES);
    rmNamedFile(path, name, "scn");
    int16_t file = W2D_CALL(w2d_l16_openResource)(RM_SCENARIO_FILE, path, RM_READ);
    if (file < 0) cannot(path, *strings, 0, format, text);
    memset(path, 0, RM_PATH);
    if (file < 0) return 0;
    W2D_CALL(w2d_l16_readFile)(file, state, RM_STATE_BYTES);
    W2D_CALL(w2d_l16_closeFile)(file);
    rmPutWord(state + STATE_SCENARIO, *scenario);
    return 1;
}

/* 951c:136a. A failure is only printed. path is RM_PATH bytes of scratch, cleared afterwards. */
void w2d_rmWriteState(const uint8_t *state, const uint8_t *name, const int16_t *strings, uint8_t *path)
{
    rmNamedFile(path, name, "scn");
    if (!save(path, state, RM_STATE_BYTES))
        W2D_CALL(w2d_l16_print)(W2D_CALL(w2d_l16_stringText)(*strings, 0, 0), path);
    memset(path, 0, RM_PATH);
}
