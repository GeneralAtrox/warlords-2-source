#include "dlane21_api.h"
#include "block_hooks.h"
#include "dlane21_calls.h"
#include <string.h>

/* DOS records use little-endian, often unaligned fields. */
#define W(p, off) (*(uint16_t *)(void *)(&(p)[off]))
#define S(p, off) ((int16_t)W(p, off))
#define D(p, off) (*(uint32_t *)(void *)(&(p)[off]))
#define LO(x) ((uint16_t)(x))
#define HI(x) ((uint16_t)((uint32_t)(x) >> 16))
#include "dlane7_api.h"

/* 7ee9:0000  Read text group 45, prompt only during play and fade out before broadcasting. */
void w2d_confirmGameExit(uint16_t *file, uint8_t *network, uint16_t *calls)
{
    w2d_l21_lookupPromptLong(calls, 1, *file, 45, 0);
    if (*network) {
        for (int i = 4; i > 0; --i)
            w2d_l21_lookupPromptLong(calls, 1, *file, 45, LO(i));
        if (!w2d_l21_confirm(calls, 2, 0xfdae, 0xb200, 0, 0xcf00, 0, 0xcf00, 0, 0xcf00, 0, 0xcf00))
            return;
    }
    w2d_l21_endScreen(calls, 3, 4);
    w2d_l21_fadeOut(calls, 4);
    w2d_l21_pauseMusic(calls, 5, 0, 4000);
    w2d_l21_announceExit(calls, 6);
}

/* 7ee9:00a8  Read text group 46 in descending order and broadcast only on confirmation. */
void w2d_confirmNetworkAction(uint16_t *file, uint16_t *calls)
{
    for (int i = 4; i >= 0; --i)
        w2d_l21_lookupPromptLong(calls, 1, *file, 46, LO(i));
    if (w2d_l21_confirm(calls, 2, 0, 0xcf00, 0, 0xcf00, 0, 0xcf00, 0, 0xcf00, 0, 0xcf00))
        w2d_l21_announceAction(calls, 3);
}

/* 7ee9:0118  Release the map and 1000 army records in ascending order before restoring startup. */
void w2d_returnToStartup(uint8_t *network, uint16_t *calls)
{
    w2d_l21_closeBoard(calls, 1);
    w2d_l21_releaseMap(calls, 2);
    for (int i = 0; i < 1000; ++i)
        w2d_l21_resetArmy(calls, 3, LO(0x8880 + 22 * i), 0x2dc1);
    w2d_l21_freeWorld(calls, 4);
    w2d_l21_invalidateMap(calls, 5);
    w2d_l21_resetDisplay(calls, 6);
    w2d_l21_closeView(calls, 7);
    w2d_l21_clearOverlay(calls, 8);
    *network = 0;
    w2d_l21_freeScenario(calls, 9);
    w2d_l21_startup(calls, 10, 1);
    w2d_l21_resetSound(calls, 11);
    w2d_l21_clearTurn(calls, 12);
}

/* 7ee9:0183  War3/Loadgm.cpp:54. Rebuild the index, select a folder, and run the picker only for a valid file. */
void w2d_openLoadBrowser(uint16_t choice, uint8_t *remote, uint16_t *mode, uint8_t *current, uint8_t *folder, uint8_t *selection, uint16_t *file, uint16_t *calls)
{
    w2d_l21_cursor(calls, 1, 14);
    w2d_l21_reindex(calls, 2);
    *mode = choice;
    strcpy((char *)selection, (char *)current);
    strcpy((char *)folder, *remote ? "netsaves" : (choice ? "email" : "saves"));
    *file = w2d_l21_saveIndex(calls, 3, choice);
    if ((int16_t)*file >= 0) {
        w2d_l21_pickSave(calls, 4, 0x66, 0x437d, 0x61, 0x437d, 0x127e, 0x4573);
        w2d_l21_closeIndex(calls, 5, *file);
    }
}

/* 7ee9:0214  Read a ten-byte slot, copy its name and mark a case-insensitive match. */
uint8_t w2d_readLoadChoice(uint8_t *name, uint8_t *selected, uint16_t *file, uint8_t *current, uint16_t *calls)
{
    uint8_t ok = (uint8_t)w2d_l21_readChoice(calls, 1, *file);
    if (ok) {
        const char *item = (const char *)&calls[60];
        strcpy((char *)name, item);
        *selected = (uint8_t)(_stricmp(item, (char *)current) == 0);
    }
    return ok;
}

/* 7ee9:0270  Ignore cancellation. Read the one-based name, then dispatch network or local load. */
void w2d_loadChoice(int16_t index, uint8_t *remote, uint16_t *mode, uint16_t *calls)
{
    if (index >= 0) {
        w2d_l21_fetchName(calls, 1, LO(index + 1), 0xfdea, 0xb200, *mode);
        if (*remote)
            w2d_l21_networkLoad(calls, 2, 0xfdf4, 0xb200);
        else
            w2d_l21_loadByName(calls, 3, 0xfdf4, 0xb200);
    }
}

/* 7ee9:02ca  War3/Loadgm.cpp:363 and War3/Netchos.cpp:417 give network context. Restore side mapping, visibility and turn state. */
void w2d_loadByName(uint8_t *name, uint8_t *remote, uint8_t *folder, uint16_t *active, uint16_t *side, uint16_t *hidden, uint16_t *text, uint16_t *pageHandle, uint8_t *board, uint8_t *current, uint8_t *owners, uint8_t *control, uint8_t *local, uint8_t *playing, uint8_t *loading, uint8_t *visibility, uint16_t *resume, uint16_t *calls)
{
    if (*remote)
        strcpy((char *)folder, "netsaves");
    *control = *local = *playing = *loading = 1;
    if (!w2d_l21_loadBody(calls, 1, 16, 0xc500))
        return;
    *loading = 0;
    *side = *active;
    w2d_l21_resetSound(calls, 2);
    w2d_l21_initPanel(calls, 3);
    w2d_l21_initBoard(calls, 4);
    w2d_l21_prepareUnits(calls, 5);
    w2d_l21_prepareSites(calls, 6);
    w2d_l21_prepareCities(calls, 7);
    w2d_l21_selectSide(calls, 8, *active);
    w2d_l21_freeWorld(calls, 9);
    if (*remote) {
        for (int i = 0; i < 8; ++i)
            owners[20 * i] = 255;
        w2d_l21_formatIndex(calls, 10, 0x1291, 0x4573, 16, 0xc500);
        uint16_t file = w2d_l21_openIndex(calls, 11, 0x8001);
        if ((int16_t)file < 0) {
            *side = 0xffff;
        } else {
            w2d_l21_readSide(calls, 12, file);
            w2d_l21_closeIndex(calls, 13, file);
            *side = calls[60];
            owners[20 * *side] = (uint8_t)w2d_l21_myNumber(calls, 14);
            w2d_l21_announceSide(calls, 15, *side);
            for (int i = 0; i < 4; ++i)
                w2d_l21_pumpEvents(calls, 16);
            if (*hidden)
                w2d_l21_mapPage(calls, 17, *pageHandle);
            for (int i = 0; i < 156 * 112; ++i) {
                int seen = !*hidden || (visibility[i] & (1 << *side));
                board[i] = (uint8_t)((board[i] & 127) | (seen ? 128 : 0));
            }
        }
        *control = *local = (uint8_t)(owners[20 * *active] == w2d_l21_myNumber(calls, 14));
    }
    w2d_l21_setView(calls, 18, *active, 1);
    w2d_l21_initMap(calls, 19, 0);
    w2d_l21_updateTurn(calls, 20, 1, 0);
    w2d_l21_updateTurn(calls, 20, 0, 0);
    uint32_t label = w2d_l21_lookupPromptLong(calls, 21, *text, 48, 1);
    w2d_l21_formatIndex(calls, 10, LO(label), HI(label), LO(*active * 20), 0x3ba8);
    w2d_l21_refreshView(calls, 22);
    w2d_l21_refreshMenus(calls, 23);
    w2d_l21_refreshBoard(calls, 24);
    if (!*resume) {
        if (*local)
            w2d_l21_message(calls, 25, 0xfda4, 0xb200, 0, 0);
        w2d_l21_resetMap(calls, 26);
        w2d_l21_openMap(calls, 27, 1, 1, 0, 0);
        w2d_l21_showView(calls, 28);
        w2d_l21_initOrders(calls, 29);
        w2d_l21_shadow(calls, 30);
    }
    w2d_l21_freeScenario(calls, 31);
    w2d_l21_startMusic(calls, 32, 1);
    strcpy((char *)current, (char *)name);
    if (*resume)
        w2d_l21_startTurn(calls, 33, *active);
}

/* 7ee9:05d8  Read the DOS version, board, visibility, two length-prefixed resources, orders and optional 16 KiB block. */
uint8_t w2d_loadGameBlocks(uint32_t name, uint8_t *remote, uint16_t *revision, uint8_t *network, uint16_t *text, uint16_t *files, uint8_t *armies, uint16_t *active, uint16_t *hidden, uint16_t *pageHandle, uint32_t *fog, uint32_t *buffer, uint8_t *history, uint16_t *ready, uint8_t *alternate, uint16_t *calls)
{
    w2d_l21_rememberName(calls, 1, *alternate || !*network ? 0x12a1 : 0x9be7, 0x4573);
    w2d_l21_invalidateMap(calls, 2);
    w2d_l21_resetDisplay(calls, 3);
    for (int i = 0; i < 10; ++i) {
        armies[22 * i + 5] = 15;
        D(armies, 22 * i) = 0xffffffffu;
    }
    memset(history, 0, 40);
    w2d_l21_openDialog(calls, 4, 37, 0x2f, 0x44c8, 0x34, 0x44c8, 0x20, 0x44c8, 0x25, 0x44c8, 0x2a, 0x44c8);
    for (int i = 4; i >= 1; --i)
        w2d_l21_lookupPromptLong(calls, 5, *text, 134, LO(i));
    w2d_l21_loadingText(calls, 6, 0x12a2, 0x4573);
    w2d_l21_progressOpen(calls, 7);
    w2d_l21_progress(calls, 8, 0);
    w2d_l21_clearOverlay(calls, 9);
    w2d_l21_progress(calls, 8, 10);
    w2d_l21_formatLoad(calls, 10, 0x12a5, 0x4573, 0x822e, 0x4573, LO(name), HI(name));
    uint16_t file = w2d_l21_openIndex(calls, 11, 0x8001);
    if ((int16_t)file < 0) {
        w2d_l21_closeDialog(calls, 12);
        w2d_l21_message(calls, 13, 0x130f, 0x4573, 0, 0);
        return 0;
    }
    if (*remote)
        w2d_l21_readBlock(calls, 14, file, 0xfdf8, 0xb200, 2);
    w2d_l21_readBlock(calls, 14, file, 0xfdf8, 0xb200, 2);
    if (calls[80] > 1) {
        w2d_l21_closeDialog(calls, 12);
        w2d_l21_message(calls, 13, 0x12af, 0x4573, 0x12e0, 0x4573);
        return 0;
    }
    *revision = calls[80];
    w2d_l21_readBlock(calls, 14, file, 0x9ba3, 0x4573, 84);
    w2d_l21_readBlock(calls, 14, file, 0, 0x3ba8, 0x2ee3);
    w2d_l21_progress(calls, 8, 20);
    w2d_l21_readBlock(calls, 14, file, 0, 0x2dc1, 0xde70);
    w2d_l21_readBlock(calls, 14, file, 0, 0x297d, 0x4440);
    w2d_l21_progress(calls, 8, 30);
    w2d_l21_mapPage(calls, 15, *pageHandle);
    w2d_l21_readBlock(calls, 14, file, LO(*fog), HI(*fog), 0x4440);
    w2d_l21_progress(calls, 8, 40);
    uint8_t *storage = w2c_blockAlloc(65536);
    uint16_t scratch = w2d_l21_allocate(calls, 16);
    for (int i = 0; i < 2; ++i) {
        w2d_l21_readBlock(calls, 14, file, 0xfdf4, 0xb200, 4);
        w2d_l21_mapPage(calls, 15, scratch);
        w2d_l21_readBlock(calls, 14, file, LO(*buffer), HI(*buffer), calls[82]);
        w2d_l21_lookupPromptLong(calls, 5, *files, i ? 6 : 29, 0);
        uint16_t out = w2d_l21_openIndex(calls, 11, 0x8302);
        w2d_l21_mapPage(calls, 15, scratch);
        w2d_l21_writeData(calls, 17, out, LO(*buffer), HI(*buffer), calls[82]);
        w2d_l21_closeIndex(calls, 18, out);
        w2d_l21_progress(calls, 8, i ? 60 : 50);
    }
    w2d_l21_releasePage(calls, 19, scratch);
    w2c_blockFree(storage);
    *ready = 1;
    w2d_l21_readOrders(calls, 20, file);
    w2d_l21_progress(calls, 8, 70);
    if (*revision) {
        uint32_t data = w2d_l21_auxLong(calls, 21);
        w2d_l21_readBlock(calls, 14, file, 0xfdf8, 0xb200, 2);
        if (calls[80] && data)
            w2d_l21_readBlock(calls, 14, file, LO(data), HI(data), 0x4000);
    }
    w2d_l21_closeIndex(calls, 18, file);
    w2d_l21_progress(calls, 8, 80);
    w2d_l21_loadPictures(calls, 22);
    w2d_l21_loadBanners(calls, 23);
    if (*hidden)
        w2d_l21_applyFog(calls, 24, *active);
    w2d_l21_progress(calls, 8, 90);
    w2d_l21_redrawMap(calls, 25);
    w2d_l21_redrawStatus(calls, 26);
    w2d_l21_progress(calls, 8, 100);
    w2d_l21_closeDialog(calls, 12);
    return 1;
}

/* 7ee9:0a0c  War3/Saveas.cpp:308. Use named save if available, prompt otherwise. Remember remote mode. */
void w2d_fastSave(uint16_t mode, uint8_t *remote, uint8_t *folder, uint16_t *savedMode, uint8_t *current, uint16_t *calls)
{
    strcpy((char *)folder, *remote ? "netsaves" : "saves");
    if (*remote)
        *savedMode = mode;
    if (!*current)
        w2d_l21_saveAs(calls, 1);
    else
        w2d_l21_saveByName(calls, 2, 0x823a, 0x4573);
}

/* 7ee9:0a5a  Remember one-based side before writing the supplied name. */
void w2d_saveForNextSide(uint32_t name, uint8_t *folder, uint16_t *active, uint16_t *next, uint16_t *calls)
{
    *next = LO(*active + 1);
    strcpy((char *)folder, "email");
    w2d_l21_saveByName(calls, 1, LO(name), HI(name));
}

/* 7ee9:0a90  War3/Saveas.cpp:51. Prompt for eight characters, lowercase, and ask before replacing a different existing file. */
void w2d_promptSaveAs(uint8_t *remote, uint8_t *folder, uint8_t *current, uint16_t *calls)
{
    strcpy((char *)folder, *remote ? "netsaves" : "saves");
    if (!w2d_l21_editName(calls, 1, 0x1357, 0x4573, 0x135f, 0x4573, 0x1375, 0x4573, W(current, 0)))
        return;
    if (w2d_l21_nameChanged(calls, 2) && (w2d_l21_savePath(calls, 3, 0x1383, 0x4573), w2d_l21_fileExists(calls, 4, 0x99ee, 0x4573))) {
        if (!w2d_l21_confirm(calls, 5, 0x138d, 0x4573, 0x1399, 0x4573, 0x13ad, 0x4573, 0xfdec, 0xb200, 0x13c2, 0x4573))
            return;
    }
    w2d_l21_saveByName(calls, 6, 0xfdec, 0xb200);
}

static void w2d_l21_payload(uint16_t *calls, const void *data, uint16_t n)
{
    memcpy((uint8_t *)calls + calls[0], data, n);
    calls[0] += n;
}

/* 7ee9:0b73  Save names end at a space, backslash or dot. Mask map bit 7, save network side controls temporarily and write SID separately. */
void w2d_writeGameBlocks(uint8_t *name, uint8_t *remote, uint8_t *saveState, uint8_t *armies, uint16_t *revision, uint16_t *pageHandle, uint32_t *fog, uint32_t *buffer, uint8_t *board, uint16_t *side, uint8_t *current, uint16_t *files, uint16_t *calls)
{
    for (int i = 0; i < 8; ++i) {
        if (name[i] == ' ' || name[i] == 92 || name[i] == '.') {
            name[i] = 0;
            break;
        }
    }
    if (!name[0]) {
        w2d_l21_message(calls, 1, 0x13dd, 0x4573, 0x1400, 0x4573);
        return;
    }
    w2d_l21_createFolder(calls, 2, 0x822e, 0x4573);
    w2d_l21_buildSavePath(calls, 3, 0x99ee, 0x4573, 0x141c, 0x4573);
    if (*remote) {
        w2d_l21_freeWorld(calls, 4);
        for (int i = S(saveState, 0x181) - 1; i >= 0; --i) {
            uint8_t *a = &armies[22 * i];
            if (a[5] == saveState[0x110]) {
                W(a, 12) &= 0xfdff;
                if (W(a, 18) == W(a, 0) && W(a, 20) == W(a, 2))
                    D(a, 18) = 0xffffffffu;
            }
        }
    }
    uint16_t file = w2d_l21_openSave(calls, 5, 0x99ee, 0x4573, 0x8302);
    if ((int16_t)file < 0) {
        w2d_l21_message(calls, 1, 0x1426, 0x4573, 0x99ee, 0x4573);
    } else {
        w2d_l21_cursor(calls, 6, 14);
        if (*remote)
            w2d_l21_writeSave(calls, 7, file, 0x822c, 0x4573, 2);
        strcpy((char *)current, (char *)name);
        w2d_l21_writeSave(calls, 7, file, 0xfdfc, 0xb200, 2);
        w2d_l21_payload(calls, revision, 2);
        w2d_l21_writeSave(calls, 7, file, 0x9ba3, 0x4573, 84);
        uint16_t controls[8];
        if (*remote) {
            memcpy(controls, &saveState[0x147], 16);
            for (int i = 0; i < 8; ++i)
                W(saveState, 0x147 + 2 * i) = 1;
        }
        w2d_l21_writeSave(calls, 7, file, 0, 0x3ba8, 0x2ee3);
        w2d_l21_payload(calls, &saveState[0x147], 16);
        if (*remote)
            memcpy(&saveState[0x147], controls, 16);
        w2d_l21_writeSave(calls, 7, file, 0, 0x2dc1, 0xde70);
        for (int y = 0; y < 156; ++y) {
            uint8_t row[112];
            for (int x = 0; x < 112; ++x)
                row[x] = board[112 * y + x] & 127;
            w2d_l21_writeSave(calls, 7, file, 0xfd78, 0xb200, 112);
            w2d_l21_payload(calls, row, 112);
        }
        w2d_l21_mapPage(calls, 8, *pageHandle);
        w2d_l21_writeSave(calls, 7, file, LO(*fog), HI(*fog), 0x4440);
        uint8_t *storage = w2c_blockAlloc(65536);
        uint16_t scratch = w2d_l21_allocate(calls, 9);
        for (int i = 0; i < 2; ++i) {
            uint32_t path = w2d_l21_lookupPromptLong(calls, 10, *files, i ? 6 : 29, 0);
            uint16_t input = w2d_l21_openSave(calls, 5, LO(path), HI(path), 0x8001);
            uint32_t n = 0;
            if (!i || (int16_t)input >= 0)
                n = w2d_l21_lengthLong(calls, 11, input);
            if (!i) {
                w2d_l21_mapPage(calls, 8, scratch);
                w2d_l21_readData(calls, 12, input, LO(*buffer), HI(*buffer), LO(n));
            }
            w2d_l21_writeSave(calls, 7, file, 0xfdf4, 0xb200, 4);
            w2d_l21_payload(calls, &n, 4);
            if (i && (int16_t)input < 0)
                continue;
            if (i) {
                w2d_l21_mapPage(calls, 8, scratch);
                w2d_l21_readData(calls, 12, input, LO(*buffer), HI(*buffer), LO(n));
            }
            w2d_l21_mapPage(calls, 8, scratch);
            w2d_l21_writeSave(calls, 7, file, LO(*buffer), HI(*buffer), LO(n));
            w2d_l21_closeIndex(calls, 13, input);
        }
        w2d_l21_releasePage(calls, 14, scratch);
        w2c_blockFree(storage);
        w2d_l21_saveOrders(calls, 15, file);
        uint32_t data = w2d_l21_auxLong(calls, 16);
        uint16_t present = data != 0;
        w2d_l21_writeSave(calls, 7, file, 0xfdfc, 0xb200, 2);
        w2d_l21_payload(calls, &present, 2);
        if (data)
            w2d_l21_writeSave(calls, 7, file, LO(data), HI(data), 0x4000);
        w2d_l21_closeIndex(calls, 13, file);
        w2d_l21_reindex(calls, 17);
    }
    if (*remote) {
        w2d_l21_buildSavePath(calls, 3, 0x99ee, 0x4573, 0x1444, 0x4573);
        file = w2d_l21_openSave(calls, 5, 0x99ee, 0x4573, 0x8302);
        if ((int16_t)file < 0) {
            w2d_l21_message(calls, 1, 0x1454, 0x4573, 0x99ee, 0x4573);
        } else {
            w2d_l21_writeSave(calls, 7, file, 0xfde8, 0xb200, 2);
            w2d_l21_payload(calls, side, 2);
            w2d_l21_closeIndex(calls, 13, file);
        }
    }
}
