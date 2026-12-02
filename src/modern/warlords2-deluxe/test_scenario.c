#include "scenario.h"
#include <string.h>

int main(void)
{
    static uint8_t input[12003], expected[12003], descriptor[84];
    for (unsigned i = 0; i < sizeof(input); ++i)
        input[i] = (uint8_t)(i * 23u + 19u);
    memcpy(expected, input, sizeof(input));
    for (int i = 0; i < 100; ++i) {
        uint8_t *row = expected + 0x157d + i * 65;
        for (int b = 44; b < 65; ++b)
            row[b] = b == 47 ? row[21] : 0;
    }
    w2d_resetScenarioCities(input);
    if (memcmp(input, expected, sizeof(input))) return 1;
    FILE *catalog = tmpfile();
    if (!catalog) return 1;
    int ok = fwrite(input, 1, 84 * 2 + 11, catalog) == 84 * 2 + 11 &&
             w2d_readScenarioDescriptor(catalog, 1, descriptor) &&
             !memcmp(descriptor, input + 84, 84) &&
             !w2d_readScenarioDescriptor(catalog, 2, descriptor) &&
             !w2d_readScenarioDescriptor(catalog, -1, descriptor);
    fclose(catalog);
    return ok ? 0 : 1;
}
