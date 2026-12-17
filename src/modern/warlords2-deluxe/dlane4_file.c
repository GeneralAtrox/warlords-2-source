#include "dlane4_file.h"
#include "dlane4_calls.h"

/* 1f05:02e9 _xFileOpen: open() with permissions 0x180. */
int16_t w2d_xFileOpen(const uint8_t *name, int16_t mode)
{
    return W2D_CALL(w2d_l4_f_open)(name, mode, 0x180);
}

/* 1f05:0300 _xFileClose */
int16_t w2d_xFileClose(int16_t handle)
{
    W2D_CALL(w2d_l4_f_close)(handle);
    return 0;
}

/* 1f05:0310 xFileRead */
int16_t w2d_xFileRead(int16_t handle, uint8_t *buffer, uint16_t count)
{
    return W2D_CALL(w2d_l4_f_read)(handle, buffer, count);
}

/* 1f05:0481 xFileWrite */
int16_t w2d_xFileWrite(int16_t handle, const uint8_t *buffer, uint16_t count)
{
    return W2D_CALL(w2d_l4_f_write)(handle, buffer, count);
}

/* 1f05:0498 xFileSeek: lseek(handle, offset, whence), the position in DX:AX. */
uint32_t w2d_xFileSeek(int16_t handle, uint32_t offset, int16_t whence)
{
    return W2D_CALL(w2d_l4_f_lseek)(handle, offset, whence);
}

/* 1f05:04af xFileLength: filelength(), a long in DX:AX. */
uint32_t w2d_xFileLength(int16_t handle)
{
    return (uint32_t)(int32_t)W2D_CALL(w2d_l4_f_filelength)(handle);
}

/* 1f05:04bd xFileDelete */
int16_t w2d_xFileDelete(const uint8_t *name)
{
    return W2D_CALL(w2d_l4_f_unlink)(name);
}

/* 1f05:04ce xFileRemoveDir */
int16_t w2d_xFileRemoveDir(const uint8_t *name)
{
    return W2D_CALL(w2d_l4_f_rmdir)(name);
}

/* 1f05:04df xFileMakeDir */
int16_t w2d_xFileMakeDir(const uint8_t *name)
{
    return W2D_CALL(w2d_l4_f_mkdir)(name);
}

/* 1f05:02b3 xFileExists: the file opens for reading (text "r" at ds:0x3506). */
int16_t w2d_xFileExists(const uint8_t *name)
{
    const int16_t stream = W2D_CALL(w2d_l4_f_fopen)(name, DL4_DS(0x3506));
    if (stream == 0)
        return 0;
    W2D_CALL(w2d_l4_f_fclose)((uint32_t)(uint16_t)stream);
    return 1;
}

/* 1f05:04f0 xFileFindFirst: the matching name's address (ds:0xa99e in the find block at ds:0xa980), or NULL. */
uint32_t w2d_xFileFindFirst(const uint8_t *pattern, uint8_t *find)
{
    if (W2D_CALL(w2d_l4_f_findfirst)(pattern, find, 0) == 0)
        return DL4_DS(FIND_NAME);
    return 0;
}

/* 1f05:051e xFileFindNext */
uint32_t w2d_xFileFindNext(uint8_t *find)
{
    if (W2D_CALL(w2d_l4_f_findnext)(find) == 0)
        return DL4_DS(FIND_NAME);
    return 0;
}

/* 1f05:0546 xFileBelowPath: the far address of the walker's path, ds:0xa884. */
uint32_t w2d_xFileBelowPath(void)
{
    return DL4_DS(0xa884);
}

/* 1f05:0327 _xFileReadLine: one byte at a time up to a carriage return, which is dropped along with the line
 * feed after it. Returns the length, -1 at the end of the file before any byte. `skip` is the byte for that
 * line feed. */
int16_t w2d_xFileReadLine(int16_t handle, uint8_t *buffer, uint16_t size, uint8_t *skip)
{
    uint16_t length = 0;
    int done = 0;
    while (!done) {
        if (w2d_xFileRead(handle, buffer + length, 1) == 0) {
            buffer[length] = 0;
            if (length == 0)
                length = 0xffff;
            done = 1;
        } else if (buffer[length] == 0x0d) {
            buffer[length] = 0;
            done = 1;
            w2d_xFileRead(handle, skip, 1);
        } else if ((uint16_t)(size - 1) > length) {
            ++length;
        }
    }
    skip[0] = 0;
    return (int16_t)length;
}

/* 1f05:0a33: the unzip code's read callback (Pascal): read *count bytes from the zip file (handle word at
 * ds:0xa873) into the buffer. */
int16_t w2d_xFileZipRead(const uint8_t *count, uint8_t *buffer, const uint8_t *handle)
{
    return w2d_xFileRead(dl4_word(handle, 0), buffer, (uint16_t)dl4_word(count, 0));
}
