#include "dlane22_c.h"

/* The players' side of the network game check (Deluxe 2.2.4, segment b9e0): comparing the host's record with this
   player's files, and the host's dialog taking each player's answer. An answer is seven words: scenario, army
   set, city set, shield set, terrain set, saved game (1 agrees, 0 missing, 2 different) and the saved game's side
   file number. */

enum { GROUP_TERRAIN = 1, GROUP_ARMY = 2, GROUP_CITY = 3, GROUP_SHIELD = 4, GROUP_SCENARIO = 6 };
enum { AGREES = 1, DIFFERS = 2 };
enum { ANSWER_SCENARIO, ANSWER_ARMY, ANSWER_CITY, ANSWER_SHIELD, ANSWER_TERRAIN, ANSWER_SAVE, ANSWER_SIDE,
       ANSWER_WORDS };

/* Borland stricmp (1000:5701) == 0. */
static int same_name(const uint8_t *a, const uint8_t *b)
{
    for (;; ++a, ++b) {
        uint8_t x = *a >= 'a' && *a <= 'z' ? (uint8_t)(*a - 0x20) : *a;
        uint8_t y = *b >= 'a' && *b <= 'z' ? (uint8_t)(*b - 0x20) : *b;
        if (x != y)
            return 0;
        if (x == 0)
            return 1;
    }
}

/* A set the scenario names must resolve to the record's set name; a failed resolver answers DIFFERS. */
static int16_t compare_set(uint8_t found, const uint8_t *text, const uint8_t *expected)
{
    return found ? (int16_t)same_name(text, expected) : DIFFERS;
}

/* A set file that exists must have the record's check sum. */
static int16_t compare_sum(int16_t answer, int16_t group, const uint8_t *text, uint32_t expected)
{
    if (answer != 0 && W2D_CALL(w2d_l22_c_resourceCRC)(group, text) != expected)
        return DIFFERS;
    return answer;
}

/* 2.2.4 b9e0:057f: answers the host's record. The frame holds the original's locals (bp-0x64..bp-1): an 84-byte
   scenario record (bp-0x64) whose name field (bp-0x28) gets the scenario's name, the answer (bp-0x10) and the
   saved game's number (bp-2). */
void w2d_verifyNetworkScenario(const uint8_t *received, uint8_t *path, uint8_t *text, uint8_t *frame)
{
    enum { SCENARIO = 0x00, SCENARIO_NAME = 0x3c, ANSWER = 0x54, WORD = 0x62 };
    const uint8_t *army = received + L22C_ARMY_SET, *city = received + L22C_CITY_SET;
    const uint8_t *shield = received + L22C_SHIELD_SET, *terrain = received + L22C_TERRAIN_SET;
    const uint8_t *save = received + L22C_SAVE_NAME;
    int16_t answer[ANSWER_WORDS];

    if (W2D_CALL(w2d_l22_c_myNumber)() != 0)
        W2D_CALL(w2d_l22_c_openCheck)(received);
    l22c_copy_text(frame + SCENARIO_NAME, received);
    l22c_format_name(path, "%s\\scenario.dat", received);
    answer[ANSWER_SCENARIO] = W2D_CALL(w2d_l22_c_resourceExists)(GROUP_SCENARIO, path);
    if (answer[ANSWER_SCENARIO] != 0)
        l22c_format_set(text, "%s\\%s.scn", received);
    answer[ANSWER_SCENARIO] = compare_sum(answer[ANSWER_SCENARIO], GROUP_SCENARIO, text,
                                         l22c_rd32(received, L22C_SCENARIO_SUM));
    if (answer[ANSWER_SCENARIO] == AGREES)
        answer[ANSWER_SCENARIO] = compare_set(W2D_CALL(w2d_l22_c_armyCode)(frame + SCENARIO, text), text, army);
    if (answer[ANSWER_SCENARIO] == AGREES)
        answer[ANSWER_SCENARIO] = compare_set(W2D_CALL(w2d_l22_c_cityCode)(frame + SCENARIO, text), text, city);
    if (answer[ANSWER_SCENARIO] == AGREES)
        answer[ANSWER_SCENARIO] = compare_set(W2D_CALL(w2d_l22_c_shieldCode)(frame + SCENARIO, text), text, shield);
    if (answer[ANSWER_SCENARIO] == AGREES)
        answer[ANSWER_SCENARIO] = compare_set(W2D_CALL(w2d_l22_c_terrainCode)(frame + SCENARIO, text), text,
                                              terrain);

    l22c_format_set(path, "%s\\%s.arm", army);
    answer[ANSWER_ARMY] = W2D_CALL(w2d_l22_c_resourceExists)(GROUP_ARMY, path);
    if (answer[ANSWER_ARMY] != 0)
        l22c_format_set(text, "%s\\%s.dat", army);
    answer[ANSWER_ARMY] = compare_sum(answer[ANSWER_ARMY], GROUP_ARMY, text, l22c_rd32(army, L22C_SET_SUM));
    l22c_format_set(path, "%s\\%s.cit", city);
    answer[ANSWER_CITY] = W2D_CALL(w2d_l22_c_resourceExists)(GROUP_CITY, path);
    l22c_format_set(path, "%s\\%s.shi", shield);
    answer[ANSWER_SHIELD] = W2D_CALL(w2d_l22_c_resourceExists)(GROUP_SHIELD, path);
    l22c_format_set(path, "%s\\%s.ter", terrain);
    answer[ANSWER_TERRAIN] = W2D_CALL(w2d_l22_c_resourceExists)(GROUP_TERRAIN, path);
    if (answer[ANSWER_TERRAIN] != 0)
        l22c_format_name(text, "%s\\terrinfo.dat", terrain);
    answer[ANSWER_TERRAIN] = compare_sum(answer[ANSWER_TERRAIN], GROUP_TERRAIN, text,
                                        l22c_rd32(terrain, L22C_SET_SUM));

    answer[ANSWER_SIDE] = l22c_rd16(frame, ANSWER + 2 * ANSWER_SIDE);
    l22c_format_name(path, "netsaves\\%s.sav", save);
    answer[ANSWER_SAVE] = W2D_CALL(w2d_l22_c_fileExists)(path);
    if (answer[ANSWER_SAVE] != 0) {
        l22c_format_name(text, "netsaves\\%s.sav", save);
        int16_t file = W2D_CALL(w2d_l22_c_fileOpen)(text, L22C_OPEN_READ);
        if (file >= 0) {
            W2D_CALL(w2d_l22_c_fileRead)(file, frame + WORD, 2);
            W2D_CALL(w2d_l22_c_fileClose)(file);
        } else {
            l22c_wr16(frame, WORD, 0);
        }
        if ((int32_t)l22c_rd16(frame, WORD) != (int32_t)l22c_rd32(received, L22C_SAVE_NUMBER))
            answer[ANSWER_SAVE] = DIFFERS;
        if (answer[ANSWER_SAVE] == AGREES) {
            l22c_format_name(path, "netsaves\\%s.sid", save);
            answer[ANSWER_SAVE] = W2D_CALL(w2d_l22_c_fileExists)(path);
            if (answer[ANSWER_SAVE] == AGREES) {
                file = W2D_CALL(w2d_l22_c_fileOpen)(path, L22C_OPEN_READ);
                if (file >= 0) {
                    W2D_CALL(w2d_l22_c_fileRead)(file, frame + ANSWER + 2 * ANSWER_SIDE, 2);
                    W2D_CALL(w2d_l22_c_fileClose)(file);
                    answer[ANSWER_SIDE] = l22c_rd16(frame, ANSWER + 2 * ANSWER_SIDE);
                } else {
                    answer[ANSWER_SAVE] = 0;
                }
            }
        }
    }
    for (int k = 0; k < ANSWER_WORDS; ++k)
        l22c_wr16(frame, ANSWER + 2 * k, answer[k]);
    W2D_CALL(w2d_l22_c_sendData)(L22C_SEND_ANSWER, frame + ANSWER, 2 * ANSWER_WORDS);
}

/* 2.2.4 b9e0:09ae: the host's dialog takes one player's answer, shows its icons (table ds:0x2fb2 by answer) in the
   player's row and, once every player answered, the verdict. */
void w2d_recordNetworkCheckReply(int16_t player, const int16_t *reply, uint8_t *check, const int16_t *icons)
{
    static const int16_t column[2][5] = {{0x73, 0xa5, 0xd7, 0x109, 0x13b}, {0x9b, 0xc3, 0xeb, 0x113, 0x13b}};
    const int saved = check[L22C_SAVED_GAME] != 0;
    const int16_t y = (int16_t)(player * 0x19 + 0xb0);

    ++check[L22C_ANSWERS];
    if (check[L22C_ALL_AGREE])
        check[L22C_ALL_AGREE] = reply[ANSWER_SCENARIO] == AGREES && reply[ANSWER_ARMY] == AGREES &&
                                reply[ANSWER_CITY] == AGREES && reply[ANSWER_SHIELD] == AGREES &&
                                reply[ANSWER_TERRAIN] == AGREES;
    if (check[L22C_ALL_AGREE] && saved) {
        uint8_t *seen = check + L22C_SEEN + reply[ANSWER_SIDE];
        check[L22C_ALL_AGREE] = reply[ANSWER_SAVE] == AGREES;
        if (check[L22C_ALL_AGREE] && *seen == 1) {
            check[L22C_ALL_AGREE] = 0;
            check[L22C_SIDES_AGREE] = 0;
        } else {
            *seen = 1;
        }
    }
    if (saved)
        W2D_CALL(w2d_l22_c_trans)(0x2c, icons[reply[ANSWER_SAVE]], 0x20, 0x20, 0x18, 0x73, y);
    for (int k = ANSWER_SCENARIO; k <= ANSWER_TERRAIN; ++k)
        W2D_CALL(w2d_l22_c_trans)(0x2c, icons[reply[k]], 0x20, 0x20, 0x18, column[saved][k], y);

    if (check[L22C_ANSWERS] < W2D_CALL(w2d_l22_c_playerCount)())
        return;
    const int agree = check[L22C_ALL_AGREE] != 0;
    uint32_t first;
    if (saved) {
        if (!check[L22C_SIDES_AGREE])
            W2D_CALL(w2d_l22_c_setStrv)(0x10, L22C_DATA(0x3138));
        first = agree ? L22C_DATA(0x3148) : L22C_DATA(0x3156);
    } else {
        first = agree ? L22C_DATA(0x3167) : L22C_DATA(0x3174);
    }
    W2D_CALL(w2d_l22_c_setStrv)(0x11, first);
    W2D_CALL(w2d_l22_c_setStrv)(0x12, agree ? L22C_DATA(0x3184) : L22C_DATA(0x3191));
    if (W2D_CALL(w2d_l22_c_myNumber)() == 0) {
        W2D_CALL(w2d_l22_c_setButton)(1, agree ? 0 : 2);
        W2D_CALL(w2d_l22_c_setButton)(2, 0);
        W2D_CALL(w2d_l22_c_refresh)();
    }
}
