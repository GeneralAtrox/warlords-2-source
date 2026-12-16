#ifndef WARLORDS2_CLASSIC_LANE4_FILES_H
#define WARLORDS2_CLASSIC_LANE4_FILES_H

#include <stddef.h>
#include <stdint.h>

/* The native side of the file, memory and file-name calls in lane4_calls.h: what the sound cues and the save writer
 * reach in the game program. The comparison library answers the same calls with the original code. */

typedef struct W2cDataFiles {
    void *context;
    /* A FILE.DAT string (7ecb:0505; a negative index picks one at random). */
    const char *(*text)(void *context, int16_t group, int16_t index);
    const char *install; /* the game's folder */
    const char *saves;   /* the folder that holds SAVE and DATA\SAVEINFO.DAT; written files go here */
} W2cDataFiles;

/* The pointers stay the caller's. NULL unbinds: every file call then fails. */
void w2c_bindDataFiles(const W2cDataFiles *files);
int w2c_dataFilesBound(void);

/* The number w2c_l4FileText would return for a text of the program's own. */
uint32_t w2c_dataText(const char *text);
const char *w2c_dataTextAt(uint32_t address);
/* A DOS file name under the saves folder, or under the game's folder if only that one has the file. */
void w2c_dataPath(const char *name, int for_writing, char *out, size_t size);

/* The number w2c_l4MemLock and w2c_l4WriteFar take for a block of the program's own. */
uint32_t w2c_dataBlock(uint8_t *block, uint32_t size);

/* Whether a write or a create failed since the last call. The original does not look. */
int w2c_dataWriteFailed(void);

#endif
