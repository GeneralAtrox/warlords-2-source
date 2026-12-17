#ifndef WARLORDS2_DELUXE_DLANE4_FILE_LAYOUT_H
#define WARLORDS2_DELUXE_DLANE4_FILE_LAYOUT_H

/* Lane 4 file routines (W2.EXE 2.2.4 segment 1f05): the data they share, DGROUP offsets in comments.
 * The directory walker's state is the block at ds:0xa875 (FL_*), its two flags the block at ds:0x34fc,
 * its per-level find blocks the block at ds:0xa8d4. */
enum {
    FL_PATTERN = 0x00, /* ds:0xa875, 13 bytes: the file pattern */
    FL_LEVEL = 0x0d,   /* ds:0xa882, word: how deep the walk is (0..3) */
    FL_PATH = 0x0f,    /* ds:0xa884, 80 bytes: the path walked so far, ending in a backslash */
    FL_STATE_BYTES = 0x5f,
    FL_FIRST = 0,      /* ds:0x34fc: the next look is a find-first */
    FL_DONE = 1,       /* ds:0x34fd: this level's files are done, now its directories */
    FL_FLAG_BYTES = 2,
    FF_BYTES = 0x2b,   /* one find block (Borland ffblk): reserved 0x15, attribute, time, date, size, name at 0x1e */
    FF_NAME = 0x1e,
    FF_LEVELS = 4,
    FIND_NAME = 0xa99e /* ds:0xa99e: the name inside the shared find block at ds:0xa980 */
};

#endif
