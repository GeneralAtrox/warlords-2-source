#include "map_picture.h"

#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d failed: %s\n", __LINE__, #expr); return 1; } } while (0)

/* Optional fixture mode prints the decoded plane digests for the DOS and
 * Windows builds. Each argument names a locally installed game picture. */
static int print_digests(int count, char **paths)
{
    W2cPicture picture = {0};
    for (int i = 0; i < count; ++i) {
        if (!w2c_loadPackedPicture(&picture, paths[i])) {
            w2c_releasePicture(&picture);
            return 1;
        }
        printf("%u %u", picture.width, picture.height);
        for (int plane = 0; plane < 4; ++plane) {
            uint32_t hash = 2166136261UL;
            size_t size = (size_t)picture.stride * picture.height;
            for (size_t j = 0; j < size; ++j)
                hash = (hash ^ picture.planes[plane][j]) * 16777619UL;
            printf(" %08lx", (unsigned long)hash);
        }
        putchar('\n');
    }
    w2c_releasePicture(&picture);
    return 0;
}

typedef struct {
    int count, valid;
} ColorCheck;

static void check_color(void *context, int index, uint8_t r, uint8_t g, uint8_t b)
{
    ColorCheck *check = context;
    const uint8_t levels[16] = {0, 4, 8, 11, 15, 19, 23, 27, 31, 34, 38, 42, 46, 50, 54, 57};
    int slot = 15 - check->count++;
    if (slot < 0 || index != (slot >= 8 ? 48 + slot : slot == 6 ? 20 : slot) ||
        r != levels[slot] || g != 63 || b != 0) check->valid = 0;
}

int main(int argc, char **argv)
{
    if (argc > 1) return print_digests(argc - 1, argv + 1);
    W2cPicture picture = {0}, sheet = {0};
    CHECK(w2c_createPicture(&picture, 48, 41));
    unsigned char *original = picture.planes[0];
    CHECK(!w2c_createPicture(&picture, 640, 1000) && original == picture.planes[0]);
    const char *path = "MAPPIC.TMP";
    CHECK(fopen(path, "rb") == NULL && fopen("STANDARD.PAL", "rb") == NULL);
    FILE *file = fopen(path, "wb");
    CHECK(file);
    const unsigned char header[] = {1, 0, 48, 0, 40, 0};
    CHECK(fwrite(header, 1, sizeof(header), file) == sizeof(header));
    for (int plane = 0; plane < 4; ++plane) {
        /* Two literal bytes, followed by 238 bytes repeating those two. */
        unsigned char encoded[] = {1, 0, 0, 255, 254, 237};
        encoded[1] = (uint8_t)(3 + plane);
        encoded[2] = (uint8_t)(7 + plane);
        CHECK(fwrite(encoded, 1, sizeof(encoded), file) == sizeof(encoded));
    }
    CHECK(fclose(file) == 0);
    CHECK(w2c_loadPackedPicture(&sheet, path));
    CHECK(sheet.width == 48 && sheet.height == 40 && sheet.stride == 6);
    for (int p = 0; p < 4; ++p)
        for (int j = 0; j < 240; ++j) CHECK(sheet.planes[p][j] == p + (j % 2 ? 7 : 3));

    w2c_copyMapTile(W2C_CLASSIC_102, &sheet, 0, 0, &picture, 8, 1);
    for (int p = 0; p < 4; ++p) {
        CHECK(!memcmp(picture.planes[p], "\0\0\0\0\0\0", 6));
        for (int y = 1; y < 41; ++y) {
            CHECK(picture.planes[p][y * 6] == 0);
            CHECK(!memcmp(picture.planes[p] + y * 6 + 1, sheet.planes[p], 5));
        }
    }
    for (int version = 0; version < 3; ++version) {
        for (int i = 0; i < 6; ++i) picture.planes[0][i] = (uint8_t)i;
        w2c_copyMapTile((W2cSearchEdition)version, &picture, 0, 0, &picture, 8, 0);
        const uint8_t old_row[] = {0, 0, 1, 2, 3, 3}, later_row[] = {0, 0, 1, 1, 3, 3};
        CHECK(!memcmp(picture.planes[0], version == W2C_CLASSIC_102 ? old_row : later_row, 6));
    }
    /* A truncated token or a back-reference before the start must leave the
     * previously loaded picture available to the caller. */
    original = sheet.planes[0];
    for (int malformed = 0; malformed < 2; ++malformed) {
        file = fopen(path, "wb");
        CHECK(file && fwrite(header, 1, sizeof(header), file) == sizeof(header));
        CHECK(fputc(255, file) != EOF);
        if (malformed) CHECK(fputc(254, file) != EOF && fputc(2, file) != EOF);
        CHECK(fclose(file) == 0);
        CHECK(!w2c_loadPackedPicture(&sheet, path) && sheet.planes[0] == original && original[0] == 3);
    }
    CHECK(remove(path) == 0);
    file = fopen("STANDARD.PAL", "wb");
    CHECK(file);
    for (int i = 0; i < 16; ++i)
        CHECK(fprintf(file, "%02d 99 00\r\n", 6 * i) == 10);
    CHECK(fclose(file) == 0);
    ColorCheck colors = {0, 1};
    CHECK(w2c_setGamePalette(".", 0, 0, check_color, &colors));
    CHECK(colors.valid && colors.count == 16);
    CHECK(remove("STANDARD.PAL") == 0);
    w2c_releasePicture(&sheet);
    w2c_releasePicture(&picture);
    return 0;
}
