#include "sites.h"
#include "combat.h"
#include "computer.h"
#include "hero_inventory.h"
#include "recruitment.h"

int16_t w2c_itemReserved(const W2cItem *item)
{
    return item->power == 6 || item->power == 5 || (item->power == 2 && item->amount > 1) || item->power == 8;
}

static int16_t selected_site(const W2cTurn *turn)
{
    const W2cArmyWorld *world = turn->world;
    const W2cSelection *s = world->selection;
    const W2cSelectedArmy *leader = s->leader;
    if (!leader || leader->movement_points <= 0 || leader->owner != s->movement->search->current_side)
        return -1;
    W2cPoint p = leader->position;
    if (p.x < 0 || p.x >= W2C_MAP_WIDTH || p.y < 0 || p.y >= W2C_MAP_HEIGHT)
        return -1;
    uint16_t tile = world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
    if (s->movement->map.classes[(uint8_t)tile] != 11 || (turn->selected_hero && (tile & 0x4000)))
        return -1;
    return w2c_siteAt(world, p);
}

int16_t w2c_selectedTemple(const W2cTurn *turn)
{
    int16_t site = selected_site(turn);
    return site >= 0 && turn->world->sites[site].type == 1 ? site : -1;
}

int16_t w2c_selectedRuin(const W2cTurn *turn)
{
    if (!turn->selected_hero)
        return -1;
    int16_t site = selected_site(turn);
    if (site < 0)
        return -1;
    int type = turn->world->sites[site].type;
    return type == 1 || type == 3 ? -1 : site;
}

void w2c_createAllyArmy(W2cTurn *turn, int type, W2cPoint p)
{
    W2cArmyWorld *world = turn->world;
    int side = world->selection->movement->search->current_side;
    if (!turn->computer->unit_records)
        return;
    uint8_t record[W2C_TYPE_BYTES] = {0};
    w2c_armytypeLookup(turn->computer->unit_records, type, record);
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (p.x >= 0 && p.x < W2C_MAP_WIDTH && p.y >= 0 && p.y < W2C_MAP_HEIGHT) {
            int16_t count;
            w2c_armiesAtTile(world, p, &count);
            uint16_t *tile = &world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
            if (count < 8 && (count == 0 || ((*tile >> 8) & 15) == side)) {
                W2cSelectedArmy *army = w2c_allocateArmy(turn);
                if (!army)
                    return;
                army->position = p;
                army->type = (uint8_t)type;
                army->base_movement = army->movement_points = (int8_t)record[28];
                army->strength = (int8_t)record[22];
                army->home_city = army->experience = army->upkeep = 0;
                *tile = (*tile & 0xf0ffU) | (uint16_t)(side << 8) | 0x1000U;
                return;
            }
        }
        p.x += w2c_dice(turn->computer->random, 1, 3, -2);
        p.y += w2c_dice(turn->computer->random, 1, 3, -2);
    }
}

static int w2c_guardianKillsHero(W2cTurn *turn, int guardian, int hero_index)
{
    W2cArmyWorld *world = turn->world;
    W2cSelectedArmy *hero = &world->armies[hero_index];
    int support = 0;
    for (int i = 0; i < world->army_count; ++i) {
        W2cPoint p = world->armies[i].position;
        support += p.x == hero->position.x && p.y == hero->position.y;
    }
    int strength = hero->strength + w2c_heroBattleItems(turn, hero_index);
    int threshold = 90 + 3 * support + 5 * (strength - turn->ruins->guardian_strength[guardian]);
    return w2c_dice(turn->computer->random, 1, 100, 0) > threshold;
}

static void lose_ruin_hero(W2cTurn *turn, W2cCombat *combat, int side, int hero_index)
{
    W2cArmyWorld *world = turn->world;
    W2cSelection *s = world->selection;
    W2cSelectedArmy *hero = &world->armies[hero_index];
    w2c_recordBattleHistory(turn, side, 1, -2, 0, combat->heroes->name[hero->experience]);
    int16_t *losses = combat->losses[side][side];
    losses[2] = (int16_t)(uint16_t)(losses[2] + 1U);
    w2c_listHeroInventory(turn, hero_index, 0);
    for (int i = 0; i < turn->economy.carried_count; ++i)
        if (turn->economy.carried[i] < 8)
            losses[4] = (int16_t)(uint16_t)(losses[4] + 1U);
    w2c_dropDeadHeroItems(turn, hero_index, hero->position);
    w2c_releaseArmy(hero);
    turn->selected_hero = NULL;
    if (s->leader == hero)
        s->leader = NULL;
    world->group_count = 0;
    for (int i = 0; i < 8; ++i) {
        if (s->armies[i] == hero)
            s->armies[i] = NULL;
        if (s->armies[i]) {
            ++world->group_count;
            if (!s->leader)
                s->leader = s->armies[i];
        }
    }
    s->multiple = world->group_count > 1;
    w2c_refreshMapOwners(world);
}

W2cRuinResult w2c_searchRuin(W2cTurn *turn, int16_t *reward)
{
    int16_t index = w2c_selectedRuin(turn);
    W2cArmyWorld *world = turn->world;
    W2cRuinState *ruins = turn->ruins;
    if (index < 0 || !turn->computer || !ruins)
        return W2C_RUIN_NONE;
    W2cCombat *combat = turn->computer->combat;
    W2cRandom *random = turn->computer->random;
    W2cSelectedArmy *hero = turn->selected_hero;
    if (!combat || !combat->heroes || !random || hero->experience < 0 || hero->experience >= 40)
        return W2C_RUIN_NONE;
    W2cSite *site = &world->sites[index];
    W2cPoint p = site->position;
    uint16_t *tile = &world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x];
    int hero_index = (int)(hero - world->armies);
    const W2cSearch *search = world->selection->movement->search;
    int side = search->current_side;
    const char *name = combat->heroes->name[hero->experience];
    int guardian = ruins->guards[index];
    w2c_addHeroExperience(combat->heroes, hero, 3);
    if (site->type != 5 && guardian > 0 && guardian < 10) {
        if (w2c_guardianKillsHero(turn, guardian, hero_index)) {
            lose_ruin_hero(turn, combat, side, hero_index);
            return W2C_RUIN_HERO_LOST;
        }
        ruins->guards[index] = 0;
    }
    switch (site->type) {
    case 2: {
        *reward = ruins->contents[index];
        if (*reward >= 22 || !turn->economy.items)
            return W2C_RUIN_EMPTY;
        W2cItem *item = &turn->economy.items[*reward];
        item->location = search->computer_turn ? 3 : 1;
        item->carrier = search->computer_turn ? hero_index : 0;
        item->x = search->computer_turn ? 0 : p.x;
        item->y = search->computer_turn ? 0 : p.y;
        site->type = 0;
        *tile |= 0x4000;
        w2c_recordBattleHistory(turn, side, 6, *reward, 0, name);
        return W2C_RUIN_ITEM;
    }
    case 4:
        *reward = site->rich ? w2c_dice(random, 3, 1000, 1000) : w2c_dice(random, 3, 500, 500);
        turn->gold[side] = (int16_t)(uint16_t)((uint16_t)turn->gold[side] + *reward);
        *tile |= 0x4000;
        w2c_recordBattleHistory(turn, side, 6, 102, 0, name);
        return W2C_RUIN_GOLD;
    case 5:
        *reward = w2c_dice(random, 1, 2, 0) + (site->rich ? 2 : 0);
        *tile |= 0x4000;
        for (int i = 0; i < *reward; ++i)
            w2c_createAllyArmy(turn, guardian, p);
        w2c_recordBattleHistory(turn, side, 6, 100, 0, name);
        return W2C_RUIN_ALLIES;
    default:
        return W2C_RUIN_EMPTY;
    }
}

W2cRuinResult w2c_visitRuinAfterMarch(W2cTurn *turn, int16_t *reward)
{
    W2cSelectedArmy *hero = turn->selected_hero;
    if (!hero)
        return W2C_RUIN_NONE;
    W2cSelection *selection = turn->world->selection;
    W2cSelectedArmy *leader = selection->leader;
    selection->leader = hero;
    W2cRuinResult result = w2c_searchRuin(turn, reward);
    if (result == W2C_RUIN_NONE) {
        selection->leader = leader;
        return result;
    }
    if (result != W2C_RUIN_HERO_LOST) {
        for (int i = 0; i < 8; ++i)
            if (selection->armies[i])
                selection->armies[i]->flags &= (uint16_t)~64U;
    }
    if (result == W2C_RUIN_ALLIES && selection->movement->search->hidden_map)
        w2c_followRuinAllies(turn, hero->position);
    return result;
}

int16_t w2c_blessArmiesAtTemple(W2cTurn *turn, int16_t site)
{
    const W2cArmyWorld *world = turn->world;
    if (site < 0 || site >= world->site_count || world->sites[site].type != 1)
        return 0;
    unsigned temple = 0;
    for (int i = 0; i < site; ++i)
        temple += world->sites[i].type == 1;
    if (temple >= 4)
        return 0;
    uint16_t flag = (uint16_t)(2u << temple);
    W2cCombat *combat = turn->computer ? turn->computer->combat : 0;
    const W2cSelection *s = world->selection;
    int16_t blessed = 0;
    for (int i = 0; i < (s->multiple ? 8 : 1); ++i) {
        W2cSelectedArmy *army = s->multiple ? s->armies[i] : s->leader;
        if (!army || (army->flags & flag))
            continue;
        w2c_addArmyStrength(army, 1);
        army->flags |= flag;
        if (combat && combat->heroes)
            w2c_addHeroExperience(combat->heroes, army, 1);
        ++blessed;
    }
    return blessed;
}

void w2c_markRichSites(W2cTurn *turn, W2cSiteSetup *s)
{
    int count = turn->world->site_count;
    for (int i = 0; i < count; ++i) {
        s->sites[i].rich = 0;
        s->sites[i].revealed_to = 255;
    }
    for (int j = 0; j < 3 * count / 10; ++j) {
        int i;
        do {
            i = w2c_dice(s->random, 1, count, -1);
        } while (s->sites[i].type == 1 || s->sites[i].rich);
        s->sites[i].rich = 1;
        if (turn->hide_sites)
            s->sites[i].revealed_to = 0;
    }
}

int w2c_loadItemPool(W2cSiteSetup *s, int16_t reserved)
{
    if (!s->item_file)
        return 1; /* DOS returns immediately if the file cannot be opened. */
    const uint8_t *file = s->item_file;
    if (s->item_bytes < 4 || file[0] < '0' || file[0] > '9' || file[1] < '0' || file[1] > '9')
        return 0;
    int entries = (file[0] - '0') * 10 + file[1] - '0';
    if (entries < 14 || entries > 50 || s->item_bytes < 4u + 26u * entries)
        return 0;
    uint8_t used[50] = {0}, reserved_item[50];
    int rare = 0;
    for (int i = 0; i < entries; ++i) {
        const uint8_t *row = file + 4 + 26 * i;
        W2cItem candidate;
        candidate.power = (int8_t)(row[21] - '0');
        candidate.amount = (int8_t)(row[23] - '0');
        reserved_item[i] = (uint8_t)w2c_itemReserved(&candidate);
        rare += reserved_item[i];
    }
    if (rare < reserved || entries - rare < 14 - reserved)
        return 0;
    for (int i = 8; i < 22; ++i) {
        int n;
        do {
            n = w2c_dice(s->random, 1, entries, -1);
        } while (used[n] || reserved_item[n] != (i < 8 + reserved));
        used[n] = 1;
        const uint8_t *row = file + 4 + 26 * n;
        W2cItem *item = &s->items[i];
        int k = 0;
        while (k < 19 && row[k] && row[k] != ' ') {
            item->name[k] = row[k] == '_' ? ' ' : (char)row[k];
            ++k;
        }
        item->name[k] = 0;
        item->power = (int8_t)(row[21] - '0');
        item->amount = (int8_t)(row[23] - '0');
    }
    return 1;
}

static int word(const uint8_t *row, int i)
{
    return (int16_t)((uint16_t)row[i] | (uint16_t)row[i + 1] << 8);
}

void w2c_rankSiteGuardians(const uint8_t *types, uint8_t *rich, uint8_t *distant, uint8_t *nearby, int16_t nr,
                           int16_t nd, int16_t nn)
{
    int rank[29], idx = 0;
    uint8_t unit[29], row[62];
    for (int id = 0; id < 29; ++id) {
        if (id == 5 || id == 28)
            continue;
        w2c_armytypeLookup(types, id, row);
        if (!word(row, 48))
            continue;
        int score = word(row, 22) + 3 * (word(row, 40) + word(row, 42) + word(row, 44) + word(row, 46)) +
                    2 * (word(row, 52) + word(row, 54)) + word(row, 28) / 5;
        int j = idx++;
        for (; j > 0 && score < rank[j - 1]; --j) {
            rank[j] = rank[j - 1];
            unit[j] = unit[j - 1];
        }
        rank[j] = score;
        unit[j] = (uint8_t)id;
    }
    if (!idx)
        return;
    int last = idx - 1;
    for (int i = 0; i < nr; ++i) {
        rich[i] = unit[last];
        if (last > 0)
            --last;
    }
    for (int i = 0; i < nd; ++i) {
        distant[i] = unit[last];
        if (last > 0)
            --last;
    }
    /* The DOS index starts at zero and only increments when already positive. */
    for (int i = 0; i < nn; ++i)
        nearby[i] = unit[0];
}

static int near_capital(const W2cTurn *t, W2cPoint point)
{
    for (int i = 0; i < 8; ++i)
        if (t->active[i] && w2c_lordsDistance(t->home[i].x, t->home[i].y, point.x, point.y) < 15)
            return 1;
    return 0;
}

int w2c_setupRandomSites(W2cStartup *startup, W2cSiteSetup *s)
{
    W2cTurn *t = startup->turn;
    int n = t->world->site_count, eligible = 0;
    if (n < 0 || n > 40)
        return 0;
    uint8_t used[40] = {0};
    uint8_t rich_guards[4] = {25, 23, 27, 19}, distant_guards[3] = {24, 20, 26}, nearby_guards[2] = {22, 20};
    static const uint8_t rich_contents[3] = {5, 5, 4}, distant_contents[5] = {3, 4, 5, 3, 4},
                         nearby_contents[3] = {3, 4, 5};
    int latest = t->world->selection->movement->search->edition == W2C_CLASSIC_111;
    if (latest)
        w2c_rankSiteGuardians(startup->unit_records, rich_guards, distant_guards, nearby_guards, 4, 3, 2);
    for (int i = 0; i < n; ++i)
        eligible += s->sites[i].type != 1;
    if (eligible < n * 3 / 10)
        return 0;
    w2c_markRichSites(t, s);
    int reserved = n * 2 / 10;
    if (!w2c_loadItemPool(s, reserved))
        return 0;
    int active_reserved = w2c_dice(s->random, 2, 3, 1);
    if (active_reserved > reserved)
        active_reserved = reserved;
    for (int i = 0; i < n; ++i) {
        W2cPoint p = s->sites[i].position;
        t->world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x] &= 0xbfff;
        used[i] = (uint8_t)(s->sites[i].type == 1);
    }
    int limit = n / 3 + w2c_dice(s->random, 1, 5, -3) + 8;
    if (limit > 22)
        limit = 22;
    /* The original early editions retry forever when presented with an impossible pool. */
    if (!latest) {
        int available[2] = {0, 0};
        for (int i = 0; i < n; ++i)
            if (!used[i])
                ++available[s->sites[i].rich != 0];
        for (int i = 8; i < limit; ++i)
            if (i < 8 + active_reserved || i >= 8 + reserved)
                if (--available[w2c_itemReserved(&s->items[i])] < 0)
                    return 0;
    }
    for (int i = 8; i < 22; ++i) {
        W2cItem *item = &s->items[i];
        item->location = 0;
        if (i >= limit || (i >= 8 + active_reserved && i < 8 + reserved))
            continue;
        int rare = w2c_itemReserved(item), attempts = 0, j;
        if (!n || (rare && n * 3 / 10 == 0))
            return 0;
        do {
            ++attempts;
            j = w2c_dice(s->random, 1, n, -1);
            if (rare != (s->sites[j].rich != 0))
                continue;
            if (!used[j]) {
                used[j] = 1;
                break;
            }
            if (latest && attempts >= 101)
                break;
        } while (1);
        item->carrier = (int16_t)j;
        if (!latest || attempts < 101) {
            item->location = 2;
            s->sites[j].type = 2;
            s->contents[j] = (uint8_t)i;
        }
    }
    for (int i = 0; i < n; ++i) {
        if (used[i])
            continue;
        W2cSite *site = &s->sites[i];
        if (site->rich)
            site->type = rich_contents[w2c_dice(s->random, 1, 3, -1)];
        else if (near_capital(t, site->position))
            site->type = nearby_contents[w2c_dice(s->random, 1, 3, -1)];
        else
            site->type = distant_contents[w2c_dice(s->random, 1, 5, -1)];
        s->contents[i] = 0;
    }
    for (int i = 0; i < n; ++i) {
        W2cSite *site = &s->sites[i];
        if (site->type == 1)
            s->guards[i] = 0;
        else if (site->type != 5)
            s->guards[i] = (uint8_t)w2c_dice(s->random, 1, 9, 0);
        else if (site->rich)
            s->guards[i] = rich_guards[w2c_dice(s->random, 1, 4, -1)];
        else if (near_capital(t, site->position))
            s->guards[i] = nearby_guards[w2c_dice(s->random, 1, 2, -1)];
        else
            s->guards[i] = distant_guards[w2c_dice(s->random, 1, 3, -1)];
    }
    return 1;
}
