#include "ui_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void w2c_installPath(char *out, size_t size, const char *install, const char *relative)
{
    snprintf(out, size, "%s/%s", install, relative);
    for (char *p = out + strlen(install); *p; ++p)
        if (*p == '\\') *p = '/';
}

static uint8_t *read_file(const char *install, const char *relative, size_t *size)
{
    char path[600];
    w2c_installPath(path, sizeof(path), install, relative);
    FILE *f = fopen(path, "rb");
    uint8_t *data = NULL;
    long n = 0;
    if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) &&
        (data = malloc((size_t)n + 1)) != NULL) {
        if (fread(data, 1, (size_t)n, f) != (size_t)n) {
            free(data);
            data = NULL;
        } else data[n] = 0;
    }
    if (f) fclose(f);
    *size = data ? (size_t)n : 0;
    return data;
}

static int u16(const uint8_t *p) { return p[0] | p[1] << 8; }
static int s16(const uint8_t *p) { return (int16_t)(p[0] | p[1] << 8); }

int w2c_loadStrings(W2cStrings *table, const char *install, const char *name)
{
    char relative[64];
    snprintf(relative, sizeof(relative), "DATA/%s", name);
    table->data = read_file(install, relative, &table->size);
    return table->data != NULL && table->size >= 4;
}

void w2c_freeStrings(W2cStrings *table)
{
    free(table->data);
    memset(table, 0, sizeof(*table));
}

const char *w2c_string(const W2cStrings *t, int group, int index)
{
    if (!t->data || group < 0 || index < 0) return NULL;
    /* The header ends where the first group's offsets begin. */
    size_t groups = (size_t)u16(t->data) / 4;
    if ((size_t)group >= groups || (size_t)group * 4 + 4 > t->size) return NULL;
    size_t at = (size_t)u16(t->data + 4 * group);
    int count = u16(t->data + 4 * group + 2);
    if (index >= count || at + 2 * (size_t)index + 2 > t->size) return NULL;
    size_t text = (size_t)u16(t->data + at + 2 * index);
    return text < t->size ? (const char *)t->data + text : NULL;
}

/* AREA.DAT: sets of a 14-byte header {0x7d00, id, mask, count, 6 zero} and
 * 14-byte records {id, enabled, x, y, w, h, pad}. */
static int parse_areas(W2cUiData *d, const uint8_t *p, size_t n)
{
    size_t at = 0;
    while (at + 14 <= n && d->area_sets < W2C_MAX_SETS) {
        W2cAreaSet *set = &d->areas[d->area_sets];
        set->id = u16(p + at + 2);
        set->mask = u16(p + at + 4);
        set->count = u16(p + at + 6);
        at += 14;
        if (at + 14 * (size_t)set->count > n) return 0;
        set->areas = calloc((size_t)set->count + 1, sizeof(W2cArea));
        if (!set->areas) return 0;
        for (int i = 0; i < set->count; ++i, at += 14) {
            const uint8_t *r = p + at;
            W2cArea a = {u16(r), u16(r + 2), s16(r + 4), s16(r + 6), s16(r + 8), s16(r + 10)};
            set->areas[i] = a;
        }
        ++d->area_sets;
    }
    return d->area_sets > 0;
}

/* BUTTON.DAT: sets of a 33-byte header {0x7d00, id, count at byte 4} and
 * 33-byte records (see W2cButton; source pairs at 19, picture at 31). */
static int parse_buttons(W2cUiData *d, const uint8_t *p, size_t n)
{
    size_t at = 0;
    while (at + 33 <= n && d->button_sets < W2C_MAX_SETS) {
        W2cButtonSet *set = &d->buttons[d->button_sets];
        set->id = u16(p + at + 2);
        set->count = p[at + 4];
        at += 33;
        if (at + 33 * (size_t)set->count > n) return 0;
        set->buttons = calloc((size_t)set->count + 1, sizeof(W2cButton));
        if (!set->buttons) return 0;
        for (int i = 0; i < set->count; ++i, at += 33) {
            const uint8_t *r = p + at;
            W2cButton *b = &set->buttons[i];
            b->id = u16(r);
            b->value = u16(r + 2);
            b->look = r[4];
            b->active = r[5];
            b->x = s16(r + 6);
            b->y = s16(r + 8);
            b->w = r[10];
            b->h = r[11];
            for (int k = 0; k < 3; ++k) {
                b->src[k][0] = s16(r + 19 + 4 * k);
                b->src[k][1] = s16(r + 21 + 4 * k);
            }
            b->picture = s16(r + 31);
        }
        ++d->button_sets;
    }
    return d->button_sets > 0;
}

int w2c_loadUiData(W2cUiData *d, const char *install)
{
    memset(d, 0, sizeof(*d));
    size_t n;
    uint8_t *p = read_file(install, "DATA/AREA.DAT", &n);
    int ok = p && parse_areas(d, p, n);
    free(p);
    p = read_file(install, "DATA/BUTTON.DAT", &n);
    ok = ok && p && parse_buttons(d, p, n);
    free(p);
    p = read_file(install, "DATA/JOIN.DAT", &n);
    ok = ok && p;
    for (size_t at = 0; ok && at + 6 <= n && d->join_count < W2C_MAX_SETS; at += 6) {
        W2cJoin j = {u16(p + at), u16(p + at + 2), u16(p + at + 4)};
        d->joins[d->join_count++] = j;
    }
    free(p);
    if (!ok) w2c_freeUiData(d);
    return ok;
}

void w2c_freeUiData(W2cUiData *d)
{
    for (int i = 0; i < d->area_sets; ++i) free(d->areas[i].areas);
    for (int i = 0; i < d->button_sets; ++i) free(d->buttons[i].buttons);
    memset(d, 0, sizeof(*d));
}

static const W2cJoin *join(const W2cUiData *d, int screen)
{
    for (int i = 0; i < d->join_count; ++i)
        if (d->joins[i].screen == screen) return &d->joins[i];
    return NULL;
}

const W2cButtonSet *w2c_screenButtons(const W2cUiData *d, int screen)
{
    const W2cJoin *j = join(d, screen);
    for (int i = 0; j && i < d->button_sets; ++i)
        if (d->buttons[i].id == j->button_set) return &d->buttons[i];
    return NULL;
}

const W2cAreaSet *w2c_screenAreas(const W2cUiData *d, int screen)
{
    const W2cJoin *j = join(d, screen);
    for (int i = 0; j && i < d->area_sets; ++i)
        if (d->areas[i].id == j->area_set) return &d->areas[i];
    return NULL;
}

static void field(char *out, const uint8_t *p, int length)
{
    memcpy(out, p, (size_t)length);
    out[length] = 0;
}

void w2c_parseScenario(const uint8_t r[84], W2cScenario *s)
{
    field(s->name, r, 20);
    field(s->folder, r + 0x14, 8);
    field(s->description, r + 0x1c, 30);
    s->unknown_3a = u16(r + 0x3a);
    field(s->scenario, r + 0x3c, 8);
    field(s->picture, r + 0x44, 8);
    s->cities = u16(r + 0x4c);
    s->ruins = u16(r + 0x4e);
    s->players = u16(r + 0x50);
}

int w2c_readScenario(const char *install, int index, W2cScenario *s)
{
    size_t n;
    uint8_t *p = read_file(install, "DATA/SCENARIO.DAT", &n);
    int ok = p && index >= 0 && (size_t)(index + 1) * 84 <= n;
    if (ok) w2c_parseScenario(p + (size_t)index * 84, s);
    free(p);
    return ok;
}

int w2c_readOptions(const char *install, W2cSearchEdition edition, int16_t *options)
{
    size_t n;
    uint8_t *p = read_file(install, "DATA/OPTIONS.DAT", &n);
    int count = w2c_optionWordCount(edition);
    int ok = p && n >= 2u * (size_t)count;
    for (int i = 0; ok && i < count; ++i)
        options[w2c_optionIndex(edition, i)] = (int16_t)u16(p + 2 * i);
    free(p);
    return ok;
}

static int read_slots(const char *root, const char *info, W2cSlots *slots)
{
    size_t n, at = 0;
    uint8_t *p = read_file(root, info, &n);
    memset(slots, 0, sizeof(*slots));
    for (int slot = 0; p && slot < W2C_SLOTS && at + 3 <= n; ++slot) {
        char digits[3] = {(char)p[at + 1], (char)p[at + 2], 0};
        int length = 0;
        slots->used[slot] = p[at] == '1';
        if (sscanf(digits, "%d", &length) != 1 || length < 0) length = 0;
        at += 3;
        int keep = length - 1 < W2C_SLOT_NAME - 1 ? length - 1 : W2C_SLOT_NAME - 1;
        for (int i = 0; i < keep && at + (size_t)i < n && p[at + (size_t)i]; ++i)
            slots->names[slot][i] = p[at + (size_t)i] == '_' ? ' ' : (char)p[at + (size_t)i];
        at += (size_t)length + 1;
    }
    int ok = p != NULL;
    free(p);
    return ok;
}

int w2c_readSavedGameNames(const char *root, W2cSlots *slots)
{
    return read_slots(root, "DATA/SAVEINFO.DAT", slots);
}

int w2c_readSavedMapNames(const char *root, W2cSlots *slots)
{
    return read_slots(root, "DATA/MAPINFO.DAT", slots);
}

int w2c_countUsedSlots(const W2cSlots *slots)
{
    int used = 0;
    for (int i = 0; i < W2C_SLOTS; ++i) used += slots->used[i] != 0;
    return used;
}

/* Used slots whose file is there (7721:0e4a, 0e67). */
static int count_existing(const char *root, const W2cSlots *slots, const char *file)
{
    int used = 0;
    for (int slot = 0; slot < W2C_SLOTS; ++slot) {
        char relative[64], path[600];
        snprintf(relative, sizeof(relative), file, slot);
        w2c_installPath(path, sizeof(path), root, relative);
        FILE *f = slots->used[slot] ? fopen(path, "rb") : NULL;
        if (f) {
            fclose(f);
            ++used;
        }
    }
    return used;
}

int w2c_countSavedGames(const char *root)
{
    W2cSlots slots;
    w2c_readSavedGameNames(root, &slots);
    return count_existing(root, &slots, "SAVE/SAVE%d.DAT");
}

int w2c_countSavedMaps(const char *root)
{
    W2cSlots slots;
    w2c_readSavedMapNames(root, &slots);
    return count_existing(root, &slots, "SAVE/RMAP%d.DAT");
}
