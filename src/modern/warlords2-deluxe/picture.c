#include "picture.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Fastgraph reads a complete packet even if it crosses a row boundary. */
static int read_rows(FILE *file, uint8_t *output, unsigned row_bytes,
                     unsigned copy_width, uint16_t rows)
{
    uint8_t *row = malloc(row_bytes + 63u);
    if (!row) return 0;
    unsigned used = 0;
    for (unsigned y = 0; y < rows; ++y) {
        while (used < row_bytes) {
            int value = fgetc(file);
            if (value == EOF) goto incomplete;
            unsigned count = 1;
            if (value >= 0xc0) {
                count = (unsigned)value & 0x3f;
                value = fgetc(file);
                if (value == EOF) goto incomplete;
            }
            memset(row + used, value, count);
            used += count;
        }
        if (copy_width) {
            memcpy(output, row, copy_width);
            output += copy_width;
        }
        used -= row_bytes;
        /* The DOS copy helper leaves SI directly after the copied prefix.
         * When a caller clips a row, surplus bytes begin there as well. */
        memmove(row, row + copy_width, used);
    }
    free(row);
    return 1;

incomplete:
    free(row);
    return 0;
}

int16_t w2d_fg_readpcx(FILE *file, uint8_t *output, size_t capacity,
                       uint16_t copy_width, uint16_t rows)
{
    uint8_t header[128];
    if (!file) return 1;
    int16_t result = 2;
    if (fread(header, 1, sizeof header, file) == sizeof header && header[0] == 10) {
        uint16_t stride = (uint16_t)(header[66] | (uint16_t)header[67] << 8);
        uint32_t row_bytes = (uint32_t)stride * header[65];
        if (rows && row_bytes && row_bytes <= 32767 && copy_width <= row_bytes &&
            (!copy_width || (output && rows <= capacity / copy_width)) &&
            read_rows(file, output, (unsigned)row_bytes, copy_width, rows))
            result = 0;
    }
    return result;
}

int16_t w2d_fg_loadpcx(const char *path, uint8_t *output, size_t capacity,
                       uint16_t copy_width, uint16_t rows)
{
    FILE *file = fopen(path, "rb");
    if (!file) return 1;
    int16_t result = w2d_fg_readpcx(file, output, capacity, copy_width, rows);
    fclose(file);
    return result;
}
