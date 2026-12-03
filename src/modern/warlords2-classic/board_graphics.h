#ifndef WARLORDS2_CLASSIC_BOARD_GRAPHICS_H
#define WARLORDS2_CLASSIC_BOARD_GRAPHICS_H

#include "map_display.h"
#include "map_picture.h"

typedef struct {
  uint8_t *bits;
  uint16_t stride, height;
} W2cPictureMask;

typedef struct {
  W2cPicture pictures[W2C_PIC_ARMY0 + 9], viewport;
  W2cPictureMask masks[W2C_PIC_ARMY_MASK0 + 9];
  W2cMapPalette palette;
  W2cSearchEdition edition;
  int side_symbols;
} W2cBoardGraphics;

/* Initialise graphics and masks to zero. The caller owns the allocations. */
int w2c_makePictureMask(W2cPictureMask *mask, const W2cPicture *picture,
                        unsigned transparent_color);
void w2c_blendMaskedPlane(const uint8_t *source, uint16_t source_stride,
                          uint8_t *destination, uint16_t destination_stride,
                          const uint8_t *mask, uint16_t mask_stride,
                          unsigned words, unsigned rows);
void w2c_paintArmyStack(const W2cMapPainter *painter, W2cSearchEdition edition,
                        int side_symbols,
                        void (*vertical_line)(void *, int, int, int, int),
                        int side, int type, int count, int column, int row);
W2cMapPainter w2c_boardPainter(W2cBoardGraphics *graphics);
int w2c_loadBoardGraphics(W2cBoardGraphics *graphics, const char *install,
                          int terrain, W2cSearchEdition edition);
void w2c_freeBoardGraphics(W2cBoardGraphics *graphics);
/* One byte per pixel, in palette order 0 to 15. */
void w2c_unpackPictureRow(const W2cPicture *picture, unsigned y,
                          uint8_t *pixels);
#endif
