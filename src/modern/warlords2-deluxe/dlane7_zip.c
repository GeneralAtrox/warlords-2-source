#include "dlane7.h"
#include "dlane4_calls.h"
#include "dlane4_file.h"

/* Deluxe 2.2.4 segment 1f05 after Lane 4's file routines: the SAGE zip archive (names from the Deluxe tools'
 * symbol tables, where the same routines sit 7 bytes higher: _xInitZip 0AB3 ... _xUnzipFile2Mem 0E60).
 * zip is ds:0x34fe, 8 bytes: the 0x89b8-byte implode/explode work area (far) and the prefix text (far).
 * state is ds:0xa86a, 11 bytes: */
enum {
    ZS_EMS_HANDLE = 0, /* word: the EMS handle when the work area is EMS */
    ZS_EMS = 2,        /* byte: the work area is the EMS page frame */
    ZS_DEST = 3,       /* far: where _xUnzipFile2Mem's output goes next (ds:0xa86d) */
    ZS_OUT = 7,        /* word: the handle implode/explode output goes to (ds:0xa871) */
    ZS_IN = 9          /* word: the handle their input comes from (ds:0xa873) */
};
enum { ZZ_WORK = 0, ZZ_PREFIX = 4 };

/* The far addresses of the PKWARE callbacks in segment 1f05 (0f05h at run time): Lane 4's xFileZipRead
 * (0a33) and the two writers below. */
#define ZIP_READ_CB 0x0f050a33u
#define ZIP_WRITE_FILE_CB 0x0f050a55u
#define ZIP_WRITE_MEM_CB 0x0f050a77u

/* Open modes 0x8001 (read, binary) and 0x8302 (write, create, truncate, binary) as signed words. */
#define ZIP_OPEN_READ ((int16_t)-0x7fff)
#define ZIP_OPEN_WRITE ((int16_t)-0x7cfe)

static const uint8_t zip_tmp[8] = "ZIP.TMP";

/* sprintf(path, "%s%s", prefix, name) when there is a prefix, else strcpy(path, name). */
static void zip_path(uint8_t *path, const uint8_t *prefix, const uint8_t *name)
{
    path[0] = 0;
    if (prefix[0] != 0)
        strcpy((char *)path, (const char *)prefix);
    strcat((char *)path, (const char *)name);
}

/* Borland stricmp (1000:5701): 0 when equal ignoring the case of a..z. */
static int16_t zip_stricmp(const uint8_t *a, const uint8_t *b)
{
    for (;; a++, b++) {
        const uint8_t x = (uint8_t)(*a >= 'a' && *a <= 'z' ? *a - 0x20 : *a);
        const uint8_t y = (uint8_t)(*b >= 'a' && *b <= 'z' ? *b - 0x20 : *b);
        if (x != y)
            return (int16_t)(x - y);
        if (x == 0)
            return 0;
    }
}

/* 1f05:0a55 (Pascal callback, no symbol): implode's writer, to the output handle. Not checkable (retf 8). */
int16_t w2d_xFileZipWrite(const uint8_t *count, const uint8_t *buffer, const uint8_t *handle)
{
    return w2d_xFileWrite((int16_t)dl7_rd16(handle), buffer, dl7_rd16(count));
}

/* 1f05:0a77 (Pascal callback, no symbol): explode's writer to memory; the far destination's offset advances.
 * Not checkable (retf 8). */
uint16_t w2d_xFileZipWriteMem(const uint8_t *count, const uint8_t *buffer, uint8_t **dest)
{
    const uint16_t n = dl7_rd16(count);
    memcpy(*dest, buffer, n);
    *dest += n;
    return n;
}

/* 1f05:0aac _xInitZip: the 64-byte prefix (empty) and the work area, from the far heap or else EMS (the page
 * frame at ds:0xdc58). 0, or 0xe when memory runs out. heap is the far heap the traced allocator hands out. */
int16_t w2d_xInitZip(uint8_t *zip, uint8_t *state, const uint8_t *frame, uint8_t *heap)
{
    const int16_t prefix = W2D_CALL(w2d_l4_f_alloc)(0x40);
    dl7_wr32(zip + ZZ_PREFIX, (uint32_t)(int32_t)prefix);
    if (prefix == 0)
        return 0xe;
    heap[(uint16_t)prefix] = 0;
    state[ZS_EMS] = 0;
    dl7_wr32(zip + ZZ_WORK, W2D_CALL(w2d_l4_s_farmalloc)(0x89b8));
    if (dl7_rd32(zip + ZZ_WORK) == 0) {
        dl7_wr16(state + ZS_EMS_HANDLE, (uint16_t)W2D_CALL(w2d_l7_emsAlloc)());
        if (dl7_rd16(state + ZS_EMS_HANDLE) == 0) {
            W2D_CALL(w2d_l4_f_free)(dl7_rd32(zip + ZZ_PREFIX));
            return 0xe;
        }
        dl7_wr32(zip + ZZ_WORK, dl7_rd32(frame));
        state[ZS_EMS] = 1;
    }
    return 0;
}

/* 1f05:0b24 _xCloseZip: frees the prefix and the work area (EMS or heap), then forgets both. */
void w2d_xCloseZip(uint8_t *zip, const uint8_t *state)
{
    if (dl7_rd32(zip + ZZ_PREFIX) != 0)
        W2D_CALL(w2d_l4_f_free)(dl7_rd32(zip + ZZ_PREFIX));
    if (dl7_rd32(zip + ZZ_WORK) != 0) {
        if (state[ZS_EMS] != 0)
            W2D_CALL(w2d_l7_emsFree)((int16_t)dl7_rd16(state + ZS_EMS_HANDLE));
        else
            W2D_CALL(w2d_l4_f_free)(dl7_rd32(zip + ZZ_WORK));
    }
    dl7_wr32(zip + ZZ_WORK, 0);
    dl7_wr32(zip + ZZ_PREFIX, 0);
}

/* 1f05:0b71 _xZipPrefix: the directory put before every name unzipped or zipped (the block the far pointer at
 * ds:0x3502 points at). */
void w2d_xZipPrefix(const uint8_t *text, uint8_t *prefix)
{
    strcpy((char *)prefix, (const char *)text);
}

/* 1f05:0b87 _xZipFile2File: implodes the file (prefix + name) into ZIP.TMP, then appends to the archive's
 * handle: the name's length with its NUL (word), the name, the packed length (long), the packed bytes.
 * -1 when the file is missing, 1 or 2 when it or ZIP.TMP will not open, else 0. work is the frame: */
enum { ZW_PATH = 0, ZW_DSIZE = 0x50, ZW_TYPE = 0x52, ZW_LEN = 0x54, ZW_NLEN = 0x58, ZW_TMP = 0x5a, ZW_SIZE = 0x64 };
int16_t w2d_xZipFile2File(const uint8_t *name, int16_t handle, const uint8_t *zip, const uint8_t *prefix,
                          uint8_t *state, uint8_t *heap, uint8_t *work)
{
    int16_t result = 0, in, out;
    memcpy(work + ZW_TMP, zip_tmp, sizeof zip_tmp);
    zip_path(work + ZW_PATH, prefix, name);
    if (w2d_xFileExists(work + ZW_PATH) == 0) {
        result = -1;
    } else if ((in = w2d_xFileOpen(work + ZW_PATH, ZIP_OPEN_READ)) < 0) {
        result = 1;
    } else {
        dl7_wr16(state + ZS_IN, (uint16_t)in);
        out = w2d_xFileOpen(work + ZW_TMP, ZIP_OPEN_WRITE);
        if (out < 0) {
            w2d_xFileClose(in);
            result = 2;
        } else {
            dl7_wr16(state + ZS_OUT, (uint16_t)out);
            dl7_wr16(work + ZW_TYPE, 0);
            dl7_wr16(work + ZW_DSIZE, 0x1000);
            if (state[ZS_EMS] != 0)
                W2D_CALL(w2d_l7_emsMap)((int16_t)dl7_rd16(state + ZS_EMS_HANDLE));
            W2D_CALL(w2d_l7_implode)(work + ZW_DSIZE, work + ZW_TYPE, dl7_rd32(zip + ZZ_WORK), ZIP_WRITE_FILE_CB,
                                     ZIP_READ_CB);
            dl7_wr32(work + ZW_LEN, w2d_xFileLength(out));
            w2d_xFileClose(out);
            w2d_xFileClose(in);
            dl7_wr16(work + ZW_NLEN, (uint16_t)(strlen((const char *)name) + 1));
            w2d_xFileWrite(handle, work + ZW_NLEN, 2);
            w2d_xFileWrite(handle, name, dl7_rd16(work + ZW_NLEN));
            w2d_xFileWrite(handle, work + ZW_LEN, 4);
            w2d_xFileFile2Handle(work + ZW_TMP, handle, heap);
            w2d_xFileDelete(work + ZW_TMP);
        }
    }
    memset(work, 0, ZW_SIZE);
    return result;
}

/* 1f05:0cda _xUnzipSkipFile: reads past the next entry's header and packed bytes; -1 at the end, else 0. */
enum { KW_NAME = 0, KW_LEN = 0x50, KW_NLEN = 0x54, KW_SIZE = 0x58 };
int16_t w2d_xUnzipSkipFile(int16_t handle, uint8_t *work)
{
    int16_t result = -1;
    if (w2d_xFileRead(handle, work + KW_NLEN, 2) >= 2) {
        w2d_xFileRead(handle, work + KW_NAME, dl7_rd16(work + KW_NLEN));
        w2d_xFileRead(handle, work + KW_LEN, 4);
        w2d_xFileSeek(handle, dl7_rd32(work + KW_LEN), 1);
        result = 0;
    }
    memset(work, 0, KW_SIZE);
    return result;
}

/* 1f05:0d33 _xUnzipFile2File: copies the next entry's packed bytes to ZIP.TMP and explodes them into the file
 * (prefix + its name). -1 at the end, 1 or 2 when ZIP.TMP or the file will not open, 1000 + explode's error
 * (files left open), else 0. work is the frame: */
enum { UW_PATH = 0, UW_NAME = 0x50, UW_LEN = 0xa0, UW_NLEN = 0xa4, UW_TMP = 0xa6, UW_SIZE = 0xb0 };
int16_t w2d_xUnzipFile2File(int16_t handle, const uint8_t *zip, const uint8_t *prefix, uint8_t *state,
                            uint8_t *heap, uint8_t *work)
{
    int16_t result = -1, in, out, error;
    memcpy(work + UW_TMP, zip_tmp, sizeof zip_tmp);
    if (w2d_xFileRead(handle, work + UW_NLEN, 2) >= 2) {
        w2d_xFileRead(handle, work + UW_NAME, dl7_rd16(work + UW_NLEN));
        w2d_xFileRead(handle, work + UW_LEN, 4);
        w2d_xFileHandle2File(handle, work + UW_TMP, (int32_t)dl7_rd32(work + UW_LEN), heap);
        in = w2d_xFileOpen(work + UW_TMP, ZIP_OPEN_READ);
        if (in < 0) {
            result = 1;
        } else {
            dl7_wr16(state + ZS_IN, (uint16_t)in);
            zip_path(work + UW_PATH, prefix, work + UW_NAME);
            out = w2d_xFileOpen(work + UW_PATH, ZIP_OPEN_WRITE);
            if (out < 0) {
                w2d_xFileClose(in);
                result = 2;
            } else {
                dl7_wr16(state + ZS_OUT, (uint16_t)out);
                if (state[ZS_EMS] != 0)
                    W2D_CALL(w2d_l7_emsMap)((int16_t)dl7_rd16(state + ZS_EMS_HANDLE));
                error = W2D_CALL(w2d_l7_explode)(dl7_rd32(zip + ZZ_WORK), ZIP_WRITE_FILE_CB, ZIP_READ_CB);
                if (error != 0) {
                    result = (int16_t)(error + 1000);
                } else {
                    w2d_xFileClose(in);
                    w2d_xFileClose(out);
                    w2d_xFileDelete(work + UW_TMP);
                    result = 0;
                }
            }
        }
    }
    memset(work, 0, UW_SIZE);
    return result;
}

/* 1f05:0e59 _xUnzipFile2Mem: finds the entry named (any case) in the archive file and explodes it to dest.
 * -1 when the archive will not open or has no such entry, 1000 + explode's error, else 0. work is the frame: */
enum { MW_NAME = 0, MW_LEN = 0x50, MW_NLEN = 0x54, MW_SIZE = 0x58 };
int16_t w2d_xUnzipFile2Mem(const uint8_t *archive, const uint8_t *wanted, uint32_t dest, const uint8_t *zip,
                           uint8_t *state, uint8_t *work)
{
    int16_t result = -1, error;
    uint8_t found = 0;
    const int16_t fd = w2d_xFileOpen(archive, ZIP_OPEN_READ);
    while (fd >= 0 && !found) {
        if (w2d_xFileRead(fd, work + MW_NLEN, 2) < 2) {
            w2d_xFileClose(fd);
            break;
        }
        w2d_xFileRead(fd, work + MW_NAME, dl7_rd16(work + MW_NLEN));
        w2d_xFileRead(fd, work + MW_LEN, 4);
        if (zip_stricmp(work + MW_NAME, wanted) == 0)
            found = 1;
        else
            w2d_xFileSeek(fd, dl7_rd32(work + MW_LEN), 1);
    }
    if (found) {
        dl7_wr16(state + ZS_IN, (uint16_t)fd);
        dl7_wr32(state + ZS_DEST, dest);
        if (state[ZS_EMS] != 0)
            W2D_CALL(w2d_l7_emsMap)((int16_t)dl7_rd16(state + ZS_EMS_HANDLE));
        error = W2D_CALL(w2d_l7_explode)(dl7_rd32(zip + ZZ_WORK), ZIP_WRITE_MEM_CB, ZIP_READ_CB);
        w2d_xFileClose(fd);
        result = error != 0 ? (int16_t)(error + 1000) : 0;
    }
    memset(work, 0, MW_SIZE);
    return result;
}
