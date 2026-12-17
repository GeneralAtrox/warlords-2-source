#include "dlane11a.h"
#include <string.h>

/* The live readers copy each read into their own stack buffer. The adapter reads through a staging
 * block that stands for the DOS stack buffer, then hands the bytes on. */
typedef struct { int16_t handle; uint8_t *stage; } HandleStream;

static uint16_t read_handle(void *stream, uint8_t *bytes, uint16_t capacity)
{
    HandleStream *file = stream;
    uint16_t got = (uint16_t)W2D_CALL(w2d_l11_aFileRead)(file->handle, file->stage, capacity);
    memcpy(bytes, file->stage, got);
    return got;
}

uint32_t w2d_xHandleCRC32Blocks(int16_t handle, uint8_t *stage)
{
    HandleStream file = { handle, stage };
    return w2d_xHandleCRC32(&file, read_handle);
}

static int16_t driver_open(void *context, const char *name, uint16_t mode)
{
    (void)context;
    return W2D_CALL(w2d_l11_aFileOpen)((uint8_t *)name, mode);
}

static uint16_t driver_read(void *context, int16_t handle, uint8_t *bytes, uint16_t capacity)
{
    HandleStream file = { handle, context };
    return read_handle(&file, bytes, capacity);
}

static void driver_close(void *context, int16_t handle)
{
    (void)context;
    W2D_CALL(w2d_l11_aFileClose)(handle);
}

uint32_t w2d_xFileCRC32Blocks(const uint8_t *name, uint8_t *stage)
{
    W2DFileDriver driver = { stage, driver_open, driver_read, driver_close };
    return w2d_xFileCRC32(&driver, (const char *)name);
}
