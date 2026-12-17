#include "human_orders.h"
#include "combat.h"
#include "computer.h"
#include "groups.h"
#include "hero_inventory.h"
#include "new_world.h"
#include "path_cache.h"
#include "production.h"
#include "quests.h"
#include "search.h"

static W2cSelection *selection(const W2cTurn *t)
{
    return t->world->selection;
}

static const W2cSearch *rules(const W2cTurn *t)
{
    return t->world->selection->movement->search;
}

W2cOrdersState w2c_humanOrdersState(const W2cTurn *t)
{
    if (t->computer && t->computer->encounter_result)
        return W2C_ORDERS_BATTLE;
    if (t->computer && t->computer->combat && t->computer->combat->capture_pending)
        return W2C_ORDERS_CAPTURE;
    return W2C_ORDERS_OPEN;
}

int w2c_orderConquest(W2cTurn *t, W2cConquest choice)
{
    if (w2c_humanOrdersState(t) != W2C_ORDERS_CAPTURE)
        return 0;
    return w2c_finishConquest(t, t->computer->combat->last_city, choice);
}

int w2c_orderNext(W2cTurn *t)
{
    w2c_selectNextArmy(t);
    return selection(t)->leader != NULL;
}

int w2c_orderSkip(W2cTurn *t)
{
    if (selection(t)->leader)
        w2c_skipArmyGroup(t);
    else
        w2c_selectNextArmy(t);
    return selection(t)->leader != NULL;
}

int w2c_orderDefend(W2cTurn *t)
{
    return w2c_defendSelectedArmies(t);
}

int w2c_orderMove(W2cTurn *t, W2cPoint destination, int attack)
{
    if (!selection(t)->leader)
        return 0;
    int result = w2c_moveHumanSelection(t, destination);
    if (attack && result == 3)
        w2c_attackHostileArmy(t);
    if (attack && result == 5)
        w2c_attackCity(t);
    return result;
}

void w2c_orderMoveAll(W2cTurn *t)
{
    w2c_moveAssignedGroups(t);
}

int w2c_orderStep(W2cTurn *t, int direction)
{
    if (!selection(t)->leader || direction < 0 || direction > 7)
        return 0;
    return w2c_stepSelectedGroup(t, (uint8_t)direction);
}

int w2c_orderClearRoute(W2cTurn *t)
{
    W2cSelection *s = selection(t);
    if (!s->leader || s->leader->destination.x < 0 || s->leader->destination.y < 0)
        return 0;
    for (int i = 0; i < 8; ++i)
        if (s->armies[i])
            s->armies[i]->destination.x = s->armies[i]->destination.y = -1;
    s->preview.count = 0;
    return 1;
}

int w2c_orderDeselect(W2cTurn *t)
{
    W2cSelection *s = selection(t);
    if (!s->leader)
        return 0;
    s->leader = NULL;
    return 1;
}

int w2c_orderSelectAt(W2cTurn *t, W2cPoint tile)
{
    int16_t count;
    W2cSelectedArmy *army = w2c_armiesAtTile(t->world, tile, &count);
    if (!army || army->owner != rules(t)->current_side)
        return 0;
    return w2c_selectArmyGroup(t, army);
}

int w2c_orderRoute(W2cTurn *t, W2cPoint tile)
{
    if (!selection(t)->leader || !w2c_humanRouteTileVisible(t, tile))
        return 0;
    return w2c_orderSelectedArmyToTile(selection(t), tile, 1);
}

int w2c_orderGroup(W2cTurn *t, W2cGroupOrder order, int slot)
{
    W2cGroupPanel panel;
    w2c_openGroupPanel(t, &panel);
    if (!panel.count)
        return 0;
    switch (order) {
    case W2C_GROUP_JOIN: w2c_joinTileGroups(t, &panel); break;
    case W2C_GROUP_SPLIT: w2c_splitTileGroups(t, &panel); break;
    case W2C_GROUP_SELECT: w2c_selectGroupPortrait(t, &panel, slot); break;
    case W2C_GROUP_TOGGLE: w2c_toggleGroupArmy(t, &panel, slot); break;
    }
    selection(t)->preview.count = 0;
    return 1;
}

int w2c_orderHero(W2cTurn *t, int hero, W2cHeroOrder order, int item)
{
    W2cSelection *s = selection(t);
    int changed;
    if (order == W2C_HERO_PLANT)
        return w2c_plantStandard(t, hero);
    if (order == W2C_HERO_TAKE)
        changed = w2c_takeHeroItem(t, hero, item);
    else
        changed = w2c_dropHeroItem(t, hero, item);
    if (changed && s->leader) {
        int status = s->status, bonus = s->bonus;
        w2c_stackMovementMode(t);
        if (s->status != status || s->bonus != bonus)
            s->preview.count = 0;
    }
    return changed;
}

int w2c_orderBless(W2cTurn *t)
{
    int16_t temple = w2c_selectedTemple(t);
    return temple < 0 ? -1 : w2c_blessArmiesAtTemple(t, temple);
}

W2cRuinResult w2c_orderSearchRuin(W2cTurn *t, int16_t *reward)
{
    return w2c_searchRuin(t, reward);
}

int w2c_orderRequestQuest(W2cTurn *t)
{
    if (!w2c_canRequestTempleQuest(t))
        return -1;
    return w2c_assignTempleQuest(t, 0) ? 1 : 0;
}

W2cSearchOrder w2c_orderSiteSearch(W2cTurn *t, int16_t *value, W2cRuinResult *found)
{
    int16_t temple = w2c_selectedTemple(t), ruin = w2c_selectedRuin(t);
    *value = 0;
    *found = W2C_RUIN_NONE;
    if (!t->selected_hero) {
        if (temple < 0)
            return W2C_SEARCH_NONE;
        *value = w2c_blessArmiesAtTemple(t, temple);
        return W2C_SEARCH_BLESSED;
    }
    if (ruin >= 0) {
        *found = w2c_searchRuin(t, value);
        return W2C_SEARCH_RUIN;
    }
    if (temple >= 0)
        return W2C_SEARCH_TEMPLE;
    const W2cSelectedArmy *leader = selection(t)->leader;
    int16_t site = leader ? w2c_siteAt(t->world, leader->position) : -1;
    return site >= 0 && t->world->sites[site].type == 3 && leader->movement_points > 0 ? W2C_SEARCH_SAGE
                                                                                        : W2C_SEARCH_NONE;
}

int w2c_ownCity(const W2cTurn *t, int city)
{
    const W2cSearch *map = rules(t);
    return city >= 0 && city < map->city_count && map->cities[city].owner == map->current_side;
}

int w2c_canOrderDelivery(const W2cTurn *t, int city)
{
    return w2c_ownCity(t, city) && t->production[city].remaining > 0;
}

int w2c_orderProduction(W2cTurn *t, int city, int slot, int16_t *choice)
{
    if (!w2c_ownCity(t, city) || slot > 3)
        return 0;
    W2cCityProduction *q = &t->production[city];
    if (slot < 0)
        w2c_stopCityProduction(q, choice);
    else if (q->units[slot] >= 0)
        w2c_selectCityProductionSlot(q, (int16_t)slot, choice);
    else
        return 0;
    return 1;
}

int w2c_orderDelivery(W2cTurn *t, int city, W2cPoint tile)
{
    if (!w2c_canOrderDelivery(t, city))
        return 0;
    w2c_handleCityDeliveryClick(t, (int16_t)city, tile);
    return 1;
}

int w2c_orderEndTurn(W2cTurn *t)
{
    if (t->game_over || w2c_humanOrdersState(t) != W2C_ORDERS_OPEN)
        return 0;
    w2c_endTurn(t);
    return 1;
}

/* 18a9:0896 after its screen checks, for a tile of the tactical map. bios_mods are the BIOS keyboard flags
 * (0:0x417): Shift (bits 0-1) asks the military advisor about an enemy next to the army, Ctrl (bit 2) selects
 * the stack under the mouse rather than moving onto it, Alt (bit 3) sets a route. */
W2cClickMode w2c_mapClickModeModifiers(const W2cTurn *t, W2cPoint tile, uint8_t bios_mods)
{
    const W2cSelection *s = selection(t);
    const W2cSearch *map = rules(t);
    int side = map->current_side;
    if (t->levels[side] != 0 || tile.x < 0 || tile.y < 0 || tile.x >= W2C_MAP_WIDTH || tile.y >= W2C_MAP_HEIGHT)
        return W2C_CLICK_NONE;
    unsigned at = (unsigned)tile.y * W2C_MAP_WIDTH + tile.x;
    uint16_t word = t->world->tiles[at];
    int owner = (word >> 8) & 15, occupied = (word >> 12) & 1, ground = s->movement->map.classes[word & 0xff];
    const W2cSelectedArmy *sel = s->leader;
    int distance = 0, from = 7;
    if (sel) {
        W2cMapDistance measure = s->movement->distance ? s->movement->distance : w2c_lordsDistance;
        distance = measure(tile.x, tile.y, sel->position.x, sel->position.y);
        from = s->movement->map.classes[t->world->tiles[(unsigned)sel->position.y * W2C_MAP_WIDTH + sel->position.x] & 0xff];
    }
    int passable = !sel || s->status == 2 ? 1 : s->movement->map.move_cost[ground];
    if (t->world_map && (t->world_map->overlay[at] & 0x1f))
        passable = 1;
    if (!w2c_humanRouteTileVisible(t, tile) || passable <= 0)
        return W2C_CLICK_DRAG;
    W2cClickMode move = s->status != 2 && (ground == 2 || ground == 3) ? W2C_CLICK_SAIL : W2C_CLICK_MOVE;
    int shift = bios_mods & 3, ctrl = bios_mods & 4, alt = bios_mods & 8;
    int enemy = sel && distance < 2 && owner != side && (ground == 10 || occupied);
    if (shift) {
        if (enemy && t->world_map && t->world_map->military_advisor)
            return W2C_CLICK_ADVISOR;
    } else {
        if (occupied && owner == side && !ctrl)
            return alt ? W2C_CLICK_ROUTE : !sel || distance < 1 ? W2C_CLICK_SELECT : move;
        if (enemy) {
            int afloat = (sel->flags & 0x1000) != 0;
            int boards = !afloat || s->status != 1 || from != 3 || ground == 3 || ground == 2 || ground == 10 ||
                         ground == 1;
            int lands = afloat || s->status != 1 || ground != 3 || from == 3 || from == 2 || from == 10 || from == 1;
            if (boards && lands) {
                int stance = owner < 8 ? t->diplomacy[side * 8 + owner] & 3 : 0;
                int talks = t->world_map && t->world_map->diplomacy_enabled;
                if (talks && owner != 15 && (ground != 10 || stance != 2) &&
                    ((ground == 10 && stance != 2) || stance == 0))
                    return W2C_CLICK_ATTACK_ALLY;
                return W2C_CLICK_ATTACK;
            }
        }
        if (sel && (owner == side || (owner == 15 && ground != 10))) {
            if (alt)
                return W2C_CLICK_ROUTE;
            return distance > 0 && ctrl && occupied ? W2C_CLICK_SELECT : move;
        }
    }
    if (ground == 10)
        return W2C_CLICK_CITY;
    return ground == 11 ? W2C_CLICK_SITE : W2C_CLICK_DRAG;
}

/* With no Shift, Ctrl or Alt held. */
W2cClickMode w2c_mapClickMode(const W2cTurn *t, W2cPoint tile)
{
    return w2c_mapClickModeModifiers(t, tile, 0);
}

/* 740d:0000 for a left click (button 1). */
W2cClickMode w2c_orderMapClick(W2cTurn *t, W2cPoint tile)
{
    W2cClickMode mode = w2c_mapClickMode(t, tile);
    switch (mode) {
    case W2C_CLICK_SAIL:
    case W2C_CLICK_MOVE:
        w2c_moveHumanSelection(t, tile);
        break;
    case W2C_CLICK_SELECT:
        w2c_orderSelectAt(t, tile);
        break;
    case W2C_CLICK_ATTACK:
    case W2C_CLICK_ATTACK_ALLY:
        t->world->encounter = tile;  /* attack_tile(x, y) */
        if (w2c_getCityAt(t, tile) >= 0)
            w2c_attackCity(t);
        else
            w2c_attackHostileArmy(t);
        break;
    default:
        break;
    }
    return mode;
}
