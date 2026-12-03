#include "scenario.h"
#include "saved_player.h"
#include "tutorial.h"
#include "first_turn.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put_word(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

int w2d_assetDirectoryName(char dst[9], const char *input, size_t length)
{
    size_t i = 0;
    while (i < length && input[i] && input[i] != ' ' && input[i] != '\t' && input[i] != '\r') {
        unsigned char c = (unsigned char)input[i];
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (i == 8 || !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return 0;
        dst[i++] = (char)c;
    }
    dst[i] = 0;
    return i != 0;
}

static FILE *open_local(char *path, size_t root_length)
{
    FILE *fp = fopen(path, "rb");
    if (fp) return fp;
    /* DOS installation media use either case. The supplied root stays byte-for-byte intact. */
    for (char *p = path + root_length; *p; ++p)
        if (*p >= 'A' && *p <= 'Z') *p += 'a' - 'A';
    return fopen(path, "rb");
}

FILE *w2d_openGameAsset(const char *install, const char *group, const char *dir,
                      const char *name, const char *ext)
{
    char path[512];
    if (strlen(install) + strlen(group) + strlen(dir) + strlen(name) + strlen(ext) + 4 > sizeof(path))
        return NULL;
    sprintf(path, "%s/%s/%s%s%s%s", install, group, dir, *dir ? "/" : "", name, ext);
    return open_local(path, strlen(install));
}

static int read_bytes(FILE *f, void *data, size_t length)
{
    if (!f) return 0;
    int ok = fread(data, 1, length, f) == length;
    fclose(f);
    return ok;
}

static int resource_word(FILE *f, long at, unsigned *result)
{
    uint8_t word[2];
    if (fseek(f,at,SEEK_SET) || fread(word,1,2,f) != 2) return 0;
    *result = word[0] | ((unsigned)word[1] << 8);
    return 1;
}

static FILE *tutorial_script(const char *install, int page)
{
    FILE *index = w2d_openGameAsset(install,"TEXT","","FILE",".TEX");
    if (!index) return NULL;
    unsigned group, count, where;
    char path[24], dir[9], name[9];
    int valid = resource_word(index,2L + 25*2,&group) && resource_word(index,2L + group,&count) &&
                (unsigned)page < count && resource_word(index,4L + group + 2L*page,&where) &&
                fseek(index,2L + where,SEEK_SET) == 0;
    size_t n = valid ? fread(path,1,sizeof(path),index) : 0;
    fclose(index);
    if (!n || !memchr(path,0,n)) return NULL;
    char *slash = strchr(path,'\\');
    if (!slash || !w2d_assetDirectoryName(dir,path,(size_t)(slash-path))) return NULL;
    while (*slash == '\\') ++slash;
    char *dot = strchr(slash,'.');
    if (!dot || strcmp(dot,".GFX") || !w2d_assetDirectoryName(name,slash,(size_t)(dot-slash))) return NULL;
    return w2d_openGameAsset(install,"SCENARIO",dir,name,".GFX");
}

int w2d_writeTutorialPage(const char *install, int page, FILE *out)
{
    FILE *script = tutorial_script(install,page);
    if (!script) return 0;
    char line[256];
    int complete = 0;
    while (fgets(line,sizeof(line),script)) {
        if (line[0] != '#') continue;
        if (line[1] == 'E') { complete = 1; break; }
        if (line[1] != 'C' && line[1] != 'L') continue;
        char *start = strchr(line,'|');
        char *end = start ? strchr(start + 1,'|') : NULL;
        if (!end) break;
        *end = 0;
        if (fputs(start + 1,out) == EOF || fputc('\n',out) == EOF) break;
    }
    fclose(script);
    return complete;
}

FILE *w2d_openScenarioItemPool(const char *install, const W2DScenario *s)
{
    return w2d_openGameAsset(install, "SCENARIO", s->prefix, s->item_prefix, ".ITM");
}

FILE *w2d_openScenarioHeroNames(const char *install, const char *prefix, int side)
{
    char name[9] = "HERONAM0";
    if (side < 0 || side >= 8) return NULL;
    name[7] = (char)('0' + side);
    FILE *fp = w2d_openGameAsset(install,"SCENARIO",prefix,name,".DAT");
    if (fp) return fp;
    memcpy(name,"DEFNAME",7);
    return w2d_openGameAsset(install,"DATA","",name,".DAT");
}

int w2d_readScenarioRoutes(const char *install, const W2DScenario *s, uint8_t routes[1200])
{
    if (!strcmp(s->item_prefix, "RANDOM") || !strcmp(s->item_prefix, "NETRAND")) return 0;
    return read_bytes(w2d_openGameAsset(install, "SCENARIO", s->item_prefix, "AI", ".DAT"), routes, 1200);
}

FILE *w2d_openScenarioCatalog(const char *install)
{
    static const char *const names[] = {"/DATA/DEMOSCEN.DAT", "/DATA/SCENARIO.ALL", "/DATA/SCENARIO.DAT"};
    char path[512];
    if (strlen(install) + sizeof("/DATA/SCENARIO.ALL") > sizeof(path)) return NULL;
    for (int i = 0; i < 3; ++i) {
        sprintf(path, "%s%s", install, names[i]);
        FILE *catalog = open_local(path, strlen(install));
        if (catalog) return catalog;
    }
    return NULL;
}

int w2d_readScenarioDescriptor(FILE *catalog, int index, uint8_t descriptor[84])
{
    return catalog && index >= 0 && fseek(catalog, (long)index * 84L, SEEK_SET) == 0 &&
           fread(descriptor, 1, 84, catalog) == 84;
}

int w2d_readAssetSetName(FILE *f, char *name, size_t limit)
{
    char raw[8];
    if (!f) return 0;
    size_t n = fread(raw, 1, sizeof(raw), f);
    fclose(f);
    return w2d_assetDirectoryName(name, raw, n < limit ? n : limit);
}

FILE *w2d_openMapArmySet(const char *install, const char *scenario, const uint8_t *state,
                         char terrain[9], char army_set[9])
{
    static const char *const terrains[] = {"GRASS", "ICEWORLD", "MUDFLATS"};
    FILE *lookup, *army;
    char prefix[9];
    if (!w2d_assetDirectoryName(prefix, scenario, 8)) return NULL;
    if (!w2d_readAssetSetName(w2d_openGameAsset(install, "SCENARIO", prefix, "TERRNAME", ".DAT"), terrain, 8)) {
        int type = w2d_savedWord(state + 0x161);
        strcpy(terrain, terrains[type == 1 || type == 2 ? type : 0]);
    }
    FILE *preview = w2d_openGameAsset(install, "TERRAIN", terrain, "SCEN00", ".PCX");
    if (preview) fclose(preview);
    else strcpy(terrain, "GRASS");
    lookup = w2d_openGameAsset(install, "SCENARIO", prefix, "ARMYNAME", ".DAT");
    if (!lookup) lookup = w2d_openGameAsset(install, "TERRAIN", terrain, "ARMYNAME", ".DAT");
    army = w2d_readAssetSetName(lookup, army_set, 7)
        ? w2d_openGameAsset(install, "ARMY", army_set, army_set, ".DAT") : NULL;
    if (!army) {
        strcpy(army_set, "ERYTHEA");
        army = w2d_openGameAsset(install, "ARMY", army_set, army_set, ".DAT");
    }
    return army;
}

void w2d_resetScenarioCities(uint8_t *state)
{
    for (int i = 0; i < 100; ++i) {
        uint8_t *city = state + 0x157d + 65 * i;
        memset(city + 44, 0, 21);
        city[47] = city[21];
    }
}

int w2d_initializeScenarioStrategy(W2DScenario *s, uint32_t clock_seconds)
{
    if (!s->plans) s->plans = calloc(8,sizeof(*s->plans));
    if (!s->plans) return 0;
    w2d_xInitDice(&s->runtime_seed,clock_seconds);
    w2d_resetComputerPlans(s->plans,s->state,&s->runtime_seed);
    return 1;
}

void w2d_freeScenario(W2DScenario *s)
{
    free(s->state);
    free(s->tiles);
    free(s->roads);
    free(s->plans);
    memset(s, 0, sizeof(*s));
}

int w2d_openScenario(const char *install, const char *folder, W2DScenario *s)
{
    uint8_t descriptor[84];
    char chosen[9];
    unsigned long seen = 0;
    int rank = 0;
    memset(s, 0, sizeof(*s));
    if (strlen(folder) > 8 || !w2d_assetDirectoryName(chosen, folder, strlen(folder)) ||
        strlen(chosen) != strlen(folder))
        return 0;
    FILE *catalog = w2d_openScenarioCatalog(install);
    if (!catalog) return 0;
    int found = 0;
    while (fread(descriptor, 1, sizeof(descriptor), catalog) == sizeof(descriptor)) {
        if (w2d_assetDirectoryName(s->prefix, (char *)descriptor + 60, 8) && !strcmp(chosen, s->prefix)) {
            found = 1;
            break;
        }
    }
    fclose(catalog);
    if (!found || !w2d_assetDirectoryName(s->item_prefix, (char *)descriptor + 20, 8)) return 0;
    memcpy(s->title, descriptor, 20);
    s->state = (uint8_t *)calloc(12003, 1);
    s->tiles = (uint8_t *)malloc(34944u);
    s->roads = (uint8_t *)malloc(17472u);
    if (!s->state || !s->tiles || !s->roads ||
        !read_bytes(w2d_openGameAsset(install, "SCENARIO", s->prefix, s->prefix, ".SCN"), s->state, 12001) ||
        !read_bytes(w2d_openMapArmySet(install, s->prefix, s->state, s->terrain, s->army_set), s->units, sizeof(s->units)) ||
        !read_bytes(w2d_openGameAsset(install, "SCENARIO", s->prefix, s->prefix, ".MAP"), s->tiles, 34944u) ||
        !read_bytes(w2d_openGameAsset(install, "SCENARIO", s->prefix, s->prefix, ".RD"), s->roads, 17472u))
        goto invalid;
    if (w2d_savedWord(s->state + 0x157b) < 1 || w2d_savedWord(s->state + 0x157b) > 100 ||
        w2d_savedWord(s->state + 0x80f) < 0 || w2d_savedWord(s->state + 0x80f) > 40)
        goto invalid;
    for (int i = 0; i < 29; ++i) {
        int id = w2d_savedWord(s->units[i]);
        if (id < 0 || id >= 29 || (seen & (1UL << id))) goto invalid;
        seen |= 1UL << id;
        if (id == 5) continue;
        for (int side = 0; side < 9; ++side)
            s->state[0x60b + 29 * side + id] = (uint8_t)rank;
        ++rank;
    }
    w2d_resetScenarioCities(s->state);
    for (int side = 0; side < 8; ++side) {
        if (w2d_savedWord(s->state + 0x137 + 2 * side)) continue;
        memcpy(s->state + 20 * side, "Not used", 9);
        put_word(s->state + 0xc0 + 2 * side, 3);
    }
    return 1;
invalid:
    w2d_freeScenario(s);
    return 0;
}

int w2d_acceptScenarioSides(W2DScenario *s, const uint8_t options[11])
{
    static const unsigned fields[11] = {0x11a,0x11c,0x11e,0x124,0x12a,0x132,0x114,0x126,0x128,0x12c,0x122};
    uint8_t *g = s->state;
    int active = 0;
    for (int side = 0; side < 8; ++side)
        if (w2d_savedWord(g + 0x137 + 2 * side) && w2d_savedWord(g + 0xc0 + 2 * side) != 3) ++active;
    if (!active) return 0;
    for (int side = 0; side < 8; ++side) {
        uint8_t *enabled = g + 0x137 + 2 * side, *level = g + 0xd0 + 2 * side, *mode = g + 0xc0 + 2 * side;
        if (!w2d_savedWord(enabled)) {
            put_word(level, 1);
            put_word(mode, 0);
        }
        if (w2d_savedWord(mode) == 3) {
            put_word(enabled, 0);
            put_word(level, 1);
            put_word(mode, 0);
            int x = w2d_savedWord(g + 0x189 + 20 * side), y = w2d_savedWord(g + 0x18b + 20 * side);
            for (int i = 0; i < w2d_savedWord(g + 0x157b); ++i) {
                uint8_t *city = g + 0x157d + 65 * i;
                int cx = w2d_savedWord(city), cy = w2d_savedWord(city + 2);
                if ((x == cx || x == cx + 1) && (y == cy || y == cy + 1)) {
                    city[21] = 15;
                    break;
                }
            }
        }
        if (!w2d_savedWord(level)) put_word(mode, 2);
    }
    for (int i = 0; i < 11; ++i) put_word(g + fields[i], options[i]);
    put_word(g + 0x130, 0);
    return 1;
}
