#include "block_hooks.h"

#include <stdlib.h>

#ifdef W2C_COMPARE
static uint8_t *(*alloc_hook)(uint32_t);
static void (*free_hook)(uint8_t *);

void w2c_blockHooks(uint8_t *(*alloc)(uint32_t), void (*release)(uint8_t *))
{
    alloc_hook = alloc;
    free_hook = release;
}
#endif

uint8_t *w2c_blockAlloc(uint32_t size)
{
#ifdef W2C_COMPARE
    if (alloc_hook)
        return alloc_hook(size);
#endif
    return calloc(1, size ? size : 1);
}

void w2c_blockFree(uint8_t *block)
{
#ifdef W2C_COMPARE
    if (free_hook) {
        free_hook(block);
        return;
    }
#endif
    free(block);
}
