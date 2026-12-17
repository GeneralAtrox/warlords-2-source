#include "dlane8_ui.h"

void w2d_closeStringFile(int16_t slot, uint8_t *slots)
{
    uint8_t *p;
    if (slot < 0 || slot >= 4) return;
    p = slots + 6 * slot;
    if (p[1] == 1) W2D_CALL(w2d_l8_close)(lane8Word(p + 2));
    else W2D_CALL(w2d_l8_free)(lane8Word(p + 4));
    p[0] = 0;
}

int16_t w2d_openStringFile(uint8_t *name, int16_t mode, uint8_t *slots, uint16_t *size, uint32_t *frame, uint32_t headerAddress)
{
    int16_t i, handle, block;
    uint8_t *p;
    for (i = 0; i < 4; ++i)
        if (!slots[6 * i]) break;
    handle = W2D_CALL(w2d_l8_open)(name, 0x8001);
    if (handle < 0) return -1;
    W2D_CALL(w2d_l8_fileRead)(handle, headerAddress, 2);
    /* A full table falls through with index four but still reports -1. */
    p = slots + 6 * i;
    p[1] = (uint8_t)mode;
    if (mode == 1) lane8Store(p + 2, handle);
    else if (mode == 0) {
        if (*size > 0xc000) block = W2D_CALL(w2d_l8_alloc64)();
        else if (*size > 0x8000) block = W2D_CALL(w2d_l8_alloc48)();
        else if (*size > 0x4000) block = W2D_CALL(w2d_l8_alloc32)();
        else block = W2D_CALL(w2d_l8_alloc16)();
        if (!block) {
            W2D_CALL(w2d_l8_close)(handle);
            return -1;
        }
        lane8Store(p + 4, block);
        W2D_CALL(w2d_l8_lock)(block);
        W2D_CALL(w2d_l8_fileRead)(handle, *frame, *size);
        W2D_CALL(w2d_l8_close)(handle);
    }
    p[0] = 1;
    return i == 4 ? -1 : i;
}

uint32_t w2d_stringFileText(int16_t slot, int16_t group, int16_t number, uint8_t *slots, int16_t *index, uint8_t *lines, uint8_t *frame, uint16_t *groupOffset, uint16_t *count, uint16_t *offset)
{
    uint8_t *p = slots + 6 * slot;
    uint8_t *line;
    *index = (int16_t)((*index + 1) % 4);
    line = lines + *index * 80;
    if (p[1] == 1) {
        int16_t file = lane8Word(p + 2);
        W2D_CALL(w2d_l8_seek)(file, (uint16_t)(group * 2 + 2), 0);
        W2D_CALL(w2d_l8_read)(file, (uint8_t *)groupOffset, 2);
        W2D_CALL(w2d_l8_seek)(file, (uint16_t)(*groupOffset + 2), 0);
        W2D_CALL(w2d_l8_read)(file, (uint8_t *)count, 2);
        if (number == -1) number = W2D_CALL(w2d_l8_random)(1, (int16_t)*count, -1);
        W2D_CALL(w2d_l8_seek)(file, (uint16_t)(*groupOffset + 2 * number + 4), 0);
        W2D_CALL(w2d_l8_read)(file, (uint8_t *)offset, 2);
        W2D_CALL(w2d_l8_seek)(file, (uint32_t)*offset + 2, 0);
        W2D_CALL(w2d_l8_read)(file, line, 80);
    } else {
        W2D_CALL(w2d_l8_lock)(lane8Word(p + 4));
        *groupOffset = (uint16_t)lane8Word(frame + group * 2);
        *count = (uint16_t)lane8Word(frame + *groupOffset);
        if (number == -1) number = W2D_CALL(w2d_l8_random)(1, (int16_t)*count, -1);
        *offset = (uint16_t)lane8Word(frame + *groupOffset + 2 * number + 2);
        strcpy((char *)line, (char *)frame + *offset);
    }
    line[79] = 0;
    return 0x4573dc5cu + (uint32_t)*index * 80u;
}
