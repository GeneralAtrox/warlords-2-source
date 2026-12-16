#include "lane4_files.h"
#include "lane4_calls.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#define FILE_OPEN(path, flags) _open(path, (flags) | _O_BINARY, _S_IREAD | _S_IWRITE)
#define FILE_READ _read
#define FILE_WRITE _write
#define FILE_SEEK _lseek
#define FILE_CLOSE _close
#else
#include <unistd.h>
#define FILE_OPEN(path, flags) open(path, flags, 0666)
#define FILE_READ(fd, to, count) (int)read(fd, to, count)
#define FILE_WRITE(fd, from, count) (int)write(fd, from, count)
#define FILE_SEEK lseek
#define FILE_CLOSE close
#endif

/* Texts and blocks travel as numbers where the original passes far addresses: texts in a ring of eight, as the
 * original's at ds:0x59a8, and the few blocks a save has open at once. */
enum { TEXTS = 8, TEXT = 600, BLOCKS = 4, CREATE = 8 };
#define TEXT_BASE 0x10000u
#define BLOCK_BASE 0x20000u

static const W2cDataFiles *files;
static char texts[TEXTS][TEXT];
static unsigned next_text;
static struct {
    uint8_t *data;
    uint32_t size;
    int owned;
} blocks[BLOCKS];
static int failed;

void w2c_bindDataFiles(const W2cDataFiles *f)
{
    files = f;
}

int w2c_dataFilesBound(void)
{
    return files != NULL;
}

uint32_t w2c_dataText(const char *text)
{
    unsigned slot = next_text;
    next_text = (next_text + 1) % TEXTS;
    snprintf(texts[slot], TEXT, "%s", text ? text : "");
    return TEXT_BASE + slot;
}

const char *w2c_dataTextAt(uint32_t address)
{
    return address >= TEXT_BASE && address < TEXT_BASE + TEXTS ? texts[address - TEXT_BASE] : "";
}

static int exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f) fclose(f);
    return f != NULL;
}

static void join(char *out, size_t size, const char *root, const char *name)
{
    snprintf(out, size, "%s/%s", root, name);
    for (char *p = out + strlen(root); p < out + size && *p; ++p)
        if (*p == '\\') *p = '/';
}

void w2c_dataPath(const char *name, int for_writing, char *out, size_t size)
{
    out[0] = 0;
    if (!files || !name[0]) return;
    join(out, size, files->saves, name);
    if (!for_writing && !exists(out)) join(out, size, files->install, name);
}

int w2c_dataWriteFailed(void)
{
    int result = failed;
    failed = 0;
    return result;
}

uint32_t w2c_l4FileText(int16_t group, int16_t index)
{
    return w2c_dataText(files ? files->text(files->context, group, index) : NULL);
}

static int16_t open_name(const char *name, int16_t mode)
{
    char path[TEXT];
    int create = (mode & CREATE) != 0;
    w2c_dataPath(name, mode != 2, path, sizeof(path));
    int fd = path[0] ? FILE_OPEN(path, create ? O_RDWR | O_CREAT | O_TRUNC : mode == 2 ? O_RDONLY : O_RDWR) : -1;
    if (fd > INT16_MAX) {
        FILE_CLOSE(fd);
        fd = -1;
    }
    failed |= fd < 0 && mode != 2;
    return (int16_t)fd;
}

int16_t w2c_l4Open(uint32_t name, int16_t mode)
{
    return open_name(w2c_dataTextAt(name), mode);
}

int16_t w2c_l4OpenPath(const uint8_t *name, int16_t mode)
{
    return open_name((const char *)name, mode);
}

void w2c_l4Close(int16_t file)
{
    if (file >= 0) failed |= FILE_CLOSE(file) != 0;
}

int16_t w2c_l4ReadInto(int16_t file, uint8_t *to, uint16_t count)
{
    return file < 0 ? -1 : (int16_t)FILE_READ(file, to, count);
}

void w2c_l4Write(int16_t file, const uint8_t *from, uint16_t count)
{
    failed |= file < 0 || (count && FILE_WRITE(file, from, count) != count);
}

uint32_t w2c_l4FileLength(int16_t file)
{
    if (file < 0) return 0;
    long at = (long)FILE_SEEK(file, 0, SEEK_CUR), end = (long)FILE_SEEK(file, 0, SEEK_END);
    FILE_SEEK(file, at, SEEK_SET);
    return end > 0 ? (uint32_t)end : 0;
}

uint32_t w2c_dataBlock(uint8_t *data, uint32_t size)
{
    for (uint32_t i = 0; i < BLOCKS; ++i)
        if (!blocks[i].data) {
            blocks[i].data = data;
            blocks[i].size = size;
            blocks[i].owned = 0;
            return BLOCK_BASE + i;
        }
    return 0;
}

static int block_at(uint32_t address)
{
    return address >= BLOCK_BASE && address < BLOCK_BASE + BLOCKS && blocks[address - BLOCK_BASE].data
        ? (int)(address - BLOCK_BASE) : -1;
}

uint32_t w2c_l4Alloc(int16_t size)
{
    uint32_t bytes = (uint16_t)size, address = 0;
    uint8_t *data = calloc(1, bytes + 1);
    if (data) address = w2c_dataBlock(data, bytes);
    int slot = block_at(address);
    if (slot >= 0) blocks[slot].owned = 1;
    else free(data);
    return address;
}

void w2c_l4Free(uint32_t address)
{
    int slot = block_at(address);
    if (slot < 0) return;
    if (blocks[slot].owned) free(blocks[slot].data);
    memset(&blocks[slot], 0, sizeof(blocks[slot]));
}

uint32_t w2c_l4MemLock(uint32_t handle)
{
    return handle; /* native memory never moves */
}

void w2c_l4MemUnlock(uint32_t handle)
{
    (void)handle;
}

int16_t w2c_l4ReadFar(int16_t file, uint32_t to, uint16_t count)
{
    int slot = block_at(to);
    return slot < 0 || count > blocks[slot].size ? -1 : w2c_l4ReadInto(file, blocks[slot].data, count);
}

void w2c_l4WriteFar(int16_t file, uint32_t from, uint16_t count)
{
    int slot = block_at(from);
    if (slot < 0 || count > blocks[slot].size) failed |= count != 0;
    else w2c_l4Write(file, blocks[slot].data, count);
}

void w2c_l4StrCopy(uint8_t *to, uint32_t from)
{
    strcpy((char *)to, w2c_dataTextAt(from));
}

void w2c_l4FormatText(uint8_t *to, uint32_t format)
{
    w2c_l4StrCopy(to, format); /* no arguments: the name itself */
}

void w2c_l4MouseHide(void)
{
} /* the window draws no pointer into the picture */

void w2c_l4MouseShow(void)
{
}

uint32_t w2c_l4FileLengthLong(int16_t file)
{
    return w2c_l4FileLength(file);
}

int16_t w2c_l4ReadAt(int16_t file, uint32_t to, int16_t count)
{
    return w2c_l4ReadFar(file, to, (uint16_t)count);
}

void w2c_l4WriteAt(int16_t file, uint32_t from, int16_t count)
{
    w2c_l4WriteFar(file, from, (uint16_t)count);
}
