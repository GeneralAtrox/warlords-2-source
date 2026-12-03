#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "board_window.h"
#include "board_graphics.h"
#include "production.h"
#include "city_conquest.h"
#include "groups.h"
#include "hero_inventory.h"
#include "new_world.h"
#include "quests.h"
#include "sites.h"

enum { SIZE_PX = W2C_VIEW_SIZE * W2C_TILE_PIXELS };
typedef struct {
    W2cTurn *turn;
    W2cBoardGraphics graphics;
    W2cPoint center;
    char last_action[112];
    HWND status;
    HMENU city_menu, hero_menu, group_menu;
    const W2cBoardNames *names;
    int city, choosing_delivery;
    int16_t city_choice;
    BITMAPINFO bitmap;
    uint32_t pixels[SIZE_PX * SIZE_PX], colors[16];
} Board;

static int clamp(int position, int low, int high)
{
    return position < low ? low : position > high ? high : position;
}

enum { NEXT = 1, MOVE, ALL, DEFEND, END_TURN, OCCUPY, PILLAGE, SACK, RAZE, SLOT1, SLOT4 = SLOT1 + 3, STOP, DELIVERY, LOCAL };
enum { BLESS = LOCAL + 1, REQUEST_QUEST, QUEST_REPORT, JOIN_GROUPS, SPLIT_GROUPS, SELECT_GROUP,
       TOGGLE_ARMY = SELECT_GROUP + 8, GROUP_END = TOGGLE_ARMY + 8, SEARCH_RUIN = GROUP_END + 1 };
enum { HERO_COMMAND = 100, TAKE_ITEM = 22, PLANT_STANDARD = 2 * TAKE_ITEM, HERO_ACTIONS = PLANT_STANDARD + 1 };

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

static void refresh_group_menu(Board *b)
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

static void redraw(HWND window, Board *board)
{
    W2cTurn *t = board->turn;
    W2cArmyWorld *world = t->world;
    W2cSelection *s = world->selection;
    W2cSearch *rules = s->movement->search;
    W2cMapView view = {0};
    W2cMapDisplay display = {0};
    W2cMapActors actors = {world->armies, s->leader, t->economy.items, &s->preview, world->army_count};
    board->center.x = (int16_t)clamp(board->center.x, 4, W2C_MAP_WIDTH - 5);
    board->center.y = (int16_t)clamp(board->center.y, 4, W2C_MAP_HEIGHT - 5);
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

static void order_hero(Board *board, unsigned command)
{
    W2cTurn *t = board->turn;
    W2cSelection *s = t->world->selection;
    int hero = (command - HERO_COMMAND) / HERO_ACTIONS;
    unsigned action = (command - HERO_COMMAND) % HERO_ACTIONS;
    const char *message;
    int changed;
    if (action == PLANT_STANDARD) {
        changed = w2c_plantStandard(t, hero);
        message = changed ? "Planted standard" : "Cannot plant the standard here";
    } else if (action >= TAKE_ITEM) {
        changed = w2c_pickUpHeroItem(t, hero, action - TAKE_ITEM);
        message = changed ? "Picked up item" : "Item unavailable to this hero";
    } else {
        changed = w2c_dropHeroItem(t, hero, action);
        message = changed ? "Dropped item" : "Item unavailable to this hero";
    }
    if (changed && s->leader && action != PLANT_STANDARD) {
        int status = s->status, bonus = s->bonus;
        w2c_stackMovementMode(t);
        if (s->status != status || s->bonus != bonus)
            s->preview.count = 0;
    }
    snprintf(board->last_action, sizeof(board->last_action), " | %s", message);
}

static void order_group(W2cTurn *t, unsigned command)
{
    W2cGroupPanel panel;
    w2c_openGroupPanel(t, &panel);
    if (!panel.count)
        return;
    if (command == JOIN_GROUPS)
        w2c_joinTileGroups(t, &panel);
    else if (command == SPLIT_GROUPS)
        w2c_splitTileGroups(t, &panel);
    else if (command >= TOGGLE_ARMY)
        w2c_toggleGroupArmy(t, &panel, command - TOGGLE_ARMY);
    else if (command >= SELECT_GROUP)
        w2c_selectGroupPortrait(t, &panel, command - SELECT_GROUP);
    t->world->selection->preview.count = 0;
}

static void report_quest(Board *board)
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

static void order(Board *board, unsigned command)
{
    W2cTurn *t = board->turn;
    W2cSelection *s = t->world->selection;
    if (t->computer && t->computer->encounter_result)
        return;
    W2cCombat *combat = t->computer ? t->computer->combat : NULL;
    if (combat && combat->capture_pending) {
        if (command >= OCCUPY && command <= RAZE)
            w2c_finishConquest(t, combat->last_city, (W2cConquest)(command - OCCUPY));
        return;
    }
    board->last_action[0] = 0;
    board->choosing_delivery = 0;
    if (command >= HERO_COMMAND) {
        order_hero(board, command);
        return;
    }
    if (command >= JOIN_GROUPS && command < GROUP_END) {
        order_group(t, command);
        return;
    }
    if (command == DELIVERY || command == LOCAL) {
        const W2cSearch *map = s->movement->search;
        if (board->city < 0 || map->cities[board->city].owner != map->current_side ||
            t->production[board->city].remaining <= 0)
            return;
        if (command == DELIVERY)
            board->choosing_delivery = 1;
        else
            w2c_handleCityDeliveryClick(t, (int16_t)board->city, map->cities[board->city].position);
        return;
    }
    if (command >= SLOT1 && command <= STOP) {
        if (board->city >= 0 &&
            s->movement->search->cities[board->city].owner == s->movement->search->current_side) {
            W2cCityProduction *q = &t->production[board->city];
            if (command == STOP)
                w2c_stopCityProduction(q, &board->city_choice);
            else if (q->units[command - SLOT1] >= 0)
                w2c_selectCityProductionSlot(q, (int16_t)(command - SLOT1), &board->city_choice);
        }
        return;
    }
    switch (command) {
    case NEXT:
        w2c_selectNextArmy(t);
        if (s->leader)
            board->center = s->leader->position;
        break;
    case MOVE:
        if (s->leader && s->leader->destination.x >= 0) {
            W2cPoint dest = s->leader->destination;
            W2cSelectedArmy *army = s->leader;
            int result = w2c_moveHumanSelection(t, dest);
            if (result == 3)
                w2c_attackHostileArmy(t);
            if (result == 5)
                w2c_attackCity(t);
            if (army->position.x >= 0)
                snprintf(board->last_action, sizeof(board->last_action), " | Army %d finished at %d,%d",
                         (int)(army - t->world->armies), army->position.x, army->position.y);
            if (s->leader)
                board->center = s->leader->position;
        }
        break;
    case ALL:
        w2c_moveAssignedGroups(t);
        break;
    case DEFEND:
        if (s->leader)
            w2c_defendSelectedArmies(t);
        break;
    case BLESS: {
        int16_t temple = w2c_selectedTemple(t);
        if (temple >= 0) {
            int count = w2c_blessArmiesAtTemple(t, temple);
            if (count)
                snprintf(board->last_action, sizeof(board->last_action), " | Temple blessed %d %s", count,
                         count == 1 ? "army" : "armies");
            else
                snprintf(board->last_action, sizeof(board->last_action), " | No new blessings at this temple");
        }
        break;
    }
    case SEARCH_RUIN: {
        int16_t reward = 0;
        switch (w2c_searchRuin(t, &reward)) {
        case W2C_RUIN_EMPTY:
            snprintf(board->last_action, sizeof(board->last_action), " | The ruin is empty");
            break;
        case W2C_RUIN_ITEM:
            snprintf(board->last_action, sizeof(board->last_action), " | Found %.20s on this tile",
                     t->economy.items[reward].name);
            break;
        case W2C_RUIN_GOLD:
            snprintf(board->last_action, sizeof(board->last_action), " | Found %d gold", reward);
            break;
        case W2C_RUIN_ALLIES:
            snprintf(board->last_action, sizeof(board->last_action), " | Found %d allied %s", reward,
                     reward == 1 ? "army" : "armies");
            break;
        case W2C_RUIN_HERO_LOST:
            snprintf(board->last_action, sizeof(board->last_action), " | The guardian killed your hero");
            break;
        case W2C_RUIN_NONE:
            break;
        }
        break;
    }
    case REQUEST_QUEST:
        if (w2c_canRequestTempleQuest(t)) {
            if (w2c_assignTempleQuest(t, 0))
                report_quest(board);
            else
                snprintf(board->last_action, sizeof(board->last_action), " | No quest available at this temple");
        }
        break;
    case QUEST_REPORT:
        report_quest(board);
        break;
    case END_TURN:
        board->city = -1;
        w2c_endTurn(t);
        board->center = t->world_map->viewport;
        break;
    }
}

static void paint_client(HDC dc, const Board *b)
{
    SetDIBitsToDevice(dc, 0, 0, SIZE_PX, SIZE_PX, 0, 0, 0, SIZE_PX, b->pixels, &b->bitmap, DIB_RGB_COLORS);
}

static LRESULT CALLBACK board_proc(HWND window, UINT message, WPARAM key, LPARAM param)
{
    Board *b = (Board *)GetWindowLongPtr(window, GWLP_USERDATA);
    if (message == WM_NCCREATE) {
        b = (Board *)((CREATESTRUCT *)param)->lpCreateParams;
        SetWindowLongPtr(window, GWLP_USERDATA, (LONG_PTR)b);
    }
    if (!b)
        return DefWindowProc(window, message, key, param);
    W2cTurn *t = b->turn;
    W2cSelection *s = t->world->selection;
    switch (message) {
    case WM_PRINT:
    case WM_PRINTCLIENT:
        paint_client((HDC)key, b);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(window, &ps);
        paint_client(dc, b);
        EndPaint(window, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN: {
        int x = GET_X_LPARAM(param), y = GET_Y_LPARAM(param);
        if (x < 0 || y < 0 || x >= SIZE_PX || y >= SIZE_PX ||
            (t->computer && (t->computer->encounter_result ||
                             (t->computer->combat && t->computer->combat->capture_pending))))
            return 0;
        W2cPoint tile = {(int16_t)(s->viewport.x + x / W2C_TILE_PIXELS), (int16_t)(s->viewport.y + y / W2C_TILE_PIXELS)};
        if (b->choosing_delivery) {
            if (message == WM_LBUTTONDOWN)
                w2c_handleCityDeliveryClick(t, (int16_t)b->city, tile);
            b->choosing_delivery = 0;
            break;
        }
        if (!w2c_humanRouteTileVisible(t, tile))
            return 0;
        if (message == WM_LBUTTONDBLCLK) {
            int city = w2c_getCityAt(t, tile);
            b->city =
                city >= 0 && s->movement->search->cities[city].owner == s->movement->search->current_side
                    ? city
                    : -1;
            if (b->city >= 0) {
                const W2cCityProduction *q = &t->production[city];
                b->city_choice = q->remaining > 0 ? q->current : -1;
            }
        } else if (message == WM_LBUTTONDOWN) {
            int16_t count;
            W2cSelectedArmy *army = w2c_armiesAtTile(t->world, tile, &count);
            if (army && army->owner == s->movement->search->current_side)
                w2c_selectArmyGroup(t, army);
        } else if (s->leader) {
            w2c_orderSelectedArmyToTile(s, tile, 1);
        }
        break;
    }
    case WM_COMMAND:
        order(b, LOWORD(key));
        break;
    case WM_INITMENUPOPUP:
        if ((HMENU)key == b->group_menu)
            refresh_group_menu(b);
        return 0;
    case WM_KEYDOWN:
        switch (key) {
        case VK_ESCAPE:
            b->choosing_delivery = 0;
            break;
        case VK_LEFT:
            --b->center.x;
            break;
        case VK_RIGHT:
            ++b->center.x;
            break;
        case VK_UP:
            --b->center.y;
            break;
        case VK_DOWN:
            ++b->center.y;
            break;
        case 'N':
            order(b, NEXT);
            break;
        case 'M':
            order(b, MOVE);
            break;
        case 'Z':
            order(b, SEARCH_RUIN);
            break;
        case 'E':
            order(b, END_TURN);
            break;
        default:
            return DefWindowProc(window, message, key, param);
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(window, message, key, param);
    }
    redraw(window, b);
    return 0;
}

int w2c_playBoardWindow(W2cTurn *turn, const char *army_file, const W2cBoardNames *labels)
{
    char install[MAX_PATH], *filename;
    DWORD len = GetFullPathNameA(army_file, MAX_PATH, install, &filename);
    if (!len || len >= MAX_PATH || !filename || filename <= install)
        return 0;
    filename[-1] = 0;
    char *folder = strrchr(install, '\\');
    int terrain;
    char extra;
    if (!folder || _strnicmp(folder + 1, "TERRAIN", 7) ||
        sscanf(folder + 8, "%d%c", &terrain, &extra) != 1 || terrain < 0) {
        fputs("For board play, use ARMYTYPE.DAT inside the Classic installation's TERRAIN folder.\n",
              stderr);
        return 0;
    }
    folder[1] = 0;
    Board *b = calloc(1, sizeof(*b));
    if (!b)
        return 0;
    int ok = 0;
    b->turn = turn;
    b->city = -1;
    b->names = labels;
    b->center = turn->world_map->viewport;
    if (!w2c_loadBoardGraphics(&b->graphics, install, terrain,
                               turn->world->selection->movement->search->edition)) {
        fprintf(stderr, "Missing or invalid Classic board pictures or palette in %s.\n", install);
        goto done;
    }
    for (unsigned i = 0; i < 16; ++i) {
        const uint8_t *c = b->graphics.palette.colors[i];
        b->colors[i] = ((unsigned)c[0] * 255 / 63 << 16) | ((unsigned)c[1] * 255 / 63 << 8) |
                       ((unsigned)c[2] * 255 / 63);
    }
    BITMAPINFOHEADER *h = &b->bitmap.bmiHeader;
    h->biSize = sizeof(*h);
    h->biWidth = SIZE_PX;
    h->biHeight = -SIZE_PX;
    h->biPlanes = 1;
    h->biBitCount = 32;
    WNDCLASSA wc = {0};
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = "W2ClassicBoard";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = board_proc;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    if (!RegisterClassA(&wc))
        goto done;
    HMENU bar = CreateMenu(), menu = CreatePopupMenu();
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)menu, "&Orders");
    static const char *names[] = {"Next army (N)", "Follow route (M)", "Move all assigned groups",
                                  "Defend",        "End turn (E)",     "Occupy city",
                                  "Pillage city",  "Sack city",        "Raze city"};
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        AppendMenuA(menu, MF_STRING, i + 1, names[i]);
    AppendMenuA(menu, MF_GRAYED, BLESS, "Bless at temple");
    AppendMenuA(menu, MF_GRAYED, SEARCH_RUIN, "Search ruin");
    AppendMenuA(menu, MF_GRAYED, REQUEST_QUEST, "Request a temple quest");
    AppendMenuA(menu, MF_GRAYED, QUEST_REPORT, "Current quest");
    b->city_menu = CreatePopupMenu();
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)b->city_menu, "&City");
    b->hero_menu = CreatePopupMenu();
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)b->hero_menu, "&Hero");
    b->group_menu = CreatePopupMenu();
    AppendMenuA(b->group_menu, MF_GRAYED, 0, "Select a stack on the map");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)b->group_menu, "&Group");
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, SIZE_PX, SIZE_PX + 84};
    AdjustWindowRect(&r, style, TRUE);
    HWND w = CreateWindowA(wc.lpszClassName, "Warlords II Classic", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, NULL, bar, wc.hInstance, b);
    if (w) {
        b->status = CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 4, SIZE_PX + 3, SIZE_PX - 8, 42, w,
                                  NULL, wc.hInstance, NULL);
        CreateWindowA("STATIC",
                      "Left click to select. Right click to set a route.\r\nM moves. Arrows scroll. "
                      "Double-click a city for City orders.",
                      WS_CHILD | WS_VISIBLE, 4, SIZE_PX + 45, SIZE_PX - 8, 38, w, NULL, wc.hInstance, NULL);
        redraw(w, b);
        ShowWindow(w, SW_SHOWDEFAULT);
        MSG msg;
        int result;
        while ((result = GetMessage(&msg, NULL, 0, 0)) > 0) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        ok = result == 0;
    } else
        DestroyMenu(bar);
    UnregisterClassA(wc.lpszClassName, wc.hInstance);
done:
    w2c_freeBoardGraphics(&b->graphics);
    free(b);
    return ok;
}
