#ifndef WARLORDS2_DELUXE_DLANE4_FILE_H
#define WARLORDS2_DELUXE_DLANE4_FILE_H

#include <stdint.h>
#include "dlane4_file_layout.h"
#include "dlane4_layout.h"

/* Lane 4 file routines (W2.EXE 2.2.4 segment 1f05), block form: globals arrive as byte blocks, text as pointers.
 * A `work` block is the original's stack locals; each routine leaves it all zero. */

int16_t w2d_xFileOpen(const uint8_t *name, int16_t mode);
int16_t w2d_xFileClose(int16_t handle);
int16_t w2d_xFileRead(int16_t handle, uint8_t *buffer, uint16_t count);
int16_t w2d_xFileWrite(int16_t handle, const uint8_t *buffer, uint16_t count);
uint32_t w2d_xFileSeek(int16_t handle, uint32_t offset, int16_t whence);
uint32_t w2d_xFileLength(int16_t handle);
int16_t w2d_xFileDelete(const uint8_t *name);
int16_t w2d_xFileRemoveDir(const uint8_t *name);
int16_t w2d_xFileMakeDir(const uint8_t *name);
int16_t w2d_xFileExists(const uint8_t *name);
uint32_t w2d_xFileFindFirst(const uint8_t *pattern, uint8_t *find);
uint32_t w2d_xFileFindNext(uint8_t *find);
uint32_t w2d_xFileBelowPath(void);
int16_t w2d_xFileReadLine(int16_t handle, uint8_t *buffer, uint16_t size, uint8_t *skip);
int16_t w2d_xFileZipRead(const uint8_t *count, uint8_t *buffer, const uint8_t *handle);

void w2d_xFileCopy(const uint8_t *from, const uint8_t *to, uint8_t *heap);
void w2d_xFileHandle2File(int16_t handle, const uint8_t *name, int32_t length, uint8_t *heap);
void w2d_xFileFile2Handle(const uint8_t *name, int16_t handle, uint8_t *heap);
int16_t w2d_xFileGetKey(const uint8_t *file, const uint8_t *key, uint8_t *text, uint8_t *number, uint8_t *work);

int16_t w2d_xDriveKind(const uint8_t *letter, uint8_t *work);
int16_t w2d_xDriveLetters(uint16_t kinds, uint8_t *letters, uint8_t *work);
uint8_t w2d_xDiskSpace(uint8_t *drive, uint8_t *bytesFree, uint8_t *bytesTotal, uint8_t *work);
uint32_t w2d_xFileFindNextBelow(uint8_t *state, uint8_t *flags, uint8_t *finds, uint8_t *work);
uint32_t w2d_xFileFindFirstBelow(const uint8_t *path, const uint8_t *pattern, uint8_t *state, uint8_t *flags,
                                 uint8_t *finds, uint8_t *work);

/* Borland string routines the original calls, written out (no hook: they run natively). */
static inline int16_t f_strlen(const uint8_t *s)
{
    int16_t n = 0;
    while (s[n])
        ++n;
    return n;
}

static inline void f_strcpy(uint8_t *to, const uint8_t *from)
{
    while ((*to++ = *from++) != 0) {
    }
}

static inline void f_strcat(uint8_t *to, const uint8_t *from)
{
    f_strcpy(to + f_strlen(to), from);
}

/* sprintf(to, "%s%s", a, b) */
static inline void f_cat2(uint8_t *to, const uint8_t *a, const uint8_t *b)
{
    f_strcpy(to, a);
    f_strcat(to, b);
}

static inline int16_t f_strcmp(const uint8_t *a, const uint8_t *b)
{
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return (int16_t)(*a - *b);
}

/* toupper() of a char taken as a signed int, as the original passes it. */
static inline int16_t f_upper(int16_t c)
{
    return (int16_t)(c >= 'a' && c <= 'z' ? c - 32 : c);
}

/* strnicmp(a, b, n) == 0 */
static inline int f_sameNoCase(const uint8_t *a, const uint8_t *b, int16_t n)
{
    for (int16_t i = 0; i < n; ++i) {
        if (f_upper((int8_t)a[i]) != f_upper((int8_t)b[i]))
            return 0;
        if (!a[i])
            return 1;
    }
    return 1;
}

static inline void f_clear(uint8_t *p, int n)
{
    for (int i = 0; i < n; ++i)
        p[i] = 0;
}

#endif
