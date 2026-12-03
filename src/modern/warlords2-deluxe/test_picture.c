#include "picture.h"
#include "palette_cycle.h"
#include <stdio.h>
#include <string.h>

static int check_palette_cycles(void)
{
    W2DDisplayPalette palette = {0};
    W2DPaletteCycles cycles = {0};
    const int16_t rows[3][3] = {{146, 3, 1}, {-1}, {-1}};
    const uint8_t sequence[] = {2, 4, 6, 8, 10, 12};
    for (int i = 0; i < 256; ++i) palette.colors[i][0] = (uint8_t)(i & 63);
    for (int i = 0; i < 3; ++i) cycles.map_first[i] = -1;
    w2d_startMapColorCycles(&cycles, rows);
    w2d_xAddSingleColorCycle(&cycles, 255, 2, 2, sequence);
    if (w2d_xUpdateColorCycle(&cycles, &palette, 1) ||
        !w2d_xUpdateColorCycle(&cycles, &palette, 2) || palette.colors[146][0] != 19 ||
        !w2d_xUpdateColorCycle(&cycles, &palette, 4) || palette.colors[137][0] != 15 ||
        palette.colors[138][0] != 9 || palette.colors[146][0] != 20 ||
        memcmp(palette.colors[255], sequence, 3)) return 0;
    w2d_stopMapColorCycles(&cycles);
    if (!w2d_xUpdateColorCycle(&cycles, &palette, 0) ||
        memcmp(palette.colors[255], sequence + 3, 3) || palette.colors[137][0] != 15) return 0;
    w2d_xStopAllColorCycle(&cycles);
    return !w2d_xUpdateColorCycle(&cycles, &palette, 10);
}

int main(void)
{
    if (!check_palette_cycles()) return 1;
    const char *path = "W2DTEST.PCX";
    uint8_t header[128] = {10, 5, 1, 8};
    uint8_t packets[] = {1, 2, 3, 4, 5, 6, 0xca, 9, 11, 12, 13, 14, 15, 16, 17, 18};
    const uint8_t expected[] = {85, 1, 2, 3, 4, 5, 6, 11, 12, 13, 85};
    uint8_t output[sizeof expected];
    header[65] = 1;
    header[66] = 8;
    memset(output, 85, sizeof output);
    FILE *file = fopen(path, "wb");
    if (!file) return 1;
    int written = fwrite(header, 1, sizeof header, file) == sizeof header &&
                  fwrite(packets, 1, sizeof packets, file) == sizeof packets;
    int closed = fclose(file) == 0;
    int passed = written && closed &&
                 w2d_fg_loadpcx(path, output + 1, 8, 3, 3) == 2 &&
                 w2d_fg_loadpcx(path, NULL, 0, 0, 3) == 0 &&
                 w2d_fg_loadpcx(path, output + 1, 9, 3, 3) == 0 &&
                 memcmp(output, expected, sizeof expected) == 0;
    if (remove(path) || !passed) return 1;
    return w2d_fg_loadpcx(path, output, sizeof output, 3, 3) == 1 ? 0 : 1;
}
