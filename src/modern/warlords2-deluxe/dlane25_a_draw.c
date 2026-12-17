#include "dlane25_a.h"

/* The user-defined buttons: drawing them in the dialog and on the main screen, and UDB.CUR / UDB.DAT (segment
   b8b3, Deluxe 2.2.4). */

enum { COMMANDS = 21, PER_PICTURE = 11, PICTURE_FIRST = 0xbe, PICTURE_SECOND = 0xbf, ICON = 0x20 };
enum { SLOT_WIDTH = 0x1f, SLOT_HEIGHT = 0x1c, ICON_HEIGHT = 0x1d, FRAME_COLOR = 0x35 };
enum { MAIN_BUFFER = 3, MAIN_TOP = 0x74, EMPTY_COLOR = 0x73 };
enum { RESOURCES = 0xa, READ_MODE = 0x8001, WRITE_MODE = 0x8302 };
enum { CUR_NAME = 0x2f96, CUR_SAVE_NAME = 0x2f9e, DAT_NAME = 0x2fa6, SLOTS_DATA = 0x9c00 };

/* The picture holding a command's icon and the icon's row there (11 icons of 32 pixels each). */
static int16_t icon_picture(int16_t command)
{
    return command < PER_PICTURE ? PICTURE_FIRST : PICTURE_SECOND;
}

static int16_t icon_y(int16_t command)
{
    const int16_t row = command < PER_PICTURE ? command : (int16_t)(command - PER_PICTURE);
    return (int16_t)((uint16_t)row << 5);
}

/* 2.2.4 b8b3:039f: draws the dialog: unless keep (low byte), sets strings 1..21 to the UDB.DAT texts (record is
   the original's 0x44-byte stack buffer); then each slot shows its command's icon, or is repainted when it has
   none, and the edited slot gets a frame. */
void w2d_drawUserButtonsDialog(int16_t keep, uint8_t *record, const int16_t *slots, const int16_t *rects,
    const int16_t *current)
{
    if (!(uint8_t)keep) {
        for (int16_t command = 0; command < COMMANDS; command++) {
            W2D_CALL(w2d_l25_a_readRecord)(command, record);
            W2D_CALL(w2d_l25_a_setStrv)((int16_t)(command + 1), record + L25A_TEXT);
        }
    }
    for (int16_t slot = 0; slot < L25A_SLOTS; slot++) {
        const int16_t command = slots[slot];
        const int16_t x = rects[2 * slot];
        const int16_t y = rects[2 * slot + 1];
        if (command >= 0)
            W2D_CALL(w2d_l25_a_transScr)(icon_picture(command), icon_y(command), 0, ICON, ICON_HEIGHT, x, y);
        else
            W2D_CALL(w2d_l25_a_paintRect)(x, y, (int16_t)(x + SLOT_WIDTH), (int16_t)(y + SLOT_HEIGHT));
        if (slot == *current) {
            W2D_CALL(w2d_l25_a_setColor)(FRAME_COLOR);
            W2D_CALL(w2d_l25_a_drawRect)(x, y, (int16_t)(x + SLOT_WIDTH), (int16_t)(y + SLOT_HEIGHT));
        }
    }
}

/* 2.2.4 b8b3:04b2: at start-up, loads UDB.CUR and draws the main screen's user buttons. */
void w2d_initUserButtons(void)
{
    W2D_CALL(w2d_l25_a_loadButtons)();
    W2D_CALL(w2d_l25_a_drawButtons)();
}

/* 2.2.4 b8b3:04c1: draws the four user buttons into the main screen's buffer 3, 32 pixels apart. */
void w2d_drawUserButtons(const int16_t *slots)
{
    for (int16_t slot = 0; slot < L25A_SLOTS; slot++) {
        const int16_t command = slots[slot];
        const int16_t x = (int16_t)((uint16_t)slot << 5);
        if (command >= 0)
            W2D_CALL(w2d_l25_a_trans)(icon_picture(command), icon_y(command), 0, ICON, MAIN_TOP, MAIN_BUFFER, x, 0);
        else
            W2D_CALL(w2d_l25_a_fillRect)(MAIN_BUFFER, x, 0, (int16_t)(x + SLOT_WIDTH), EMPTY_COLOR);
    }
}

/* 2.2.4 b8b3:053a: copies the text of a slot's command (its UDB.DAT record, read into the original's stack buffer
   record) to text, ds:0x999e. */
void w2d_userButtonText(int16_t slot, uint8_t *record, const int16_t *slots, uint8_t *text)
{
    W2D_CALL(w2d_l25_a_readRecord)(slots[slot], record);
    W2D_CALL(w2d_l25_a_strcpy)(text, record + L25A_TEXT);
}

/* 2.2.4 b8b3:0569: reads the four commands from UDB.CUR. */
void w2d_loadUserButtons(int16_t *slots)
{
    const int16_t file = W2D_CALL(w2d_l25_a_openResource)(RESOURCES, L25A_DATA(CUR_NAME), READ_MODE);
    if (file < 0)
        return;
    W2D_CALL(w2d_l25_a_fileRead)(file, slots, 2 * L25A_SLOTS);
    W2D_CALL(w2d_l25_a_fileClose)(file);
}

/* 2.2.4 b8b3:059f: writes the four commands to UDB.CUR. */
void w2d_saveUserButtons(const int16_t *slots)
{
    const int16_t file = W2D_CALL(w2d_l25_a_openResource)(RESOURCES, L25A_DATA(CUR_SAVE_NAME), WRITE_MODE);
    if (file < 0)
        return;
    W2D_CALL(w2d_l25_a_fileWrite)(file, (const uint8_t *)slots, 2 * L25A_SLOTS);
    W2D_CALL(w2d_l25_a_fileClose)(file);
}

/* 2.2.4 b8b3:05d7: reads UDB.DAT's record index into record: 1, or 0 when the file does not open or holds no such
   record (the original then leaves the file open). */
uint8_t w2d_readUserButtonRecord(int16_t index, uint8_t *record)
{
    const int16_t file = W2D_CALL(w2d_l25_a_openResource)(RESOURCES, L25A_DATA(DAT_NAME), READ_MODE);
    if (file < 0)
        return 0;
    int16_t count = 0;
    W2D_CALL(w2d_l25_a_fileRead)(file, &count, sizeof count);
    if (index >= count)
        return 0;
    for (int16_t read = 0; read <= index; read++)
        W2D_CALL(w2d_l25_a_fileRead)(file, (int16_t *)record, L25A_RECORD);
    W2D_CALL(w2d_l25_a_fileClose)(file);
    return 1;
}
