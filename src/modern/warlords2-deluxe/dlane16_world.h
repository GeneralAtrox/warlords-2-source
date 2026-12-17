#ifndef WARLORDS2_DELUXE_DLANE16_WORLD_H
#define WARLORDS2_DELUXE_DLANE16_WORLD_H

#include "dlane16_relief.h"
#include "scenario_world.h"

/* The finished random world (W2.EXE 2.2.4, 951c): pictures, roads, signposts and its files.
   map    the tile map, seg 2dc1: a word a square, 224 bytes a row; only the low byte is the picture
   roads  seg 297d: a byte a square, 112 a row, the road picture in the low five bits
   state  the game state, seg 3ba8
   strings, format  the string file's handle (ds:0x00b3) and the text DOS finds through it
   text   ds:0x99ee, the shared line buffer */
enum {
    RM_MAP_ROW = 224, RM_MAP_BYTES = 0x8880, RM_ROAD_BYTES = 0x4440, RM_STATE_BYTES = 0x2ee3,
    RM_ROAD_PICTURE = 0x1f, RM_CITY_PICTURE = 0x6e4, RM_SITE_PICTURE = 0x724, RM_CAPITAL_PICTURE = 0x728,
    RM_CITY_COUNT = 0x2a, RM_CITY_FILE_BYTES = 0x1064, RM_SPECIAL_FILE_BYTES = 0x1066,
    RM_CITY_FILE = 0x1f56, RM_SPECIAL_FILE = 0x3e96, RM_SIGN_TOWARDS = 0x1888, RM_SIGN_DISTANCE = 0x189c,
    RM_SAYINGS = 0x18b0, RM_SAYING_BYTES = 60, RM_SAYING_LINE = 30,
    STATE_SCENARIO = 0x161, STATE_CLASSES = 0x710, STATE_SIDES = 0x80f, STATE_SIDE_BYTES = 0x1f,
    STATE_CITIES = 0x157b, STATE_CITY_BYTES = 0x41,
    SIGN_BYTES = 0x68, SIGN_LINE = 50, SIGN_MOST = 70,
    RM_WRITE = 0x8302, RM_READ = 0x8001, RM_SCENARIO_FILE = 6, RM_PATH = 50,
    RM_INFO_BYTES = 0x54, RM_FRAME_BYTES = 0xdc
};

static inline uint8_t *rmPicture(uint8_t *map, int x, int y)
{
    return map + y * RM_MAP_ROW + x * 2;
}

/* Every picture has two versions, laid like a chessboard. */
static inline int rmVersion(int x, int y)
{
    return (x + y) & 1 ? 0 : 2;
}

/* dlane16_smooth.c */
void w2d_rmSmooth(uint8_t *ws, uint8_t *map, const uint8_t *state, uint32_t *seed);
void w2d_rmFirstPictures(uint8_t *ws, uint8_t *map, const uint8_t *state);
void w2d_rmSmoothTerrain(uint8_t *ws, uint8_t *map, uint32_t *seed);
int16_t w2d_rmWaterAround(uint8_t *ws, int16_t x, int16_t y);
int16_t w2d_rmForestAround(uint8_t *ws, int16_t x, int16_t y);
int16_t w2d_rmMountainsAround(uint8_t *ws, int16_t x, int16_t y);
int16_t w2d_rmHillsAround(uint8_t *ws, int16_t x, int16_t y);
uint8_t w2d_rmStraightShore(uint8_t *ws, int16_t x, int16_t y);
void rmLay(uint8_t *ws, uint8_t *map, int x, int y, uint8_t tile, int shape);

/* dlane16_roads.c */
int16_t w2d_rmRoadsAround(const uint8_t *ws, uint8_t *map, const uint8_t *roads, const uint8_t *state, int16_t x, int16_t y);
void w2d_rmFinishRoads(uint8_t *ws, uint8_t *map, uint8_t *roads, const uint8_t *state, uint32_t *seed);
void w2d_rmMakeSigns(uint8_t *ws, uint8_t *map, const uint8_t *roads, const uint8_t *state, uint32_t *seed,
                     const uint8_t *name, uint8_t *text, uint8_t *signs);

/* dlane16_world.c */
void rmNamedFile(uint8_t *path, const uint8_t *name, const char *extension);
void w2d_rmSaveWorld(uint8_t *ws, uint8_t *map, uint8_t *roads, const uint8_t *state, uint32_t *seed, const uint8_t *name,
                     const int16_t *strings, const uint8_t *format, uint8_t *text, uint8_t *signs, uint8_t *frame);
void w2d_rmWriteWorld(const uint8_t *ws, const uint8_t *map, const uint8_t *roads, const uint8_t *state,
                      const uint8_t *name, const int16_t *strings, const uint8_t *format, uint8_t *text, uint8_t *frame);
uint8_t w2d_rmLoadTemplate(const int16_t *scenario, const int16_t *strings, const uint8_t *format, uint8_t *text,
                           uint8_t *state, uint8_t *record, uint8_t *path);
void w2d_rmWriteState(const uint8_t *state, const uint8_t *name, const int16_t *strings, uint8_t *path);

#endif
