/* Native read-only backing for SAGE's 16-bit file handles. Catalog rows
   keep their DOS layout. A token into rows[] replaces a DOS string pointer. */
#include "dlane_fe.h"
#include "dlane4_calls.h"
#include "dlane4_file.h"
#include "dlane6_ui.h"
#include "saved_player.h"
#include <string.h>

static FILE *handles[4];
static const uint8_t mounted = 1;
static uint8_t path[32];
static int16_t picker_fd;
static uint32_t target;
static const char *const catalogs[] = {"ARMYSET", "CITYSET", "SHIELDS", "TERRAIN", "SCENARIO"};

int16_t w2d_l4_f_open(const uint8_t *name, int16_t mode, int16_t permissions)
{
    (void)permissions;
    if ((uint16_t)mode != 0x8001) return -1;
    for (int16_t i = 0; i < 4; ++i) {
        if (handles[i]) continue;
        handles[i] = w2d_openGameAsset(fe.root, "DATA", "", (const char *)name, ".ALL");
        return handles[i] ? i : -1;
    }
    return -1;
}

int16_t w2d_l4_f_read(int16_t fd, uint8_t *out, uint16_t size)
{
    if ((unsigned)fd >= 4 || !handles[fd]) return 0;
    size_t n = fread(out, 1, size, handles[fd]);
    if (ferror(handles[fd]) || (n && n != size)) fe.failed = 1;
    return n == size ? (int16_t)n : 0;
}

void w2d_l4_f_close(int16_t fd)
{
    if ((unsigned)fd < 4 && handles[fd]) {
        fclose(handles[fd]);
        handles[fd] = NULL;
    }
}

void w2d_l10_formatPath(uint8_t *out, uint32_t format, uint32_t suffix)
{
    (void)suffix;
    int kind;
    switch ((uint16_t)format) {
    case 0x1527: case 0x153f: kind = ARMY_SET; break;
    case 0x161d: case 0x1635: kind = CITY_SET; break;
    case 0x1919: case 0x1931: kind = SHIELD_SET; break;
    case 0x19ff: case 0x1a40: kind = TERRAIN_SET; break;
    default: kind = SET_COUNT; break;
    }
    strcpy((char *)out, catalogs[kind]);
}

int16_t w2d_l10_openFile(uint8_t *name, uint16_t mode) { return w2d_xFileOpen(name, (int16_t)mode); }
void w2d_l10_closeFile(int16_t fd) { w2d_xFileClose(fd); }
int16_t w2d_l10_readFile(int16_t fd, uint8_t *out, uint16_t size)
{
    int16_t n = w2d_xFileRead(fd, out, size);
    if (n == 30) out[9] = out[29] = 0;
    return n;
}

#define CATALOG(Name) \
int16_t w2d_l10_open##Name(void) { return w2d_open##Name##Index(&mounted, path); } \
uint8_t w2d_l10_next##Name(int16_t fd, uint8_t *row) { return (uint8_t)w2d_next##Name##Index(fd, row); } \
uint8_t w2d_l10_read##Name(int16_t i, uint8_t *row) { return w2d_read##Name##Index(i, row, &mounted, path); }

CATALOG(Army)
CATALOG(City)
CATALOG(Shield)
CATALOG(Terrain)
CATALOG(Scenario)

uint8_t w2d_l10_readDefault(int16_t index, uint8_t *record)
{
    return w2d_readStartupIndex(index, record, &mounted, path);
}

int16_t w2d_l10_compareNames(uint8_t *a, uint8_t *b)
{
    return (int16_t)_strnicmp((char *)a, (char *)b, 8);
}
void w2d_l10_copyName(uint8_t *dest, uint8_t *src) { strcpy((char *)dest, (char *)src); }

void w2d_l6_clean(int16_t id) { (void)id; fe.rows[0][0] = 0; }
void w2d_l6_append(int16_t id, uint32_t token)
{
    (void)id;
    if (token != (unsigned)fe.box[25] + 1) fe.failed = 1;
}
void w2d_l6_value(int16_t id, int16_t row) { (void)id; (void)row; fe.redraw = 1; }
void w2d_l6_scroll(int16_t id, int16_t row) { w2d_setListboxTop(id, row, &fe.boxes, fe.box); }

void w2d_l10_resetList(int16_t id)
{
    fe.boxes = 1;
    fe.box[0] = id;
    fe.box[7] = FE_VISIBLE;
    w2d_xResetListboxData(id, &fe.boxes, fe.box);
}

void w2d_l10_append(int16_t id, uint8_t *row)
{
    int n = fe.box[25];
    if (n >= FE_ROWS) { fe.failed = 1; return; }
    snprintf(fe.rows[n], sizeof(fe.rows[n]), "%.20s", (char *)row);
    w2d_xAddListboxData_NoUpdate(id, (uint32_t)n + 1, &fe.boxes, fe.box);
}

void w2d_l10_finishList(int16_t id, uint32_t text)
{
    (void)id; (void)text;
    if (!fe.box[25]) fe.failed = 1;
}

void w2d_l10_selection(int16_t id, int16_t row)
{
    w2d_xSetListboxSelection(id, row, &fe.boxes, fe.box);
    w2d_showListboxPosition(id, row, &fe.boxes, fe.box);
}
void w2d_l10_top(int16_t id, int16_t row) { w2d_setListboxTop(id, row, &fe.boxes, fe.box); }
void w2d_l10_select(int16_t row)
{
    w2d_l10_selection(1, row);
    if (fe.page == FE_SCENARIO) w2d_selectScenarioRow(row, &fe.index);
    else fe.index = row;
}
void w2d_l10_stats(void)
{
    uint8_t text[16];
    w2d_drawScenarioStats(&fe.index, fe.record, text);
}
void w2d_l10_formatNumber(uint8_t *text, uint32_t format, int16_t n)
{
    (void)format;
    snprintf((char *)text, 16, "%d", n);
}
void w2d_l10_setText(int16_t id, uint8_t *text)
{
    if (id >= 1 && id <= 5)
        snprintf(fe.stats[id-1], 33, "%.*s", id == 1 ? 20 : 32, (char *)text);
}

void w2d_l10_newscen(void) { w2d_openNewscen(&fe.index, fe.record, fe.current + 20); }
void w2d_l10_accept(void) { w2d_acceptScenarioRow(&fe.index, &fe.network, fe.record, NULL); }
void w2d_l10_change(int16_t row) { w2d_changeScenario(row, fe.record, fe.current, &fe.network); }
void w2d_l10_startup(int16_t fresh) { (void)fresh; fe.page = FE_START; }
void w2d_l10_close(void) { fe.page = FE_START; }
void w2d_l10_message(uint32_t text, uint32_t caption) { (void)text; (void)caption; fe.failed = 1; }
void w2d_l10_announce(uint8_t *row, int16_t a, int16_t b) { (void)row; (void)a; (void)b; fe.failed = 1; }
void w2d_l10_dialog(int16_t id, uint32_t phase, uint32_t draw, uint32_t event, uint32_t legal, uint32_t cursor)
{
    (void)phase; (void)draw; (void)event; (void)legal; (void)cursor;
    if (id == 2) fe.page = FE_SCENARIO;
}

void fe_list(int id)
{
    int row = fe.index;
    if (id >= 100 && id < 100 + FE_VISIBLE) row = fe.box[21] + id - 100;
    else if (id == 3 || id == 4) row += id == 3 ? -1 : 1;
    else if (id == 5 || id == 6) row += id == 5 ? -FE_VISIBLE : FE_VISIBLE;
    if (row < 0) row = 0;
    if (row >= fe.box[25]) row = fe.box[25] - 1;
    if (fe.page == FE_SETS) {
        if (id == 1 || id == 2) fe_choose(id == 1);
        else w2d_l10_select((int16_t)row);
    } else {
        int16_t event[] = {id == 1 || id == 2 ? 9 : 16, (int16_t)id, 0, (int16_t)row};
        w2d_newscenEvent(event);
    }
}

/* The original choose call presents a modal list. Materialise its rows
   before the callback returns and the enumerator closes. Selection reopens
   the index by row, so no file stays open while waiting for input. */
void w2d_l10_choose(uint32_t row, uint32_t select, uint32_t title)
{
    (void)row; (void)select; (void)title;
    uint8_t label[32], selected, record[30], *set = (uint8_t *)fe.sets[fe.kind];
    w2d_l10_resetList(1);
    fe.index = 0;
    for (;;) {
        uint8_t found;
        switch (fe.kind) {
        case ARMY_SET: found = w2d_listArmySet(label, &selected, record, &picker_fd, set); break;
        case CITY_SET: found = w2d_listCitySet(label, &selected, record, &picker_fd, set); break;
        case SHIELD_SET: found = w2d_listShieldSet(label, &selected, record, &picker_fd, set); break;
        default: found = w2d_listTerrainSet(label, &selected, record, &picker_fd, set); break;
        }
        if (!found || fe.failed) break;
        if (selected) fe.index = fe.box[25];
        w2d_l10_append(1, label);
    }
    w2d_l10_finishList(1, 0);
    w2d_l10_selection(1, fe.index);
    fe.page = FE_SETS;
}

void fe_sets(int kind)
{
    fe.kind = kind;
    uint32_t token = (uint32_t)kind + 1;
    switch (kind) {
    case ARMY_SET: w2d_chooseArmySet(token, &target, &picker_fd); break;
    case CITY_SET: w2d_chooseCitySet(token, &target, &picker_fd); break;
    case SHIELD_SET: w2d_chooseShieldSet(token, &target, &picker_fd); break;
    case TERRAIN_SET: w2d_chooseTerrainSet(token, &target, &picker_fd); break;
    }
    if (picker_fd < 0) fe.failed = 1;
}

void fe_choose(int accept)
{
    if (accept) {
        uint8_t record[30] = {0}, name[10], code[10];
        switch (target - 1) {
        case ARMY_SET: w2d_selectArmySet(fe.index, record, name, code); break;
        case CITY_SET: w2d_selectCitySet(fe.index, record, name, code); break;
        case SHIELD_SET: w2d_selectShieldSet(fe.index, record, name, code); break;
        case TERRAIN_SET: w2d_selectTerrainSet(fe.index, record, name, code); break;
        default: fe.failed = 1; return;
        }
        if (!w2d_assetDirectoryName(fe.sets[fe.kind], (char *)code, 9)) fe.failed = 1;
    }
    fe.page = FE_SETUP;
}

int fe_readSetDefaults(void)
{
    W2DScenario *s = &fe.scenario;
    strcpy(fe.sets[ARMY_SET], s->army_set);
    strcpy(fe.sets[TERRAIN_SET], s->terrain);
    for (int k = CITY_SET; k <= SHIELD_SET; ++k) {
        const char *name = k == CITY_SET ? "CITYNAME" : "SHLDNAME";
        FILE *f = w2d_openGameAsset(fe.root, "SCENARIO", s->prefix, name, ".DAT");
        if (!f) f = w2d_openGameAsset(fe.root, "TERRAIN", s->terrain, name, ".DAT");
        if (!w2d_readAssetSetName(f, fe.sets[k], 8)) strcpy(fe.sets[k], "ERYTHEA");
    }
    return 1;
}

int fe_installArmy(void)
{
    W2DScenario *s = &fe.scenario;
    char *code = fe.sets[ARMY_SET];
    if (!strcmp(code, s->army_set)) return 1;
    FILE *f = w2d_openGameAsset(fe.root, "ARMY", code, code, ".DAT");
    if (!f) return 0;
    uint8_t replacement[29][62];
    int ok = fread(replacement, 1, sizeof(replacement), f) == sizeof(replacement);
    fclose(f);
    if (!ok) return 0;
    unsigned seen = 0;
    for (int i = 0; i < 29; ++i) {
        int id = w2d_savedWord(replacement[i]);
        if ((unsigned)id >= 29 || (seen & (1u << id))) return 0;
        seen |= 1u << id;
    }
    /* Carry the existing priorities by position in each set's combat
       order. The hero (5) has a separate priority and can move rows. */
    for (int side = 0; side < 9; ++side) {
        uint8_t *grades = s->state + 0x60b + side*29, old[29];
        memcpy(old, grades, sizeof(old));
        for (int i = 0, j = 0; i < 29; ++i) {
            int id = w2d_savedWord(replacement[i]);
            if (id == 5) continue;
            if (w2d_savedWord(s->units[j]) == 5) ++j;
            grades[id] = old[w2d_savedWord(s->units[j++])];
        }
    }
    memcpy(s->units, replacement, sizeof(replacement));
    strcpy(s->army_set, code);
    return 1;
}
