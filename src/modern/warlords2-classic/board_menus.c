#include "board_state.h"
#include <stdio.h>
#include <string.h>
#include "production.h"
#include "city_conquest.h"
#include "computer.h"
#include "groups.h"
#include "hero_inventory.h"
#include "new_world.h"
#include "quests.h"
#include "sites.h"

int w2c_boardClamp(int position, int low, int high)
{
    return position < low ? low : position > high ? high : position;
}

static void refresh_city_menu(Board *b)
{
    while (GetMenuItemCount(b->city_menu) > 0)
        DeleteMenu(b->city_menu, 0, MF_BYPOSITION);
    if (b->city < 0) {
        AppendMenuA(b->city_menu, MF_GRAYED, 0, "Double-click an owned city");
        return;
    }
    const W2cCityProduction *q = &b->turn->production[b->city];
    char label[144];
    if (q->remaining > 0 && q->current >= 0 && q->current < 29)
        snprintf(label, sizeof(label), "%s: %s, %d turns remaining", b->names->city[b->city],
                 b->names->unit[q->current], q->remaining);
    else
        snprintf(label, sizeof(label), "%s: no production", b->names->city[b->city]);
    AppendMenuA(b->city_menu, MF_GRAYED, 0, label);
    AppendMenuA(b->city_menu, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < 4; ++i) {
        int unit = q->units[i];
        if (unit < 0 || unit >= 29)
            continue;
        snprintf(label, sizeof(label), "%s (%d turns, strength %d, movement %d, cost %d)",
                 b->names->unit[unit], q->time[i], q->strength[i], q->movement[i], q->cost[i]);
        AppendMenuA(b->city_menu, MF_STRING, SLOT1 + i, label);
    }
    AppendMenuA(b->city_menu, MF_STRING, STOP, "Stop production");
    AppendMenuA(b->city_menu, MF_SEPARATOR, 0, NULL);
    const char *delivery = "Local recruitment";
    if (q->vectoring) {
        if (q->vector_target.x == -2)
            delivery = "Planted standard";
        else {
            int target = w2c_getCityAt(b->turn, q->vector_target);
            delivery = target >= 0 ? b->names->city[target] : "Unavailable";
        }
    }
    snprintf(label, sizeof(label), "Delivery: %s", delivery);
    AppendMenuA(b->city_menu, MF_GRAYED, 0, label);
    UINT state = q->remaining > 0 ? MF_STRING : MF_GRAYED;
    AppendMenuA(b->city_menu, state, DELIVERY, "Choose delivery destination on map");
    AppendMenuA(b->city_menu, state, LOCAL, "Recruit locally");
}

static void refresh_hero_menu(Board *b)
{
    while (GetMenuItemCount(b->hero_menu) > 0)
        DeleteMenu(b->hero_menu, 0, MF_BYPOSITION);
    W2cTurn *t = b->turn;
    W2cArmyWorld *world = t->world;
    const W2cSelection *s = world->selection;
    W2cEconomy *inventory = &t->economy;
    if (s->leader && s->leader->position.x >= 0 && inventory->items) {
        int16_t count;
        int side = s->movement->search->current_side;
        w2c_armiesAtTile(world, s->leader->position, &count);
        for (int i = 0; i < count; ++i) {
            const W2cSelectedArmy *army = world->tile_armies[i];
            if (army->owner != side || army->type != 28)
                continue;
            int hero = (int)(army - world->armies);
            unsigned command = HERO_COMMAND + HERO_ACTIONS * hero;
            HMENU menu = CreatePopupMenu();
            char label[64];
            snprintf(label, sizeof(label), "Hero %d", hero);
            AppendMenuA(b->hero_menu, MF_POPUP, (UINT_PTR)menu, label);
            w2c_listHeroInventory(t, hero, 1);
            for (int j = 0; j < inventory->carried_count; ++j) {
                unsigned item = inventory->carried[j];
                int on_ground = inventory->items[item].location == 1;
                snprintf(label, sizeof(label), "%s %s", on_ground ? "Take" : "Drop", inventory->carried_names[j]);
                AppendMenuA(menu, MF_STRING, command + item + (on_ground ? TAKE_ITEM : 0), label);
            }
            if (!inventory->carried_count)
                AppendMenuA(menu, MF_GRAYED, 0, "No items carried or on this tile");
            const W2cItem *standard = &inventory->items[side];
            if (standard->location == 3 && standard->carrier == hero) {
                AppendMenuA(menu, MF_SEPARATOR, 0, NULL);
                AppendMenuA(menu, MF_STRING, command + PLANT_STANDARD, "Plant standard");
            }
        }
    }
    if (GetMenuItemCount(b->hero_menu) == 0)
        AppendMenuA(b->hero_menu, MF_GRAYED, 0, "Select a stack with an owned hero");
}

void w2c_boardGroupMenu(Board *b)
{
    while (GetMenuItemCount(b->group_menu) > 0)
        DeleteMenu(b->group_menu, 0, MF_BYPOSITION);
    W2cGroupPanel panel;
    W2cArmyWorld *world = b->turn->world;
    w2c_openGroupPanel(b->turn, &panel);
    if (!panel.count) {
        AppendMenuA(b->group_menu, MF_GRAYED, 0, "Select a stack on the map");
        return;
    }
    UINT multiple = panel.count > 1 ? MF_STRING : MF_GRAYED;
    AppendMenuA(b->group_menu, multiple, JOIN_GROUPS, "Join all armies on this tile");
    AppendMenuA(b->group_menu, multiple, SPLIT_GROUPS, "Separate all armies on this tile");
    AppendMenuA(b->group_menu, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < panel.count; ++i) {
        const W2cSelectedArmy *army = panel.army[i];
        const char *unit = army->type < 29 ? b->names->unit[army->type] : "Army";
        char label[80];
        snprintf(label, sizeof(label), "Army %d: %s (Group %d)", (int)(army - world->armies), unit, panel.group[i] + 1);
        HMENU menu = CreatePopupMenu();
        UINT checked = panel.selected[i] ? MF_CHECKED : MF_UNCHECKED;
        AppendMenuA(b->group_menu, MF_POPUP | checked, (UINT_PTR)menu, label);
        AppendMenuA(menu, MF_STRING, SELECT_GROUP + i, "Select this group");
        if (!panel.selected[i])
            AppendMenuA(menu, MF_STRING, TOGGLE_ARMY + i, "Add this army to the selected group");
        else if (world->group_count > 1)
            AppendMenuA(menu, MF_STRING, TOGGLE_ARMY + i, "Separate this army from the selected group");
    }
}

void w2c_boardRedraw(HWND window, Board *board)
{
    W2cTurn *t = board->turn;
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    W2cSearch *rules = s->movement->search;
    W2cMapView view = {0};
    W2cMapDisplay display = {0};
    W2cMapActors actors = {world->armies, s->leader, t->economy.items, &s->preview, world->army_count};
    board->center.x = (int16_t)w2c_boardClamp(board->center.x, 4, W2C_MAP_WIDTH - 5);
    board->center.y = (int16_t)w2c_boardClamp(board->center.y, 4, W2C_MAP_HEIGHT - 5);
    view.low.x = board->center.x - 4;
    view.low.y = board->center.y - 4;
    view.high.x = board->center.x + 4;
    view.high.y = board->center.y + 4;
    s->viewport = view.low;
    t->world_map->viewport = board->center;
    view.tiles = world->tiles;
    view.overlay = t->world_map->overlay;
    view.priorities = (const uint8_t *)world->strength;
    view.hidden = rules->hidden_map;
    w2c_clearFogTiles(&view);
    w2c_buildMapDisplay(&view, &actors, &display, board->center);
    W2cMapPainter painter = w2c_boardPainter(&board->graphics);
    int16_t refresh = 1;
    w2c_drawMapDisplay(rules->edition, &display, view.hidden, &refresh, &painter);
    for (unsigned y = 0; y < SIZE_PX; ++y) {
        uint8_t row[SIZE_PX];
        w2c_unpackPictureRow(&board->graphics.viewport, y, row);
        for (unsigned x = 0; x < SIZE_PX; ++x)
            board->pixels[y * SIZE_PX + x] = board->colors[row[x]];
    }
    char status[256], selected[96] = "";
    if (s->leader) {
        snprintf(selected, sizeof(selected), " | Army %d at %d,%d | Route %d,%d | Group size %d",
                 (int)(s->leader - world->armies), s->leader->position.x, s->leader->position.y,
                 s->leader->destination.x, s->leader->destination.y, world->group_count);
    }
    const char *prompt = board->choosing_delivery ? " | Click near an owned city or standard (Esc cancels)" : "";
    if (t->computer && t->computer->encounter_result)
        prompt = " | Computer battle awaits resolution";
    else if (t->computer && t->computer->combat && t->computer->combat->capture_pending)
        prompt = " | Choose city action from Orders";
    int quest_notice = t->computer && rules->current_side >= 0 && rules->current_side < 8 ?
                       t->computer->quest_notice[rules->current_side] : 0;
    if (!*prompt && quest_notice && !strstr(board->last_action, "Quest"))
        prompt = quest_notice > 0 ? " | Quest reward granted" : " | Quest failed";
    snprintf(status, sizeof(status), "Warlords II Classic | Round %u | Side %d | Map %d,%d%s%s%s",
             (unsigned)t->round, rules->current_side, board->center.x, board->center.y, selected,
             board->last_action, prompt);
    if (board->city >= 0) {
        size_t used = strlen(status);
        snprintf(status + used, sizeof(status) - used, " | City: %s", board->names->city[board->city]);
    }
    refresh_city_menu(board);
    refresh_hero_menu(board);
    HMENU orders = GetSubMenu(GetMenu(window), 0);
    EnableMenuItem(orders, BLESS, MF_BYCOMMAND | (w2c_selectedTemple(t) >= 0 ? MF_ENABLED : MF_GRAYED));
    EnableMenuItem(orders, SEARCH_RUIN, MF_BYCOMMAND | (w2c_selectedRuin(t) >= 0 ? MF_ENABLED : MF_GRAYED));
    EnableMenuItem(orders, REQUEST_QUEST, MF_BYCOMMAND | (w2c_canRequestTempleQuest(t) ? MF_ENABLED : MF_GRAYED));
    int quest = w2c_hasActiveQuest(t) || quest_notice;
    EnableMenuItem(orders, QUEST_REPORT, MF_BYCOMMAND | (quest ? MF_ENABLED : MF_GRAYED));
    SetWindowTextA(window, status);
    SetWindowTextA(board->status, status + strlen("Warlords II Classic | "));

    InvalidateRect(window, NULL, FALSE);
}

void w2c_boardReportQuest(Board *board)
{
    W2cTurn *t = board->turn;
    const W2cSearch *map = t->world->selection->movement->search;
    const W2cComputer *ai = t->computer;
    int side = map->current_side;
    if (!ai || side < 0 || side >= 8)
        return;
    if (!w2c_hasActiveQuest(t)) {
        if (ai->quest_notice[side] < 0)
            snprintf(board->last_action, sizeof(board->last_action), " | Quest failed");
        else if (ai->quest_notice[side] > 0) {
            char description[64] = "Reward awarded";
            int amount = ai->quest_reward_value[side];
            switch (ai->quest_reward_type[side]) {
            case W2C_QUEST_REWARD_ITEM:
                if (t->economy.items && amount >= 0 && amount < 22)
                    snprintf(description, sizeof(description), "Received %.20s", t->economy.items[amount].name);
                break;
            case W2C_QUEST_REWARD_SITE:
                if (amount >= 0 && amount < t->world->site_count) {
                    W2cPoint p = t->world->sites[amount].position;
                    snprintf(description, sizeof(description), "Revealed site at %d,%d", p.x, p.y);
                }
                break;
            case W2C_QUEST_REWARD_GOLD:
                snprintf(description, sizeof(description), "Received %d gold", amount);
                break;
            case W2C_QUEST_REWARD_ARMIES:
                snprintf(description, sizeof(description), "Received %d allies", amount);
                break;
            }
            snprintf(board->last_action, sizeof(board->last_action), " | Quest completed. %s", description);
        }
        return;
    }
    int target = ai->quest_target[side], goal = ai->quest_goal[side];
    int progress = ai->quest_progress[side], hero = ai->quest_hero[side];
    char description[80] = "See the temple for your objective";
    switch (ai->quest_type[side]) {
    case W2C_QUEST_HERO:
        snprintf(description, sizeof(description), "Defeat hero %d", target);
        break;
    case W2C_QUEST_ITEM:
        if (target >= 0 && target < 22 && t->economy.items)
            snprintf(description, sizeof(description), "Recover %.20s", t->economy.items[target].name);
        break;
    case W2C_QUEST_UNIT:
        if (target >= 0 && target < 29)
            snprintf(description, sizeof(description), "Defeat a unit of type %s", board->names->unit[target]);
        break;
    case W2C_QUEST_ARMIES:
        snprintf(description, sizeof(description), "Defeat %d armies of side %d (%d defeated)", goal, target, progress);
        break;
    case W2C_QUEST_OCCUPY:
    case W2C_QUEST_RAZE:
        if (target >= 0 && target < map->city_count)
            snprintf(description, sizeof(description), "%s %s",
                     ai->quest_type[side] == W2C_QUEST_RAZE ? "Raze" : "Occupy", board->names->city[target]);
        break;
    case W2C_QUEST_GOLD:
        snprintf(description, sizeof(description), "Pillage %d gold (%d collected)", goal, progress);
        break;
    }
    snprintf(board->last_action, sizeof(board->last_action), " | Quest for hero %d: %s", hero, description);
}
