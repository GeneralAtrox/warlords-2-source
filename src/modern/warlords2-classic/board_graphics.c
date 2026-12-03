#include "board_graphics.h"
#include <stdlib.h>
#include <string.h>

int w2c_makePictureMask(W2cPictureMask *mask, const W2cPicture *picture,
                        unsigned transparent_color) {
  size_t bytes = (size_t)picture->stride * picture->height;
  uint8_t *bits = malloc(bytes);
  if (!bits)
    return 0;
  for (size_t i = 0; i < bytes; ++i) {
    unsigned same = 255;
    for (unsigned plane = 0; plane < 4; ++plane) {
      unsigned channel = picture->planes[plane][i];
      same &= (transparent_color & (1u << plane)) ? channel : ~channel;
    }
    bits[i] = (uint8_t)same;
  }
  free(mask->bits);
  mask->bits = bits;
  mask->stride = picture->stride;
  mask->height = picture->height;
  return 1;
}

void w2c_blendMaskedPlane(const uint8_t *source, uint16_t source_stride,
                          uint8_t *destination, uint16_t destination_stride,
                          const uint8_t *mask, uint16_t mask_stride,
                          unsigned words, unsigned rows) {
  for (unsigned y = 0; y < rows; ++y) {
    size_t src = (size_t)y * source_stride,
           dst = (size_t)y * destination_stride, m = (size_t)y * mask_stride;
    for (unsigned x = 0; x < words; ++x) {
      uint16_t foreground, background, transparent;
      memcpy(&foreground, source + src + 2 * x, 2);
      memcpy(&background, destination + dst + 2 * x, 2);
      memcpy(&transparent, mask + m + 2 * x, 2);
      uint16_t result =
          (background & transparent) | (foreground & ~transparent);
      memcpy(destination + dst + 2 * x, &result, 2);
    }
  }
}

void w2c_paintArmyStack(const W2cMapPainter *p, W2cSearchEdition edition,
                        int side_symbols,
                        void (*line)(void *, int, int, int, int), int side,
                        int type, int count, int column, int row) {
  static const int flag_y[] = {29, 38, 47, 56};
  if (side == 15)
    side = 8;
  if (side < 0 || side > 8 || count < 1)
    return;
  int sx = (type % 16) * 32, sy = (type / 16) * 30, x = column * 40,
      y = row * 40;
  int mask = W2C_PIC_ARMY_MASK0 + (edition == W2C_CLASSIC_111 ? side : 0);
  int pic = W2C_PIC_ARMY0 + side;
  p->prepare(p->context, 16 + side);
  p->overlay(p->context, pic, sx, sy, 32, 29, x + 8, y + 7, mask, sx, sy);
  line(p->context, x + 2, y, 40, 14);
  line(p->context, x + 3, y, 40, 13);
  line(p->context, x + 4, y, 40, 14);
  if (count > 4) {
    p->overlay(p->context, pic, 464, 29, 48, 8, x, y + 8, mask, 464, 29);
    count -= 4;
  }
  if (count > 4)
    count = 4;
  sy = flag_y[count - 1];
  p->overlay(p->context, pic, 464, sy, 48, 8, x, y, mask, 464, sy);
  if (side_symbols && side < 8) {
    p->prepare(p->context, 9);
    sx = 112 + (side / 4) * 16;
    sy = 94 + (side % 4) * 14;
    p->overlay(p->context, W2C_PIC_TRANSPORT, sx, sy, 16, 14, x, y,
               W2C_PIC_TRANSPORT_MASK, sx, sy);
  }
}

static void vertical_line(void *context, int x, int y, int height, int color) {
  W2cPicture *view = &((W2cBoardGraphics *)context)->viewport;
  uint8_t bit = (uint8_t)(128u >> (x & 7));
  for (unsigned plane = 0; plane < 4; ++plane) {
    uint8_t fill = (color & (1 << plane)) ? bit : 0;
    for (int j = 0; j < height; ++j) {
      size_t index = (size_t)(y + j) * view->stride + x / 8;
      view->planes[plane][index] =
          (uint8_t)((view->planes[plane][index] & ~bit) | fill);
    }
  }
}

static void prepare(void *context, int resource) {
  /* The original pages these resources in. The native board holds the same
   * assets for the duration of play. */
  (void)context;
  (void)resource;
}

static void copy_tile(void *context, int id, int sx, int sy, int x, int y) {
  W2cBoardGraphics *g = context;
  w2c_copyMapTile(g->edition, &g->pictures[id], sx, sy, &g->viewport, x, y);
}

static void overlay(void *context, int id, int sx, int sy, int width,
                    int height, int x, int y, int mask_id, int mx, int my) {
  W2cBoardGraphics *g = context;
  if ((unsigned)id >= sizeof(g->pictures) / sizeof(g->pictures[0]) ||
      (unsigned)mask_id >= sizeof(g->masks) / sizeof(g->masks[0]))
    return;
  W2cPicture *src = &g->pictures[id], *dst = &g->viewport;
  W2cPictureMask *mask = &g->masks[mask_id];
  int n = width / 16 * 2;
  /* The original may write the byte of padding at the right of the 360px
   * board. Include its word-aligned pitch in the range check. */
  if (!src->planes[0] || !mask->bits || sx < 0 || sy < 0 || mx < 0 || my < 0 ||
      x < 0 || y < 0 || sx / 8 + n > src->stride || mx / 8 + n > mask->stride ||
      x / 8 + n > dst->stride || sy + height > src->height ||
      my + height > mask->height || y + height > dst->height)
    return;
  const uint8_t *mask_row = mask->bits + (size_t)my * mask->stride + mx / 8;
  for (int i = 0; i < 4; ++i) {
    w2c_blendMaskedPlane(
        src->planes[i] + (size_t)sy * src->stride + sx / 8, src->stride,
        dst->planes[i] + (size_t)y * dst->stride + x / 8, dst->stride, mask_row,
        mask->stride, (unsigned)n / 2, (unsigned)height);
  }
}

static void draw_army(void *context, int side, int type, int count, int column,
                      int row) {
  W2cBoardGraphics *g = context;
  W2cMapPainter painter = w2c_boardPainter(g);
  w2c_paintArmyStack(&painter, g->edition, g->side_symbols, vertical_line, side,
                     type, count, column, row);
}

static void fog(void *context, int x, int y, int mx, int my) {
  overlay(context, W2C_PIC_COVER, 0, 0, 48, 40, x, y, W2C_PIC_FOG_MASK, mx, my);
}

static void scroll(void *context, int sx, int sy, int width, int height, int x,
                   int y) {
  W2cPicture *view = &((W2cBoardGraphics *)context)->viewport;
  for (unsigned plane = 0; plane < 4; ++plane) {
    for (int j = 0; j < height; ++j) {
      uint8_t *data = view->planes[plane];
      memmove(data + (size_t)(y + j) * view->stride + x / 8,
              data + (size_t)(sy + j) * view->stride + sx / 8, width / 8);
    }
  }
}

W2cMapPainter w2c_boardPainter(W2cBoardGraphics *graphics) {
  W2cMapPainter painter;
  painter.context = graphics;
  painter.prepare = prepare;
  painter.copy_tile = copy_tile;
  painter.overlay = overlay;
  painter.army = draw_army;
  painter.fog = fog;
  painter.scroll = scroll;
  return painter;
}

void w2c_freeBoardGraphics(W2cBoardGraphics *g) {
  for (unsigned i = 0; i < sizeof(g->pictures) / sizeof(g->pictures[0]); ++i)
    w2c_releasePicture(&g->pictures[i]);
  for (unsigned i = 0; i < sizeof(g->masks) / sizeof(g->masks[0]); ++i)
    free(g->masks[i].bits);
  w2c_releasePicture(&g->viewport);
  memset(g, 0, sizeof(*g));
}

static int load_picture(W2cPicture *picture, const char *directory,
                        const char *filename) {
  char path[512];
  int length = snprintf(path, sizeof(path), "%s/%s", directory, filename);
  return length >= 0 && (size_t)length < sizeof(path) &&
         w2c_loadPackedPicture(picture, path);
}

int w2c_loadBoardGraphics(W2cBoardGraphics *graphics, const char *install,
                          int terrain, W2cSearchEdition edition) {
  static const struct {
    const char *file;
    int pic, mask, color;
  } sheets[] = {{"SCENERY0.PCK", W2C_PIC_SCENERY0, -1, 0},
                {"SCENERY1.PCK", W2C_PIC_SCENERY1, -1, 0},
                {"ROAD.PCK", W2C_PIC_ROAD, W2C_PIC_ROAD_MASK, 1},
                {"ATRANS2.PCK", W2C_PIC_TRANSPORT, W2C_PIC_TRANSPORT_MASK, 1},
                {"ASHADOW.PCK", W2C_PIC_MARKERS, W2C_PIC_MARKER_MASK, 15}};
  W2cBoardGraphics fresh = {0};
  W2cPicture hidden = {0};
  char directory[512];
  int length =
      snprintf(directory, sizeof(directory), "%s/TERRAIN%d", install, terrain);
  if (length < 0 || (size_t)length >= sizeof(directory))
    return 0;
  fresh.edition = edition;
  if (!w2c_loadMapPalette(&fresh.palette, install, terrain) ||
      !w2c_createPicture(&fresh.viewport, 360, 360) ||
      !w2c_createPicture(&fresh.pictures[W2C_PIC_COVER], 48, 40) ||
      !load_picture(&hidden, install, "PICS/HIDDEN.PCK") ||
      !w2c_makePictureMask(&fresh.masks[W2C_PIC_FOG_MASK], &hidden, 1))
    goto failed;
  w2c_releasePicture(&hidden);
  for (unsigned i = 0; i < sizeof(sheets) / sizeof(sheets[0]); ++i) {
    W2cPicture *image = &fresh.pictures[sheets[i].pic];
    if (!load_picture(image, directory, sheets[i].file))
      goto failed;
    if (sheets[i].mask >= 0 &&
        !w2c_makePictureMask(&fresh.masks[sheets[i].mask], image,
                             sheets[i].color))
      goto failed;
  }
  for (int side = 0; side < 9; ++side) {
    char name[] = "A0.PCK";
    name[1] = (char)('0' + side);
    W2cPicture *image = &fresh.pictures[W2C_PIC_ARMY0 + side];
    if (!load_picture(image, directory, name))
      goto failed;
    /* Classic 1.02 and 1.02a load all nine sheets into one shared mask
     * in side order. A8 supplies its final contents. */
    if (edition == W2C_CLASSIC_111 || side == 8) {
      int index = W2C_PIC_ARMY_MASK0 + (edition == W2C_CLASSIC_111 ? side : 0);
      if (!w2c_makePictureMask(&fresh.masks[index], image, side == 4 ? 11 : 10))
        goto failed;
    }
  }
  w2c_freeBoardGraphics(graphics);
  *graphics = fresh;
  return 1;
failed:
  w2c_releasePicture(&hidden);
  w2c_freeBoardGraphics(&fresh);
  return 0;
}

void w2c_unpackPictureRow(const W2cPicture *picture, unsigned y,
                          uint8_t *pixels) {
  size_t row = (size_t)y * picture->stride;
  for (unsigned x = 0; x < picture->width; ++x) {
    unsigned bit = 7 - (x & 7), color = 0;
    for (unsigned p = 0; p < 4; ++p)
      color |= ((picture->planes[p][row + x / 8] >> bit) & 1u) << p;
    pixels[x] = (uint8_t)color;
  }
}
