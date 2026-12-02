#ifndef WARLORDS2_DELUXE_H
#define WARLORDS2_DELUXE_H

#include <stdint.h>

int16_t w2d_lordsDistance(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
int16_t w2d_lordsDirection(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
/* DOS keys 0..7 are clockwise directions from north. Key 8 stays in place.
 * The native interface returns failure for larger keys and preserves both coordinates. */
uint8_t w2d_lordsCurmv0(int16_t *x, int16_t *y, uint16_t key);

/* A DOS far pointer is represented by a segment base and a 16-bit offset.
 * The backing allocation must contain every four-byte word the game reads. */
uint32_t w2d_xorChecksumWords(const uint8_t *segment, uint16_t offset,
                              uint16_t count, uint32_t accumulator);
/* length is the nonnegative DOS byte count. Block stepping wraps the offset
 * within this segment after 64 KiB, as it does in the original game. */
uint32_t w2d_xDataCRC32(const uint8_t *segment, uint16_t offset, int32_t length);
/* A successful DOS read returns 0..capacity bytes, with zero indicating EOF. */
typedef uint16_t (*W2DRead)(void *stream, uint8_t *bytes, uint16_t capacity);
uint32_t w2d_xHandleCRC32(void *stream, W2DRead read);

typedef struct {
    void *context;
    int16_t (*open)(void *, const char *, uint16_t);
    uint16_t (*read)(void *, int16_t, uint8_t *, uint16_t);
    void (*close)(void *, int16_t);
} W2DFileDriver;
uint32_t w2d_xFileCRC32(const W2DFileDriver *driver, const char *filename);

/* The host supplies the current VGA colors and the fade transition driver.
 * Each span has count consecutive RGB triples. first + count must be <= 256. */
typedef struct W2DPaletteDriver {
    void *context;
    void (*read_colors)(void *context, uint16_t first, uint16_t count, uint8_t *rgb);
    void (*fade_to)(void *context, uint16_t first, uint16_t count, const uint8_t *rgb);
} W2DPaletteDriver;

void w2d_xFadePortionToColor(const W2DPaletteDriver *palette, uint16_t first,
                             uint16_t count, int16_t red, int16_t green, int16_t blue);
void w2d_clearPaletteAttributes(uint8_t attributes[256]);
void w2d_xFadeToBlack(const W2DPaletteDriver *palette, uint8_t attributes[256]);
void w2d_xFadeToColor(const W2DPaletteDriver *palette, uint8_t attributes[256],
                      int16_t red, int16_t green, int16_t blue);
void w2d_xFadePortionToBlack(const W2DPaletteDriver *palette, uint8_t attributes[256],
                             uint16_t first, uint16_t count);

#endif
