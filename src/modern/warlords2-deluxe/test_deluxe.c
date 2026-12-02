#include "deluxe.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

typedef struct {
    const uint8_t *next;
    uint16_t remaining, per_read;
} Reader;

static uint16_t read_piece(void *stream, uint8_t *out, uint16_t capacity)
{
    Reader *reader = (Reader *)stream;
    uint16_t count = reader->remaining;
    if (count > capacity) count = capacity;
    if (count > reader->per_read) count = reader->per_read;
    memcpy(out, reader->next, count);
    reader->next += count;
    reader->remaining -= count;
    return count;
}

typedef struct {
    uint8_t src[6], result[6];
    int reads, fades;
} PaletteTest;

static void read_colors(void *state, uint16_t first, uint16_t count, uint8_t *rgb)
{
    PaletteTest *colors = (PaletteTest *)state;
    if (first == 254 && count == 2) {
        memcpy(rgb, colors->src, sizeof(colors->src));
        ++colors->reads;
    }
}

static void fade_to(void *state, uint16_t first, uint16_t count, const uint8_t *rgb)
{
    PaletteTest *colors = (PaletteTest *)state;
    if (colors->reads == 1 && first == 254 && count == 2) {
        memcpy(colors->result, rgb, sizeof(colors->result));
        ++colors->fades;
    }
}

int main(void)
{
    static const int16_t increments[9][2] = {
        {0,-1}, {1,-1}, {1,0}, {1,1}, {0,1}, {-1,1}, {-1,0}, {-1,-1}, {0,0}
    };
    static const uint8_t bytes[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    static const uint8_t target[] = {31, 15, 0, 63, 32, 0};
    Reader stream = {bytes, sizeof(bytes), 5};
    PaletteTest colors = {{63, 30, 0, 63, 63, 63}, {0}, 0, 0};
    W2DPaletteDriver driver;
    int16_t x = 111, y = 155;
    uint8_t multi[517] = {0};
    driver.context = &colors;
    driver.read_colors = read_colors;
    driver.fade_to = fade_to;
    for (uint16_t key = 0; key < 9; ++key) {
        int16_t a = 90, b = 90;
        CHECK(w2d_lordsCurmv0(&a, &b, key) == 1);
        CHECK(a == 90 + increments[key][0] && b == 90 + increments[key][1]);
        CHECK(w2d_lordsDirection(90, 90, a, b) == (key == 8 ? 255 : key));
    }
    CHECK(!w2d_lordsCurmv0(&x, &y, 3) && x == 111 && y == 155);
    CHECK(!w2d_lordsCurmv0(&x, &y, 9) && x == 111 && y == 155);
    CHECK(!w2d_lordsCurmv0(&x, &y, UINT16_MAX) && x == 111 && y == 155);
    x = 113;
    CHECK(w2d_lordsCurmv0(&x, &y, 8) && x == 113 && y == 155);
    CHECK(w2d_lordsDistance(1, 2, 4, 6) == 5);
    CHECK(w2d_lordsDistance(0, 0, 2, 2) == 2);
    CHECK(w2d_lordsDistance(INT16_MIN, INT16_MAX, INT16_MAX, INT16_MIN) == 1);
    CHECK(w2d_lordsDistance(0, 0, INT16_MIN, INT16_MIN) == -19196);
    CHECK(w2d_xorChecksumWords(bytes, 0, 7, UINT32_C(0x87654321)) ==
          (UINT32_C(0x87654321) ^ UINT32_C(0x04030201)));
    CHECK(w2d_xDataCRC32(bytes, 0, 11) == (UINT32_C(0x04030201) ^ UINT32_C(0x08070605)));
    CHECK(w2d_xDataCRC32(bytes, 1, 8) == (UINT32_C(0x05040302) ^ UINT32_C(0x09080706)));
    multi[0] = 1;
    multi[512] = 16;
    multi[516] = 255;
    CHECK(w2d_xDataCRC32(multi, 0, 517) == 17);
    CHECK(w2d_xHandleCRC32(&stream, read_piece) == (UINT32_C(0x04030201) ^ UINT32_C(0x09080706)));
    CHECK(w2d_xHandleCRC32(&stream, read_piece) == 0);
    w2d_xFadePortionToColor(&driver, 254, 2, 63, 32, 0);
    CHECK(colors.reads == 1 && colors.fades == 1);
    CHECK(memcmp(colors.result, target, sizeof(target)) == 0);
    puts("Warlords II Deluxe checks passed.");
    return 0;
}
