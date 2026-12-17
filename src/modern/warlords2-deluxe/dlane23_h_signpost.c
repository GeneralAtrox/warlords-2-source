#include "dlane23_h.h"

#include <stdio.h>
#include <string.h>

/* Signposts of Deluxe 2.2.4 (segment ade8). A game keeps its signposts in CURRENT.SGN, copied from the scenario's
   NAME.sgn when a game starts; the map popup reads a sign's two lines from it, the signpost dialog (menu command 17)
   edits the sign under the selected army and writes it back. */

enum { OPEN_WRITE = 0x8004, OPEN_CREATE = 0x8302, GROUP_SCENARIO = 6, SEEK_START = 0 };
enum { CURRENT_READ = 0x29d1, CURRENT_COPY = 0x29c5 };

/* The frames of ade8:0000 (bp-0xbc) and ade8:011f (bp-0xc0): the path, a record, the found flag and the count. */
enum { READ_RECORD = 0x50, READ_FOUND = 0xb9, READ_COUNT = 0xba };
enum { WRITE_RECORD = 0x50, WRITE_OFFSET = 0xb8, WRITE_FOUND = 0xbd, WRITE_COUNT = 0xbe };
/* The frame of ade8:0224 (bp-0x2e): the path, the locked block's far address and the file's length. */
enum { COPY_LOCKED = 0x28, COPY_LENGTH = 0x2c };

static const char current_name[] = "current.sgn";

/* Opens CURRENT.SGN (the path made in the frame) and reads records into `record` until the one at x, y (the
   found flag set) or the count read first; the file is closed. The number of records read is returned. */
static int16_t find_post(int16_t file, int16_t x, int16_t y, uint8_t *frame, uint8_t *record, unsigned found,
    unsigned count)
{
    W2D_CALL(w2d_l23_h_fileRead)(file, frame + count, 2);
    int16_t next = 0;
    do {
        W2D_CALL(w2d_l23_h_fileRead)(file, record, L23H_POST_SIZE);
        if (l23h_rd16(record, L23H_POST_X) == x && l23h_rd16(record, L23H_POST_Y) == y)
            frame[found] = 1;
        ++next;
    } while (!frame[found] && next < l23h_rd16(frame, count));
    W2D_CALL(w2d_l23_h_fileClose)(file);
    return next;
}

/* 2.2.4 ade8:0000: the two lines of the signpost at x, y. With no such record they are empty, and when both are
   empty line 1 is "x, y". When the file will not open both are cut to nothing. */
void w2d_readSignpostText(int16_t x, int16_t y, uint8_t *line1, uint8_t *line2, uint8_t *frame)
{
    uint8_t *const record = frame + READ_RECORD;
    frame[READ_FOUND] = 0;
    strcpy((char *)frame, current_name);
    const int16_t file = W2D_CALL(w2d_l23_h_fileOpen)(frame, L23H_OPEN_READ);
    if (file < 0) {
        line2[0] = 0;
        line1[0] = 0;
        return;
    }
    find_post(file, x, y, frame, record, READ_FOUND, READ_COUNT);
    if (frame[READ_FOUND]) {
        strcpy((char *)line1, (const char *)record + L23H_POST_LINE1);
        strcpy((char *)line2, (const char *)record + L23H_POST_LINE2);
    } else {
        line1[0] = 0;
        line2[0] = 0;
    }
    if (line1[0] == 0 && line2[0] == 0)
        sprintf((char *)line1, "%d, %d", x, y);
}

/* 2.2.4 ade8:011f: stores two lines in the signpost at x, y, rewriting its record in CURRENT.SGN. Nothing when the
   file will not open or has no record there. */
void w2d_writeSignpostText(int16_t x, int16_t y, const uint8_t *line1, const uint8_t *line2, uint8_t *frame)
{
    uint8_t *const record = frame + WRITE_RECORD;
    frame[WRITE_FOUND] = 0;
    strcpy((char *)frame, current_name);
    int16_t file = W2D_CALL(w2d_l23_h_fileOpen)(frame, L23H_OPEN_READ);
    if (file < 0)
        return;
    const int16_t read = find_post(file, x, y, frame, record, WRITE_FOUND, WRITE_COUNT);
    if (!frame[WRITE_FOUND])
        return;
    file = W2D_CALL(w2d_l23_h_fileOpen)(frame, OPEN_WRITE);
    if (file < 0)
        return;
    strcpy((char *)record + L23H_POST_LINE1, (const char *)line1);
    strcpy((char *)record + L23H_POST_LINE2, (const char *)line2);
    const uint16_t offset = (uint16_t)((read - 1) * L23H_POST_SIZE + 2);
    l23h_wr16(frame, WRITE_OFFSET, (int16_t)offset);
    l23h_wr16(frame, WRITE_OFFSET + 2, 0);
    W2D_CALL(w2d_l23_h_fileSeek)(file, offset, SEEK_START);
    W2D_CALL(w2d_l23_h_fileWrite)(file, record, L23H_POST_SIZE);
    W2D_CALL(w2d_l23_h_fileClose)(file);
}

/* 2.2.4 ade8:0224: copies the scenario's NAME\NAME.sgn to CURRENT.SGN through a memory block of its length. */
void w2d_copyScenarioSignposts(const uint8_t *scenario, uint8_t *frame)
{
    sprintf((char *)frame, "%s\\%s.sgn", (const char *)scenario, (const char *)scenario);
    int16_t file = W2D_CALL(w2d_l23_h_openResource)(GROUP_SCENARIO, frame, L23H_OPEN_READ);
    if (file < 0)
        return;
    const int16_t length = W2D_CALL(w2d_l23_h_fileLength)(file);
    l23h_wr16(frame, COPY_LENGTH, length);
    const int16_t block = W2D_CALL(w2d_l23_h_allocBlock)((uint32_t)(int32_t)length);
    if (block == 0) {
        W2D_CALL(w2d_l23_h_fileClose)(file);
        return;
    }
    const uint32_t locked = W2D_CALL(w2d_l23_h_lockBlock)(block);
    l23h_wr16(frame, COPY_LOCKED, (int16_t)locked);
    l23h_wr16(frame, COPY_LOCKED + 2, (int16_t)(locked >> 16));
    W2D_CALL(w2d_l23_h_fileReadFar)(file, locked, length);
    W2D_CALL(w2d_l23_h_fileClose)(file);
    file = W2D_CALL(w2d_l23_h_fileOpenDs)(L23H_DATA(CURRENT_COPY), OPEN_CREATE);
    if (file >= 0) {
        W2D_CALL(w2d_l23_h_fileWriteFar)(file, locked, length);
        W2D_CALL(w2d_l23_h_fileClose)(file);
    }
    W2D_CALL(w2d_l23_h_freeBlock)(block);
}

/* The signpost block at ds:0x98fc: an editing flag, the records' far address (ds:0x98fd), the record shown
   (ds:0x9901), the file's length (ds:0x9903) and the copy of the page frame's address (ds:0x9905). */
enum { SIGNS_EDITING = 0, SIGNS_RECORDS = 1, SIGNS_INDEX = 5, SIGNS_LENGTH = 7, SIGNS_FRAME = 9 };
enum { SIGNPOST = 9, MAP_ROW = 0xe0, ARMY_TABLE = 0x8880, POSTS_BLOCK = 0x10000 };
enum { DIALOG = 0x18, HANDLERS = 0x44f0 };

/* 2.2.4 ade8:02ea: menu command 17. When the selected army stands on a signpost, CURRENT.SGN is read whole into a
   64 KB block (the original's EMS block, read through the page frame) and the signpost dialog opens on the record
   at the army's square; with no such record the block is freed. */
void w2d_openSignpostDialog(const uint8_t *selected, const uint8_t *armies, const uint8_t *tiles,
    const uint8_t *classes, const uint8_t *frame, uint8_t **handle, uint8_t *signs)
{
    if (l23h_far(selected) == 0)
        return;
    const uint8_t *army = armies + (uint16_t)(l23h_rd16(selected, 0) - ARMY_TABLE);
    const int16_t x = l23h_rd16(army, 0), y = l23h_rd16(army, 2);
    if (classes[tiles[(uint16_t)(y * MAP_ROW + x * 2)]] != SIGNPOST)
        return;
    const int16_t file = W2D_CALL(w2d_l23_h_fileOpenDs)(L23H_DATA(CURRENT_READ), L23H_OPEN_READ);
    if (file < 0)
        return;
    const int16_t length = W2D_CALL(w2d_l23_h_fileLength)(file);
    l23h_wr16(signs, SIGNS_LENGTH, length);
    *handle = w2c_blockAlloc(POSTS_BLOCK);
    memcpy(signs + SIGNS_FRAME, frame, 4);
    W2D_CALL(w2d_l23_h_fileReadBlock)(file, *handle, length);
    W2D_CALL(w2d_l23_h_fileClose)(file);
    const uint8_t *posts = *handle;
    const int16_t count = l23h_rd16(posts, (uint16_t)l23h_rd16(frame, 0));
    l23h_wr16(signs, SIGNS_RECORDS, (int16_t)(l23h_rd16(frame, 0) + 2));
    l23h_wr16(signs, SIGNS_RECORDS + 2, l23h_rd16(frame, 2));
    const uint16_t records = (uint16_t)(l23h_rd16(signs, SIGNS_RECORDS) - l23h_rd16(frame, 0));
    int16_t next = 0;
    int found = 0;
    do {
        const uint8_t *post = posts + (uint16_t)(records + next * L23H_POST_SIZE);
        if (l23h_rd16(post, L23H_POST_X) == x && l23h_rd16(post, L23H_POST_Y) == y)
            found = 1;
        ++next;
    } while (!found && next < count);
    if (!found) {
        w2c_blockFree(*handle);
        memset(signs + SIGNS_FRAME, 0, 4);
        return;
    }
    l23h_wr16(signs, SIGNS_INDEX, (int16_t)(next - 1));
    W2D_CALL(w2d_l23_h_openDialog)(DIALOG, L23H_FAR(HANDLERS, 0x5c), L23H_FAR(HANDLERS, 0x61),
        L23H_FAR(HANDLERS, 0x4d), L23H_FAR(HANDLERS, 0x52), L23H_FAR(HANDLERS, 0x57));
    W2D_CALL(w2d_l23_h_signText)();
    W2D_CALL(w2d_l23_h_activateStre)(1);
    W2D_CALL(w2d_l23_h_notifyView)();
    signs[SIGNS_EDITING] = 0;
}

/* 2.2.4 ade8:0472: the signpost dialog's two strings from the record shown. signs is ds:0x98fd: the records' far
   address in the page frame (which shows the block from its start) and the record's number; text is ds:0x99ee. */
void w2d_setSignpostDialogText(const uint8_t *posts, const uint8_t *signs, uint8_t *text)
{
    const uint16_t at = (uint16_t)(l23h_rd16(signs, 0) + l23h_rd16(signs, 4) * L23H_POST_SIZE);
    strcpy((char *)text, (const char *)posts + (uint16_t)(at + L23H_POST_LINE1));
    W2D_CALL(w2d_l23_h_setStre)(1, text);
    strcpy((char *)text, (const char *)posts + (uint16_t)(at + L23H_POST_LINE2));
    W2D_CALL(w2d_l23_h_setStre)(2, text);
}
