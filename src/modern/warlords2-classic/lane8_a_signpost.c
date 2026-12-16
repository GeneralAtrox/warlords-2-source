#include "lane8_a.h"
#include "lane8_a_calls.h"

enum { POST_BYTES = 0x68, POST_LINE1 = 4, POST_LINE2 = 0x36, SIGNPOST = 9, MAP_ROW = 0xe0 };
enum { POSTS_FIRST = 0, POSTS_INDEX = 4, POSTS_SIZE = 6, POSTS_MEMORY = 8, SAVED_SIZE = 0, SAVED_MEMORY = 2 };
enum { OPEN_READ = 2, OPEN_WRITE = 9, DIALOG_KIND = 1, SIGNPOST_SCREEN = 0x18 };
enum { LINE_LEFT = 200, LINE1_TOP = 190, LINE2_TOP = 215, LINE_WIDTH = 240, LINE_HEIGHT = 22 };
enum { INPUT_LIMIT = 30, INPUT_WIDTH = 216 };

#define SIGNS_PATH L8A_DS(0x3df)
#define SIGNS_SAVE_PATH L8A_DS(0x41f)
#define TITLE_TEXT L8A_DS(0x3eb)
#define PROMPT_FIRST L8A_DS(0x3f7)
#define PROMPT_SECOND L8A_DS(0x410)

void w2c_openSignpostDialog(uint8_t **group, const uint8_t *tiles, const uint8_t *classes, uint8_t *posts,
    const uint8_t *file, uint8_t *menuLocked)
{
    const uint8_t *army = *group;
    if (army == NULL)
        return;
    const int16_t x = l4_word(army, 0), y = l4_word(army, 2);
    if (classes[tiles[(uint16_t)(y * MAP_ROW + 2 * x)]] != SIGNPOST)
        return;
    const int16_t handle = W2C_CALL(w2c_l4Open)(SIGNS_PATH, OPEN_READ);
    if (handle < 0)
        return;
    const int16_t size = (int16_t)W2C_CALL(w2c_l4FileLength)(handle);
    l4_put(posts, POSTS_SIZE, size);
    const uint32_t memory = W2C_CALL(w2c_l4Alloc)(size);
    l4_putLong(posts, POSTS_MEMORY, memory);
    W2C_CALL(w2c_l4ReadAt)(handle, memory, size);
    W2C_CALL(w2c_l4Close)(handle);
    const int16_t count = l4_word(file, 0);
    l4_putLong(posts, POSTS_FIRST, (memory & 0xffff0000u) | (uint16_t)(memory + 2));
    int16_t next = 0, found = 0;
    do {
        const uint8_t *post = file + 2 + next * POST_BYTES;
        if (l4_word(post, 0) == x && l4_word(post, 2) == y)
            found = 1;
        ++next;
    } while (!found && next < count);
    if (!found) {
        W2C_CALL(w2c_l4Free)(memory);
        return;
    }
    l4_put(posts, POSTS_INDEX, next - 1);
    W2C_CALL(w2c_l4DialogOpen)(DIALOG_KIND);
    W2C_CALL(w2c_l8aDrawSignpostDialog)(0);
    l4_put(menuLocked, 0, 1);
    W2C_CALL(w2c_l4UseScreen)(SIGNPOST_SCREEN);
    W2C_CALL(w2c_l8aSetSignpostLooks)();
}

void w2c_drawSignpostDialog(int16_t linesOnly, const uint8_t *records, const uint8_t *index)
{
    W2C_CALL(w2c_l4MouseHide)();
    if (!linesOnly) {
        W2C_CALL(w2c_l4Font)(1, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(320, 94, TITLE_TEXT);
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(320, 140, PROMPT_FIRST);
        W2C_CALL(w2c_l4TextCentred)(320, 160, PROMPT_SECOND);
    }
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    const uint8_t *post = records + l4_word(index, 0) * POST_BYTES;
    W2C_CALL(w2c_l4TextBox)(LINE_LEFT, LINE1_TOP, LINE_WIDTH, LINE_HEIGHT, post + POST_LINE1);
    W2C_CALL(w2c_l4TextBox)(LINE_LEFT, LINE2_TOP, LINE_WIDTH, LINE_HEIGHT, post + POST_LINE2);
    W2C_CALL(w2c_l4MouseShow)();
}

static void edit_line(uint8_t *records, const uint8_t *index, int16_t top, int line)
{
    uint64_t rect = 0;
    W2C_CALL(w2c_l8aSetRect)(&rect, LINE_LEFT, top, LINE_WIDTH, LINE_HEIGHT);
    uint8_t *text = records + l4_word(index, 0) * POST_BYTES + line;
    W2C_CALL(w2c_l4TextInput)((int16_t)rect, (int16_t)(rect >> 16), (int16_t)(rect >> 32), (int16_t)(rect >> 48),
        text, INPUT_LIMIT, INPUT_WIDTH);
}

void w2c_editSignpostLine1(uint8_t *records, const uint8_t *index)
{
    edit_line(records, index, LINE1_TOP, POST_LINE1);
    w2c_editSignpostLine2(records, index);
}

void w2c_editSignpostLine2(uint8_t *records, const uint8_t *index)
{
    edit_line(records, index, LINE2_TOP, POST_LINE2);
    W2C_CALL(w2c_l8aSetSignpostLooks)();
}

void w2c_saveCurrentSignpostsFile(const uint8_t *saved)
{
    const int16_t handle = W2C_CALL(w2c_l4Open)(SIGNS_SAVE_PATH, OPEN_WRITE);
    if (handle < 0)
        return;
    W2C_CALL(w2c_l4WriteAt)(handle, l4_long(saved, SAVED_MEMORY), l4_word(saved, SAVED_SIZE));
    W2C_CALL(w2c_l4Close)(handle);
    W2C_CALL(w2c_l4Free)(l4_long(saved, SAVED_MEMORY));
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RunGame)(0, 0);
}
