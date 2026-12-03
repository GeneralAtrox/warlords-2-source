#ifndef WARLORDS2_DELUXE_PICTURE_H
#define WARLORDS2_DELUXE_PICTURE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Decode the first rows of a local PCX resource, keeping copy_width bytes per
 * scanline. Output uses the palette indices and plane order stored in the file.
 * Return 0 on success, 1 on open failure and 2 for an unreadable picture. */
int16_t w2d_fg_readpcx(FILE *file, uint8_t *output, size_t capacity,
                       uint16_t copy_width, uint16_t rows);
int16_t w2d_fg_loadpcx(const char *path, uint8_t *output, size_t capacity,
                       uint16_t copy_width, uint16_t rows);

#endif
