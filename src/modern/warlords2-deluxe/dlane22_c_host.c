#include "dlane22_c.h"

#include <stddef.h>

/* The host's side of the network game check (Deluxe 2.2.4, segment b9e0): loading a network saved game, building
   and sending the check record, and a player opening the check dialog on the record it received. */

enum { SET_TITLE_SIZE = 0x14, SAVE_NUMBER_SIZE = 2, SCENARIO_RECORD_SIZE = 0x54 };
enum { GROUP_TERRAIN = 1, GROUP_ARMY = 2, GROUP_CITY = 3, GROUP_SHIELD = 4, GROUP_SCENARIO = 6 };

/* The default set name ("Erythea" at ds:0x3042, 0x305e and 0x3070). */
static const uint8_t DEFAULT_SET[] = "Erythea";

/* The dialog's flags before any answer: none counted, everyone agrees, no saved-game side seen. */
static void reset_flags(uint8_t *check)
{
    check[L22C_ANSWERS] = 0;
    check[L22C_SIDES_AGREE] = 1;
    check[L22C_ALL_AGREE] = 1;
    for (int k = 0; k < 8; ++k)
        check[L22C_SEEN + k] = 0;
}

static void open_dialog(void)
{
    W2D_CALL(w2d_l22_c_openDialog)(L22C_DIALOG, L22C_HANDLER(0x57), L22C_HANDLER(0x5c), L22C_HANDLER(0x48),
                                   L22C_HANDLER(0x4d), L22C_HANDLER(0x52));
}

/* 2.2.4 b9e0:0000: loads a network saved game's header. The frame holds the original's locals (bp-0xda..bp-1):
   the side row (bp-0xda), 87 header bytes (bp-0xca), the last of fourteen 16-byte rows (bp-0x66), the scenario
   record (bp-0x56) and a word (bp-2) that is read twice and then counts the loops. */
void w2d_checkNetworkSaveGame(const uint8_t *name, uint8_t *path, uint8_t *text, uint8_t *frame)
{
    enum { SIDES = 0x00, HEADER = 0x10, ROW = 0x74, SCENARIO = 0x84, WORD = 0xd8 };
    enum { ROW_SIZE = 0x10, ROWS = 14, HEADER_SIZE = 0x57 };
    int16_t players = 0;

    l22c_format_name(path, "netsaves\\%s.sav", name);
    int16_t file = W2D_CALL(w2d_l22_c_fileOpen)(path, L22C_OPEN_READ);
    if (file < 0) {
        l22c_format_name(text, "The save game file %s", name);
        W2D_CALL(w2d_l22_c_message)(text, L22C_DATA(0x2fde));
        return;
    }
    W2D_CALL(w2d_l22_c_fileRead)(file, frame + WORD, 2);
    W2D_CALL(w2d_l22_c_fileRead)(file, frame + WORD, 2);
    W2D_CALL(w2d_l22_c_fileRead)(file, frame + SCENARIO, SCENARIO_RECORD_SIZE);
    for (int k = 0; k < ROWS; ++k)
        W2D_CALL(w2d_l22_c_fileRead)(file, frame + ROW, ROW_SIZE);
    W2D_CALL(w2d_l22_c_fileRead)(file, frame + HEADER, HEADER_SIZE);
    W2D_CALL(w2d_l22_c_fileRead)(file, frame + SIDES, ROW_SIZE);
    for (int k = 0; k < 8; ++k)
        if (l22c_rd16(frame, SIDES + 2 * k) != 0 && l22c_rd16(frame, ROW + 2 * k) == 0)
            ++players;
    l22c_wr16(frame, WORD, 8);
    if (W2D_CALL(w2d_l22_c_playerCount)() != players) {
        sprintf((char *)text, "The save game file %s is for %d player%s.", (const char *)name, players,
                players == 1 ? "" : "s");
        W2D_CALL(w2d_l22_c_message)(text, L22C_DATA(0x3020));
        return;
    }
    W2D_CALL(w2d_l22_c_fileClose)(file);
    W2D_CALL(w2d_l22_c_announce)(frame + SCENARIO, name);
}

/* One set of the record: the default name when the resolver found none, the title from the set's file (its name
   when the file does not open). */
static void describe_set(uint8_t *set, uint8_t found, int16_t group, const char *form, uint8_t *path)
{
    if (!found)
        l22c_copy_text(set, DEFAULT_SET);
    l22c_format_set(path, form, set);
    int16_t file = W2D_CALL(w2d_l22_c_openResource)(group, path, L22C_OPEN_READ);
    if (file >= 0) {
        W2D_CALL(w2d_l22_c_fileRead)(file, set + L22C_SET_TITLE, SET_TITLE_SIZE);
        W2D_CALL(w2d_l22_c_fileClose)(file);
    } else {
        l22c_copy_text(set + L22C_SET_TITLE, set);
    }
}

/* 2.2.4 b9e0:0158: the host fills the record from the scenario record (title +0, name +0x14) and the saved game's
   name (or none), draws the dialog and sends the record. The path buffer is the frame bp-0x52; bp-2 (frame +0x50)
   takes the saved game's number and then counts the flag loop. */
void w2d_announceNetworkScenario(const uint8_t *scenario, const uint8_t *save, uint8_t *check, uint8_t *text,
                                 uint8_t *frame)
{
    enum { PATH = 0x00, WORD = 0x50, SCENARIO_NAME = 0x14 };
    uint8_t *record = check + L22C_RECORD;
    uint8_t *set;

    open_dialog();
    l22c_copy_text(record + L22C_SCENARIO_NAME, scenario + SCENARIO_NAME);
    l22c_copy_text(record + L22C_SCENARIO_TITLE, scenario);
    l22c_format_set(text, "%s\\%s.scn", scenario + SCENARIO_NAME);
    l22c_wr32(record, L22C_SCENARIO_SUM, W2D_CALL(w2d_l22_c_resourceCRC)(GROUP_SCENARIO, text));

    set = record + L22C_ARMY_SET;
    describe_set(set, W2D_CALL(w2d_l22_c_armyCode)(scenario, set), GROUP_ARMY, "%s\\%s.arm", frame + PATH);
    l22c_format_set(text, "%s\\%s.dat", set);
    l22c_wr32(set, L22C_SET_SUM, W2D_CALL(w2d_l22_c_resourceCRC)(GROUP_ARMY, text));

    set = record + L22C_CITY_SET;
    describe_set(set, W2D_CALL(w2d_l22_c_cityCode)(scenario, set), GROUP_CITY, "%s\\%s.cit", frame + PATH);
    l22c_wr32(set, L22C_SET_SUM, 0);

    set = record + L22C_SHIELD_SET;
    describe_set(set, W2D_CALL(w2d_l22_c_shieldCode)(scenario, set), GROUP_SHIELD, "%s\\%s.shi", frame + PATH);
    l22c_wr32(set, L22C_SET_SUM, 0);

    set = record + L22C_TERRAIN_SET;
    W2D_CALL(w2d_l22_c_terrainCode)(scenario, set);
    describe_set(set, 1, GROUP_TERRAIN, "%s\\%s.ter", frame + PATH);
    l22c_format_name(text, "%s\\terrinfo.dat", set);
    l22c_wr32(set, L22C_SET_SUM, W2D_CALL(w2d_l22_c_resourceCRC)(GROUP_TERRAIN, text));

    if (save != NULL) {
        l22c_copy_text(record + L22C_SAVE_NAME, save);
        l22c_format_name(text, "netsaves\\%s.sav", save);
        int16_t file = W2D_CALL(w2d_l22_c_fileOpen)(text, L22C_OPEN_READ);
        if (file >= 0) {
            W2D_CALL(w2d_l22_c_fileRead)(file, frame + WORD, SAVE_NUMBER_SIZE);
            W2D_CALL(w2d_l22_c_fileClose)(file);
        } else {
            l22c_wr16(frame, WORD, 0);
        }
        l22c_wr32(record, L22C_SAVE_NUMBER, (uint32_t)(int32_t)l22c_rd16(frame, WORD));
    } else {
        record[L22C_SAVE_NAME] = 0;
    }
    check[L22C_SAVED_GAME] = record[L22C_SAVE_NAME] != 0;
    W2D_CALL(w2d_l22_c_drawCheck)();
    reset_flags(check);
    l22c_wr16(frame, WORD, 8);
    W2D_CALL(w2d_l22_c_sendData)(L22C_SEND_RECORD, record, L22C_RECORD_SIZE);
    W2D_CALL(w2d_l22_c_notifyView)();
}

/* 2.2.4 b9e0:0507: a player opens the dialog on the host's record (Borland's struct copy, 0xb8 bytes). */
void w2d_openNetworkScenarioCheck(const uint8_t *received, uint8_t *check)
{
    open_dialog();
    reset_flags(check);
    for (int k = 0; k < L22C_RECORD_SIZE; ++k)
        check[L22C_RECORD + k] = received[k];
    check[L22C_SAVED_GAME] = check[L22C_RECORD + L22C_SAVE_NAME] != 0;
    W2D_CALL(w2d_l22_c_drawCheck)();
    W2D_CALL(w2d_l22_c_notifyView)();
}
