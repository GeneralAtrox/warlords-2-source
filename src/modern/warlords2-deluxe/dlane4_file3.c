#include "dlane4_file.h"
#include "dlane4_calls.h"

/* The `work` block of the drive routines: the CD drive's info (16 bytes the traced 1dd5:00a0 fills, a word at +6
 * names the CD drive) and the text of drive letters (0x20 bytes). */
enum { CD_INFO = 0, CD_LETTER = 6, LETTER_TEXT = 0x10, DRIVE_WORK = 0x30 };

/* 1f05:0181: which kind of drive a letter is: the bit of the first kind whose drive text holds the letter, 8
 * for the CD drive; 0 for none. */
int16_t w2d_xDriveKind(const uint8_t *letter, uint8_t *work)
{
    uint8_t *text = work + LETTER_TEXT;
    int16_t kind = 1;
    int16_t result = 0;
    if (W2D_CALL(w2d_l4_f_cdInfo)(-1, work) != 0 &&
        (uint16_t)f_upper((int8_t)letter[0]) == (uint16_t)(dl4_word(work, CD_LETTER) + 0x41)) {
        f_clear(work, DRIVE_WORK);
        return 8;
    }
    for (int16_t i = 0; i < 6 && !result; ++i) {
        W2D_CALL(w2d_l4_f_driveInfo)(text, kind);
        const int16_t length = f_strlen(text);
        for (int16_t j = 0; j < length && !result; ++j)
            if (f_upper((int8_t)letter[0]) == f_upper((int8_t)text[j]))
                result = kind;
        kind = (int16_t)(kind << 1);
    }
    f_clear(work, DRIVE_WORK);
    return result;
}

/* 1f05:0224: the letters of the drives of the kinds asked (bit mask), with the CD drive's letter added when
 * bit 8 is asked and not already there. Copies the text to `letters` unless NULL; returns its length. */
int16_t w2d_xDriveLetters(uint16_t kinds, uint8_t *letters, uint8_t *work)
{
    uint8_t *text = work + LETTER_TEXT;
    W2D_CALL(w2d_l4_f_driveInfo)(text, (int16_t)kinds);
    if ((kinds & 8) && W2D_CALL(w2d_l4_f_cdInfo)(-1, work) != 0) {
        int16_t length = f_strlen(text);
        const uint8_t cd = (uint8_t)(work[CD_LETTER] + 0x41);
        int16_t at = 0;
        while (at < length && text[at] != cd)
            ++at;
        if (at >= length) {
            text[length] = cd;
            text[length + 1] = 0;
        }
    }
    const int16_t count = f_strlen(text);
    if (letters)
        f_strcpy(letters, text);
    f_clear(work, DRIVE_WORK);
    return count;
}

/* The `work` block of 1f05:0005 after the drive routine's: the CD info (16 bytes), the free-space record (8 bytes:
 * total clusters, free clusters, sectors per cluster, bytes per sector) and the boot sector buffer's place. */
enum { DISK_CD = 0x30, DISK_FREE = 0x40, DISK_SECTOR = 0x48, DISK_WORK = 0x50 };

/* 1f05:0005: the free and total bytes of a drive, true when the drive is usable. Floppies (A, B) are read once
 * or twice with the BIOS to see a disk is in; a CD drive has to answer; the rest answer to DOS. */
uint8_t w2d_xDiskSpace(uint8_t *drive, uint8_t *bytesFree, uint8_t *bytesTotal, uint8_t *work)
{
    uint8_t result = 0;
    if (bytesFree)
        dl4_putLong(bytesFree, 0, 0);
    if (bytesTotal)
        dl4_putLong(bytesTotal, 0, 0);
    for (uint8_t *p = drive; *p; ++p)
        *p = (uint8_t)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    const int16_t kind = w2d_xDriveKind(drive, work);
    const int16_t floppy = kind == 1 && (drive[0] == 'A' || drive[0] == 'B');
    if (floppy) {
        const int16_t unit = drive[0] - 'A';
        if (W2D_CALL(w2d_l4_f_biosdisk)(2, unit, 0x10000, 0x10001, work + DISK_SECTOR) != 0 &&
            W2D_CALL(w2d_l4_f_biosdisk)(2, unit, 0x10000, 0x10001, work + DISK_SECTOR) != 0)
            goto done;
    }
    if (kind == 8 || (kind == 1 && (int8_t)drive[0] > 'B')) {
        if (W2D_CALL(w2d_l4_f_cdInfo)((uint8_t)(drive[0] + 0xbf), work + DISK_CD) == 0 ||
            dl4_word(work, DISK_CD) == 0 || dl4_word(work, DISK_CD + 0xe) == 0)
            goto done;
    }
    if (W2D_CALL(w2d_l4_f_diskFree)((uint8_t)(drive[0] + 0xc0), work + DISK_FREE) != 0)
        goto done;
    {
        const uint32_t sector = (uint32_t)(uint16_t)dl4_word(work, DISK_FREE + 4) *
                                (uint16_t)dl4_word(work, DISK_FREE + 6);
        if (bytesFree)
            dl4_putLong(bytesFree, 0, sector * (uint16_t)dl4_word(work, DISK_FREE + 2));
        if (bytesTotal)
            dl4_putLong(bytesTotal, 0, sector * (uint16_t)dl4_word(work, DISK_FREE));
        result = dl4_word(work, DISK_FREE) != 0 ? 1 : 0;
    }
done:
    f_clear(work, DISK_WORK);
    return result;
}

/* The `work` block of the directory walker: the text it builds (0x50 bytes), then the attribute word. */
enum { WALK_ATTR = 0x50, WALK_WORK = 0x52 };

/* The far address of a level's find name. */
static uint32_t levelName(int16_t level)
{
    return DL4_DS((uint16_t)(0xa8d4 + (uint16_t)(level * FF_BYTES) + FF_NAME));
}

/* After a level is finished the path loses its last name: cut the last character, then back to the previous
 * backslash (as the original, even when the path is empty and the cut lands in front of it). */
static void trimPath(uint8_t *state)
{
    uint8_t *path = state + FL_PATH;
    const int16_t length = f_strlen(path);
    if ((uint16_t)(length - 1) != 0)
        state[(uint16_t)(FL_PATH + (uint16_t)(length - 1))] = 0;
    int16_t at = (int16_t)(f_strlen(path) - 1);
    while (at >= 0 && path[at] != '\\') {
        path[at] = 0;
        --at;
    }
}

/* 1f05:058a: the next file below the path (up to 4 levels deep), as the far address of its name in the level's
 * find block, or NULL when the walk is over. state: the pattern, level and path (ds:0xa875); flags: first and done
 * (ds:0x34fc); finds: the four find blocks (ds:0xa8d4). Each level lists its files first, then its directories. */
uint32_t w2d_xFileFindNextBelow(uint8_t *state, uint8_t *flags, uint8_t *finds, uint8_t *work)
{
    uint8_t *path = state + FL_PATH;
    int16_t again = 0;
    uint32_t result = 0;
    for (;;) {
        const int16_t level = dl4_word(state, FL_LEVEL);
        uint8_t *find = finds + (uint16_t)(level * FF_BYTES);
        int16_t status;
        if (flags[FL_FIRST] && !flags[FL_DONE]) {
            f_cat2(work, path, state + FL_PATTERN);
            status = W2D_CALL(w2d_l4_f_findfirst)(work, find, 0);
            flags[FL_FIRST] = 0;
            if (status == 0) {
                result = levelName(level);
                break;
            }
            again = 1;
        } else if (!flags[FL_DONE]) {
            status = W2D_CALL(w2d_l4_f_findnext)(find);
            if (status == 0) {
                result = levelName(level);
                break;
            }
            again = 1;
        }
        if (again) {
            flags[FL_DONE] = 1;
            f_cat2(work, path, (const uint8_t *)"*.");
            status = W2D_CALL(w2d_l4_f_findfirst)(work, find, 0x10);
        } else {
            status = W2D_CALL(w2d_l4_f_findnext)(find);
        }
        const uint8_t *name = find + FF_NAME;
        if (status != 0) {
            if (level == 0)
                break;
            dl4_put(state, FL_LEVEL, level - 1);
            again = 0;
            flags[FL_DONE] = 1;
            trimPath(state);
        } else if (f_strcmp(name, (const uint8_t *)".") == 0 || f_strcmp(name, (const uint8_t *)"..") == 0) {
            again = 0;
            flags[FL_DONE] = 1;
        } else {
            f_cat2(work, path, name);
            W2D_CALL(w2d_l4_f_fileAttr)(work, work + WALK_ATTR);
            if (!(dl4_word(work, WALK_ATTR) & 0x10)) {
                again = 0;
                flags[FL_DONE] = 1;
            } else if (level + 1 < FF_LEVELS) {
                f_strcat(path, name);
                f_strcat(path, (const uint8_t *)"\\");
                dl4_put(state, FL_LEVEL, level + 1);
                again = 1;
                flags[FL_DONE] = 0;
                flags[FL_FIRST] = 1;
            } else {
                dl4_put(state, FL_LEVEL, level - 1);
                again = 0;
                flags[FL_DONE] = 1;
                trimPath(state);
            }
        }
    }
    f_clear(work, WALK_WORK);
    return result;
}

/* 1f05:0550: start a walk: level 0, the path and pattern copied in, then the first look. */
uint32_t w2d_xFileFindFirstBelow(const uint8_t *path, const uint8_t *pattern, uint8_t *state, uint8_t *flags,
                                 uint8_t *finds, uint8_t *work)
{
    dl4_put(state, FL_LEVEL, 0);
    f_strcpy(state + FL_PATH, path);
    f_strcpy(state + FL_PATTERN, pattern);
    flags[FL_FIRST] = 1;
    flags[FL_DONE] = 0;
    return w2d_xFileFindNextBelow(state, flags, finds, work);
}
