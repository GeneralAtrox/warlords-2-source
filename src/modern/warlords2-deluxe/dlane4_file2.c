#include "dlane4_file.h"
#include "dlane4_calls.h"

/* The 0x100-byte heap buffer the copy routines allocate: the traced allocator answers a small number, 0 for no
 * memory; the C keeps the bytes in the `heap` block, at that number. */
#define COPY_CHUNK 0x100
/* open() modes as words: 0x8001 (read, binary) and 0x8302 (write, create, truncate, binary). */
enum { READ_BINARY = -32767, WRITE_BINARY = -31998 };

/* Copy `length` bytes from one handle to the other, 0x100 at a time (the shared loop of 1f05:080a, 08de, 097f). */
static void copyBytes(int16_t from, int16_t to, int32_t length, uint8_t *buffer)
{
    while (length > COPY_CHUNK) {
        w2d_xFileRead(from, buffer, COPY_CHUNK);
        w2d_xFileWrite(to, buffer, COPY_CHUNK);
        length -= COPY_CHUNK;
    }
    w2d_xFileRead(from, buffer, (uint16_t)length);
    w2d_xFileWrite(to, buffer, (uint16_t)length);
}

/* 1f05:080a _xFileCopy: open both files (read-only binary, create-truncate binary), copy through a heap buffer. */
void w2d_xFileCopy(const uint8_t *from, const uint8_t *to, uint8_t *heap)
{
    const int16_t in = w2d_xFileOpen(from, READ_BINARY);
    if (in < 0)
        return;
    const int16_t out = w2d_xFileOpen(to, WRITE_BINARY);
    if (out < 0) {
        w2d_xFileClose(in);
        return;
    }
    const int16_t block = W2D_CALL(w2d_l4_f_alloc)(0x100);
    if (block == 0) {
        w2d_xFileClose(out);
        w2d_xFileClose(in);
        return;
    }
    copyBytes(in, out, (int32_t)w2d_xFileLength(in), heap + block);
    w2d_xFileClose(in);
    w2d_xFileClose(out);
    W2D_CALL(w2d_l4_f_free)((uint32_t)(uint16_t)block);
}

/* 1f05:08de _xFileHandle2File: write `length` bytes read from an open handle to a new file. */
void w2d_xFileHandle2File(int16_t handle, const uint8_t *name, int32_t length, uint8_t *heap)
{
    const int16_t out = w2d_xFileOpen(name, WRITE_BINARY);
    if (out < 0)
        return;
    const int16_t block = W2D_CALL(w2d_l4_f_alloc)(0x100);
    if (block == 0) {
        w2d_xFileClose(out);
        return;
    }
    copyBytes(handle, out, length, heap + block);
    w2d_xFileClose(out);
    W2D_CALL(w2d_l4_f_free)((uint32_t)(uint16_t)block);
}

/* 1f05:097f _xFileFile2Handle: write a whole file to an open handle. */
void w2d_xFileFile2Handle(const uint8_t *name, int16_t handle, uint8_t *heap)
{
    const int16_t in = w2d_xFileOpen(name, READ_BINARY);
    if (in < 0)
        return;
    const int16_t block = W2D_CALL(w2d_l4_f_alloc)(0x100);
    if (block == 0) {
        w2d_xFileClose(in);
        return;
    }
    copyBytes(in, handle, (int32_t)w2d_xFileLength(in), heap + block);
    w2d_xFileClose(in);
    W2D_CALL(w2d_l4_f_free)((uint32_t)(uint16_t)block);
}

#define KEY_BYTES 0x14
#define LINE_BYTES 0x100

/* 1f05:03a2: find the line "KEY=value" in a text file (case-insensitive; blank lines and lines starting "//" are
 * skipped), copy the value text to `text` and read it as a number into `number`. 1 when found. `work` holds the
 * original's locals: the "KEY=" text, the line, and the line feed byte of the line reader. */
int16_t w2d_xFileGetKey(const uint8_t *file, const uint8_t *key, uint8_t *text, uint8_t *number, uint8_t *work)
{
    uint8_t *keyText = work;
    uint8_t *line = work + KEY_BYTES;
    int16_t found = 0;
    int16_t length;
    f_cat2(keyText, key, (const uint8_t *)"=");
    const int16_t handle = w2d_xFileOpen(file, READ_BINARY);
    if (handle < 0) {
        f_clear(work, KEY_BYTES + LINE_BYTES + 1);
        return 0;
    }
    while (!found) {
        length = w2d_xFileReadLine(handle, line, 0xfe, line + LINE_BYTES);
        if (length < 0)
            break;
        if (line[0] == 0 || (line[0] == '/' && line[1] == '/'))
            continue;
        if (!f_sameNoCase(line, keyText, f_strlen(keyText)))
            continue;
        found = 1;
        f_strcpy(text, line + f_strlen(keyText));
        W2D_CALL(w2d_l4_f_sscanf)(text, DL4_DS(0x350c), number);
    }
    w2d_xFileClose(handle);
    f_clear(work, KEY_BYTES + LINE_BYTES + 1);
    return found;
}
