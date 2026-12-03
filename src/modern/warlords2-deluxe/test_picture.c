#include "picture.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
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
