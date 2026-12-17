#include "dlane8_ui.h"

void w2d_setResourceVariant(int16_t variant, int16_t *slot)
{
    *slot = variant;
}

void w2d_setResourceName(uint8_t *name, uint8_t *slot)
{
    strcpy((char *)slot, (char *)name);
}

int16_t w2d_updateResource(int16_t kind, int16_t id, uint8_t *data, uint8_t *dest, int32_t *size)
{
    int16_t found = W2D_CALL(w2d_l8_findResource)(kind, id, 0);
    int32_t i;
    if (found) {
        for (i = 0; i < *size; ++i) dest[i] = data[i];
    }
    return found;
}
