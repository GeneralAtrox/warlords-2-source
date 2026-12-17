#include "board_state.h"
#include <windowsx.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "human_orders.h"
#include "new_world.h"

static void order_hero(Board *board, unsigned command)
{
    int hero = (command - HERO_COMMAND) / HERO_ACTIONS;
    unsigned action = (command - HERO_COMMAND) % HERO_ACTIONS;
    const char *message;
    if (action == PLANT_STANDARD)
        message = w2c_orderHero(board->turn, hero, W2C_HERO_PLANT, 0) ? "Planted standard"
                                                                        : "Cannot plant the standard here";
    else if (action >= TAKE_ITEM)
        message = w2c_orderHero(board->turn, hero, W2C_HERO_TAKE, (int)action - TAKE_ITEM)
                      ? "Picked up item" : "Item unavailable to this hero";
    else
        message = w2c_orderHero(board->turn, hero, W2C_HERO_DROP, (int)action) ? "Dropped item"
                                                                                : "Item unavailable to this hero";
    snprintf(board->last_action, sizeof(board->last_action), " | %s", message);
}

static void order_group(W2cTurn *t, unsigned command)
{
    if (command == JOIN_GROUPS)
        w2c_orderGroup(t, W2C_GROUP_JOIN, 0);
    else if (command == SPLIT_GROUPS)
        w2c_orderGroup(t, W2C_GROUP_SPLIT, 0);
    else if (command >= TOGGLE_ARMY)
        w2c_orderGroup(t, W2C_GROUP_TOGGLE, (int)(command - TOGGLE_ARMY));
    else
        w2c_orderGroup(t, W2C_GROUP_SELECT, (int)(command - SELECT_GROUP));
}

static void order(Board *board, unsigned command)
{
    W2cTurn *t = board->turn;
    W2cSelection *s = t->world->selection;
    W2cOrdersState state = w2c_humanOrdersState(t);
    if (state == W2C_ORDERS_BATTLE)
        return;
    if (state == W2C_ORDERS_CAPTURE) {
        if (command >= OCCUPY && command <= RAZE)
            w2c_orderConquest(t, (W2cConquest)(command - OCCUPY));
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
        if (!w2c_canOrderDelivery(t, board->city))
            return;
        if (command == DELIVERY)
            board->choosing_delivery = 1;
        else
            w2c_orderDelivery(t, board->city, s->movement->search->cities[board->city].position);
        return;
    }
    if (command >= SLOT1 && command <= STOP) {
        w2c_orderProduction(t, board->city, command == STOP ? -1 : (int)(command - SLOT1), &board->city_choice);
        return;
    }
    switch (command) {
    case NEXT:
        w2c_orderNext(t);
        if (s->leader)
            board->center = s->leader->position;
        break;
    case MOVE:
        if (s->leader && s->leader->destination.x >= 0) {
            W2cPoint dest = s->leader->destination;
            W2cSelectedArmy *army = s->leader;
            w2c_orderMove(t, dest, 1);
            if (army->position.x >= 0)
                snprintf(board->last_action, sizeof(board->last_action), " | Army %d finished at %d,%d",
                         (int)(army - t->world->armies), army->position.x, army->position.y);
            if (s->leader)
                board->center = s->leader->position;
        }
        break;
    case ALL:
        w2c_orderMoveAll(t);
        break;
    case DEFEND:
        w2c_orderDefend(t);
        break;
    case BLESS: {
        int count = w2c_orderBless(t);
        if (count >= 0) {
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
        switch (w2c_orderSearchRuin(t, &reward)) {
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
    case REQUEST_QUEST: {
        int quest = w2c_orderRequestQuest(t);
        if (quest > 0)
            w2c_boardReportQuest(board);
        else if (!quest)
            snprintf(board->last_action, sizeof(board->last_action), " | No quest available at this temple");
        break;
    }
    case QUEST_REPORT:
        w2c_boardReportQuest(board);
        break;
    case END_TURN:
        board->city = -1;
        w2c_orderEndTurn(t);
        board->center = t->world_map->viewport;
        break;
    }
}

static void paint_client(HDC dc, const Board *b)
{
    SetDIBitsToDevice(dc, 0, 0, SIZE_PX, SIZE_PX, 0, 0, 0, SIZE_PX, b->pixels, &b->bitmap, DIB_RGB_COLORS);
}

static int w2c_handleGameKeyPress(Board *b, WPARAM key)
{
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
        return 0;
    }
    return 1;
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
        if (x < 0 || y < 0 || x >= SIZE_PX || y >= SIZE_PX || w2c_humanOrdersState(t) != W2C_ORDERS_OPEN)
            return 0;
        W2cPoint tile = {(int16_t)(s->viewport.x + x / W2C_TILE_PIXELS), (int16_t)(s->viewport.y + y / W2C_TILE_PIXELS)};
        if (b->choosing_delivery) {
            if (message == WM_LBUTTONDOWN)
                w2c_orderDelivery(t, b->city, tile);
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
            w2c_orderSelectAt(t, tile);
        } else {
            w2c_orderRoute(t, tile);
        }
        break;
    }
    case WM_COMMAND:
        order(b, LOWORD(key));
        break;
    case WM_INITMENUPOPUP:
        if ((HMENU)key == b->group_menu)
            w2c_boardGroupMenu(b);
        return 0;
    case WM_KEYDOWN:
        if (!w2c_handleGameKeyPress(b, key))
            return DefWindowProc(window, message, key, param);
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(window, message, key, param);
    }
    w2c_boardRedraw(window, b);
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
    char *end = NULL;
    long terrain = folder && !_strnicmp(folder + 1, "TERRAIN", 7) ? strtol(folder + 8, &end, 10) : -1;
    if (!end || end == folder + 8 || *end || terrain < 0 || terrain > INT_MAX) {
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
    if (!w2c_loadBoardGraphics(&b->graphics, install, (int)terrain,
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
        w2c_boardRedraw(w, b);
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
