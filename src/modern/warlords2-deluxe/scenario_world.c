#include "scenario_world.h"
#include "saved_player.h"
#include "deluxe.h"
#include <string.h>

static int16_t signed_word(uint16_t bits)
{
    return bits <= 32767 ? (int16_t)bits : (int16_t)((int32_t)bits - 65536);
}

static void set_word(uint8_t *p, int16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((uint16_t)value >> 8);
}

int16_t w2d_scenarioDice(uint32_t *state, int16_t count, int16_t faces, int16_t adjustment)
{
    if (!faces) return adjustment;
    uint16_t sum = (uint16_t)adjustment;
    for (int i = 0; i < count; ++i) {
        *state = (*state * UINT32_C(0x6255) + UINT32_C(0x3619)) & 65535u;
        /* Both x87 operations are exact: the divisor is 2^16. Truncate after adding one. */
        int32_t scale = ((int32_t)*state * faces + 65536L) / 65536L;
        sum = (uint16_t)(sum + (uint16_t)scale);
    }
    int16_t result = signed_word(sum);
    int16_t low = signed_word((uint16_t)((uint16_t)count + (uint16_t)adjustment));
    int16_t high = signed_word((uint16_t)((uint32_t)(uint16_t)count * (uint16_t)faces + (uint16_t)adjustment));
    if (result < low) return low;
    if (result > high) return high;
    return result;
}

static int reserved_item(int power, int amount)
{
    return power == 5 || power == 6 || power == 8 || (power == 2 && amount > 1);
}

static int choose_items(uint8_t *g, const uint8_t *file, size_t bytes, int reserved, uint32_t *seed)
{
    if (!file) return 1;
    if (bytes < 4 || file[0] < '0' || file[0] > '9' || file[1] < '0' || file[1] > '9') return 0;
    int count = 10 * (file[0] - '0') + file[1] - '0';
    if (count < 14 || count > 50 || bytes < 4u + 26u * count) return 0;
    uint8_t used[50] = {0}, category[50];
    int available = 0;
    for (int i = 0; i < count; ++i) {
        const uint8_t *row = file + 4 + i * 26;
        category[i] = (uint8_t)reserved_item(row[21] - '0', row[23] - '0');
        available += category[i];
    }
    if (available < reserved || count - available < 14 - reserved) return 0;
    for (int i = 8; i < 22; ++i) {
        int choice;
        do choice = w2d_scenarioDice(seed, 1, (int16_t)count, -1);
        while (used[choice] || category[choice] != (i < reserved + 8));
        used[choice] = 1;
        const uint8_t *row = file + 4 + 26 * choice;
        uint8_t *item = g + 0xce9 + 29 * i;
        int k = 0;
        while (k < 19 && row[k] && row[k] != ' ') {
            item[k] = row[k] == '_' ? ' ' : row[k];
            ++k;
        }
        item[k] = 0;
        item[20] = row[21] - '0';
        item[21] = row[23] - '0';
    }
    return 1;
}

static int guardian_order(const W2DScenario *s, uint8_t rich[4], uint8_t distant[3], uint8_t nearby[2])
{
    int16_t rank[29];
    uint8_t unit[29], by_id[29];
    int n = 0;
    for (int i = 0; i < 29; ++i)
        by_id[w2d_savedWord(s->units[i])] = (uint8_t)i;
    for (int id = 0; id < 29; ++id) {
        const uint8_t *r = s->units[by_id[id]];
        if (id == 5 || id == 28 || !w2d_savedWord(r + 48)) continue;
        int32_t score = w2d_savedWord(r + 22) + 3L * ((int32_t)w2d_savedWord(r + 40) + w2d_savedWord(r + 42) +
                        w2d_savedWord(r + 44) + w2d_savedWord(r + 46)) +
                        2L * ((int32_t)w2d_savedWord(r + 52) + w2d_savedWord(r + 54)) + w2d_savedWord(r + 28) / 5;
        int j = n++;
        int16_t key = signed_word((uint16_t)score);
        for (; j > 0 && key < rank[j - 1]; --j) {
            rank[j] = rank[j - 1];
            unit[j] = unit[j - 1];
        }
        rank[j] = key;
        unit[j] = (uint8_t)id;
    }
    if (!n) return 0;
    int j = n - 1;
    for (int i = 0; i < 4; ++i) {
        rich[i] = unit[j];
        if (j) --j;
    }
    for (int i = 0; i < 3; ++i) {
        distant[i] = unit[j];
        if (j) --j;
    }
    nearby[0] = nearby[1] = unit[0];
    return 1;
}

static int near_home(const uint8_t *g, const uint8_t *site)
{
    for (int i = 0; i < 8; ++i)
        if (w2d_savedWord(g + 0x137 + 2*i) && w2d_lordsDistance(w2d_savedWord(g + 0x189 + 20*i),
            w2d_savedWord(g + 0x18b + 20*i), w2d_savedWord(site), w2d_savedWord(site + 2)) < 15) return 1;
    return 0;
}

static void rank_city_slots(uint8_t *c, const uint8_t *const units[29])
{
    int16_t keys[4];
    for (int i = 0; i < 4 && (int8_t)c[22+i] >= 0; ++i) {
        int16_t cost = w2d_savedWord(units[c[22+i]] + 30);
        keys[i] = cost < 0 ? signed_word((uint16_t)(0u - (uint16_t)cost)) : cost;
        for (int j = i; j > 0 && keys[j] < keys[j-1]; --j) {
            int16_t key = keys[j];
            keys[j] = keys[j-1];
            keys[j-1] = key;
            for (int k = 22; k <= 38; k += 4) {
                uint8_t b = c[k+j];
                c[k+j] = c[k+j-1];
                c[k+j-1] = b;
            }
        }
    }
}

static int setup_production(W2DScenario *s, uint32_t *seed)
{
    const uint8_t *types[29];
    int n = w2d_savedWord(s->state + 0x157b);
    for (int i = 0; i < 29; ++i) types[w2d_savedWord(s->units[i])] = s->units[i];
    for (int i = 0; i < n; ++i) {
        uint8_t *c = s->state + 0x157d + 65*i;
        int slots = 0;
        for (int j = 0; j < 4; ++j) {
            int type = (int8_t)c[22+j];
            if (type == 5 || type == -1) continue;
            if (type < 0 || type >= 29) return 0;
            c[22+slots++] = (uint8_t)type;
        }
        for (int j = slots; j < 4; ++j) c[22+j] = 255;
        for (int j = 0; j < slots; ++j) {
            const uint8_t *def = types[c[22+j]];
            c[30+j] = def[22];
            c[26+j] = def[24];
            c[38+j] = def[26];
            c[34+j] = def[28];
        }
        rank_city_slots(c,types);
    }
    for (int i = 0; i < n; ++i) {
        uint8_t *c = s->state + 0x157d + 65*i;
        int slots = 0;
        for (int j = 0; j < 4 && (int8_t)c[22+j] >= 0; ++j) {
            ++slots;
            if (w2d_scenarioDice(seed,1,100,0) < 10) {
                int v = (int8_t)c[30+j];
                if (w2d_scenarioDice(seed,1,100,0) < 60) c[30+j] = (uint8_t)(v < 8 ? v + 1 : 9);
                else c[30+j] = (uint8_t)(v > 2 ? v - 1 : 1);
            }
            if (w2d_scenarioDice(seed,1,100,0) < 20) {
                int roll = w2d_scenarioDice(seed,1,100,0);
                int v = (int8_t)c[34+j];
                if (roll < 10) v += 4;
                else if (roll < 60) v += 2;
                else {
                    v -= roll < 95 ? 2 : 4;
                    if (v < 2) v = 2;
                }
                c[34+j] = (uint8_t)v;
            }
            if ((int8_t)c[34+j] < 6) c[34+j] = 6;
            if (w2d_scenarioDice(seed,1,100,0) < 10) {
                int v = (int8_t)c[38+j];
                c[38+j] = (uint8_t)(w2d_scenarioDice(seed,1,100,0) < 60 ? v - v/4 : v + v/4);
            }
            if (w2d_scenarioDice(seed,1,100,0) < 10) {
                int v = (int8_t)c[26+j];
                if (w2d_scenarioDice(seed,1,100,0) < 60) c[26+j] = (uint8_t)(v > 2 ? v - 1 : 1);
                else c[26+j] = (uint8_t)(v + 1);
            }
        }
        c[20] = slots < 3 ? 1 : 2;
    }
    return 1;
}

int w2d_setupScenarioCities(W2DScenario *s, uint32_t *seed)
{
    uint8_t *g = s->state;
    int first = -1, n = w2d_savedWord(g + 0x157b);
    W2DCity cities[100];
    W2DPoint origin[8];
    if (n <= 0 || n > 100) return 0;
    for (int i = 0; i < n; ++i) {
        const uint8_t *c = g + 0x157d + 65*i;
        cities[i].position.x = w2d_savedWord(c);
        cities[i].position.y = w2d_savedWord(c + 2);
        cities[i].owner = c[21];
    }
    for (int i = 8; i-- > 0;) {
        uint8_t *home = g + 0x189 + 20*i;
        int enabled = w2d_savedWord(g + 0x137 + 2*i) != 0;
        origin[i].x = w2d_savedWord(home);
        origin[i].y = w2d_savedWord(home + 2);
        set_word(home + 10,enabled ? origin[i].x : -1);
        set_word(home + 12,enabled ? origin[i].y : -1);
        int city = w2d_getCityAt(cities,(int16_t)n,origin[i].x,origin[i].y);
        if (city >= 0) {
            W2DCityRecord *c = (W2DCityRecord *)(g + 0x157d + 65*city);
            c->bytes[21] = (uint8_t)(enabled ? i : 15);
            cities[city].owner = c->bytes[21];
            w2d_setCityTileOwner(s->tiles,c,cities[city].owner);
            if (enabled) first = i;
        }
    }
    if (first >= 0 && w2d_savedWord(g + 0x128)) {
        int side = first;
        for (;;) {
            int best = -1, distance = 1000;
            for (int i = 0; i < n; ++i) {
                if (cities[i].owner != 15) continue;
                int d = w2d_lordsDistance(origin[side].x,origin[side].y,cities[i].position.x,cities[i].position.y);
                if (d < distance) {
                    best = i;
                    distance = d;
                }
            }
            if (best < 0) break;
            W2DCityRecord *c = (W2DCityRecord *)(g + 0x157d + 65*best);
            c->bytes[21] = (uint8_t)side;
            cities[best].owner = (int8_t)side;
            w2d_setCityTileOwner(s->tiles,c,(int16_t)side);
            if (w2d_scenarioDice(seed,1,10,-1) < 5) {
                origin[side].x = w2d_savedWord(g + 0x189 + 20*side);
                origin[side].y = w2d_savedWord(g + 0x18b + 20*side);
            } else origin[side] = cities[best].position;
            do side = (side + 1) % 8; while (!w2d_savedWord(g + 0x137 + 2*side));
        }
    }
    return setup_production(s,seed);
}

int w2d_setupScenarioSites(W2DScenario *s, const uint8_t *file, size_t length, uint32_t *seed)
{
    static const uint8_t rich_types[] = {5,5,4}, distant_types[] = {3,4,5,3,4}, near_types[] = {3,4,5};
    uint8_t used[40] = {0}, rich_guards[4], distant_guards[3], near_guards[2];
    uint8_t *g = s->state;
    int n = w2d_savedWord(g + 0x80f), eligible = 0;
    if (n < 0 || n > 40 || !guardian_order(s,rich_guards,distant_guards,near_guards)) return 0;
    for (int i = 0; i < n; ++i) {
        const uint8_t *site = g + 0x811 + 31*i;
        int x = w2d_savedWord(site), y = w2d_savedWord(site + 2);
        if (x < 0 || x >= 112 || y < 0 || y >= 156) return 0;
        used[i] = site[24] == 1;
        eligible += !used[i];
    }
    if (eligible < 3 * n / 10) return 0;
    for (int i = 0; i < n; ++i) {
        uint8_t *site = g + 0x811 + 31*i;
        set_word(site + 27, 0);
        set_word(site + 29, 255);
    }
    for (int i = 0; i < 3*n/10; ++i) {
        int j;
        do j = w2d_scenarioDice(seed, 1, (int16_t)n, -1);
        while (used[j] || w2d_savedWord(g + 0x82c + 31*j));
        uint8_t *site = g + 0x811 + 31*j;
        set_word(site + 27, 1);
        if (w2d_savedWord(g + 0x11e)) set_word(site + 29, 0);
    }
    int reserved = n * 2 / 10;
    if (!choose_items(g,file,length,reserved,seed)) return 0;
    int active = w2d_scenarioDice(seed,2,3,1);
    if (active > reserved) active = reserved;
    for (int i = 0; i < n; ++i) {
        uint8_t *site = g + 0x811 + 31*i;
        unsigned tile = 112u*w2d_savedWord(site + 2) + w2d_savedWord(site);
        s->tiles[2u*tile + 1] &= 0xbf;
    }
    int limit = n / 3 + w2d_scenarioDice(seed,1,5,-3) + 8;
    if (limit > 22) limit = 22;
    for (int i = 8; i < 22; ++i) {
        uint8_t *item = g + 0xce9 + 29*i;
        item[22] = 0;
        if (i >= limit || (i >= 8 + active && i < 8 + reserved)) continue;
        int rare = reserved_item(item[20],(int8_t)item[21]);
        if (!n || (rare && 3*n/10 == 0)) return 0;
        int j, attempts = 0;
        for (;;) {
            ++attempts;
            j = w2d_scenarioDice(seed,1,(int16_t)n,-1);
            if (rare != (w2d_savedWord(g + 0x82c + 31*j) != 0)) continue;
            if (!used[j]) {
                used[j] = 1;
                break;
            }
            if (attempts > 100) break;
        }
        set_word(item + 23, (int16_t)j);
        if (attempts <= 100) {
            item[22] = 2;
            g[0x829 + 31*j] = 2;
            g[0x82a + 31*j] = (uint8_t)i;
        }
    }
    for (int i = 0; i < n; ++i) {
        if (used[i]) continue;
        uint8_t *site = g + 0x811 + 31*i;
        if (w2d_savedWord(site + 27)) site[24] = rich_types[w2d_scenarioDice(seed,1,3,-1)];
        else if (near_home(g,site)) site[24] = near_types[w2d_scenarioDice(seed,1,3,-1)];
        else site[24] = distant_types[w2d_scenarioDice(seed,1,5,-1)];
        site[25] = 0;
    }
    for (int i = 0; i < n; ++i) {
        uint8_t *site = g + 0x811 + 31*i;
        if (site[24] == 1) site[26] = 0;
        else if (site[24] != 5) site[26] = (uint8_t)w2d_scenarioDice(seed,1,9,0);
        else if (w2d_savedWord(site + 27)) site[26] = rich_guards[w2d_scenarioDice(seed,1,4,-1)];
        else if (near_home(g,site)) site[26] = near_guards[w2d_scenarioDice(seed,1,2,-1)];
        else site[26] = distant_guards[w2d_scenarioDice(seed,1,3,-1)];
    }
    return 1;
}

int w2d_beginScenarioWorld(W2DScenario *s, const uint8_t *items, size_t length, uint32_t *seed,
                           W2DArmy armies[1000])
{
    uint8_t *g = s->state;
    W2DCity cities[100];
    int n = w2d_savedWord(g + 0x157b), humans = 0;
    if (n < 1 || n > 100) return 0;
    for (int i = 0; i < n; ++i) {
        const uint8_t *c = g + 0x157d + 65*i;
        cities[i].position.x = w2d_savedWord(c);
        cities[i].position.y = w2d_savedWord(c + 2);
        cities[i].owner = c[21];
        if (cities[i].position.x < 0 || cities[i].position.x >= 111 || cities[i].position.y < 0 ||
            cities[i].position.y >= 155) return 0;
    }
    for (int i = 0; i < 8; ++i) {
        if (w2d_getCityAt(cities,(int16_t)n,w2d_savedWord(g + 0x189 + 20*i),
                          w2d_savedWord(g + 0x18b + 20*i)) < 0) {
            set_word(g + 0xd0 + 2*i,1);
            set_word(g + 0x137 + 2*i,0);
        }
        humans += !w2d_savedWord(g + 0xd0 + 2*i);
    }
    set_word(g + 0x118,0);
    set_word(g + 0x15d,0);
    set_word(g + 0x135,1);
    set_word(g + 0x181,10);
    set_word(g + 0x157,0);
    for (int i = 0; i < 8; ++i) {
        set_word(g + 0x147 + 2*i, !(humans && w2d_savedWord(g + 0x124)));
        if (!w2d_savedWord(g + 0x137 + 2*i)) set_word(g + 0x185 + 20*i,0);
    }
    if (!w2d_setupScenarioSites(s,items,length,seed)) return 0;
    for (int i = 0; i < 1000; ++i) {
        armies[i].owner = -1;
        armies[i].position.x = armies[i].position.y = -1;
    }
    return w2d_setupScenarioCities(s,seed);
}
