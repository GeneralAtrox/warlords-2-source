#include "dlane8_ui.h"

uint32_t w2d_readTextLine(uint8_t *file, int16_t number, int16_t *slot, uint8_t *lines)
{
    int16_t handle, i;
    uint8_t *line;
    *slot = (int16_t)((*slot + 1) % 4);
    handle = W2D_CALL(w2d_l8_open)(file, 0x8001);
    if (handle < 0) return 0;
    line = lines + 80 * *slot;
    for (i = 0; i <= number; ++i) {
        if (!W2D_CALL(w2d_l8_readLine)(handle, line, 80)) {
            W2D_CALL(w2d_l8_close)(handle);
            return 0;
        }
    }
    W2D_CALL(w2d_l8_close)(handle);
    return 0x4573bb6au + 80u * (uint32_t)*slot;
}

uint32_t w2d_sageErrorText(int16_t number, uint8_t *file)
{
    return W2D_CALL(w2d_l8_lineAt)(file, number);
}

uint32_t w2d_resourceTextLine(int16_t id, int16_t number, uint32_t *callback, uint8_t *data, uint8_t *part, uint8_t *file, uint8_t *path, uint32_t base)
{
    int16_t pathId;
    if (!W2D_CALL(w2d_l8_textData)(21, id, data)) return 0;
    pathId = lane8Word(data + 22);
    if (*callback && pathId) {
        strcpy((char *)part, (char *)data + 2);
        strcat((char *)part, ".TEX");
        strcpy((char *)file, (char *)lane8Address(path, base, W2D_CALL(w2d_l8_path)(pathId, part)));
        strcat((char *)file, (char *)data + 2);
    } else strcpy((char *)file, (char *)data + 2);
    strcat((char *)file, ".TEX");
    return W2D_CALL(w2d_l8_lineAt)(file, number);
}
