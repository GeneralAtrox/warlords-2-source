#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "board_window.h"
#include "board_graphics.h"
#include "city_conquest.h"
#include "new_world.h"

enum { SIZE_PX = W2C_VIEW_SIZE * W2C_TILE_PIXELS };
typedef struct {
    W2cTurn *turn;
    W2cBoardGraphics graphics;
    W2cPoint center;
    char last_move[64];
    HWND status;
    BITMAPINFO bitmap;
    uint32_t pixels[SIZE_PX * SIZE_PX], colors[16];
} Board;

static int clamp(int position, int low, int high)
{
    return position < low ? low : position > high ? high : position;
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
        snprintf(selected, sizeof(selected), " | Army %d at %d,%d | Route %d,%d",
                 (int)(s->leader - world->armies), s->leader->position.x, s->leader->position.y,
                 s->leader->destination.x, s->leader->destination.y);
    }
    const char *prompt = "";
    if (t->computer && t->computer->encounter_result)
        prompt = " | Computer battle awaits resolution";
    else if (t->computer && t->computer->combat && t->computer->combat->capture_pending)
        prompt = " | Choose city action from Orders";
    snprintf(status, sizeof(status), "Warlords II Classic | Round %u | Side %d | Map %d,%d%s%s%s",
             (unsigned)t->round, rules->current_side, board->center.x, board->center.y, selected,
             board->last_move, prompt);
    SetWindowTextA(window, status);
    SetWindowTextA(board->status, status + strlen("Warlords II Classic | "));

    InvalidateRect(window, NULL, FALSE);
}

enum { NEXT = 1, MOVE, ALL, DEFEND, END_TURN, OCCUPY, PILLAGE, SACK, RAZE };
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
    board->last_move[0] = 0;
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
                snprintf(board->last_move, sizeof(board->last_move), " | Army %d finished at %d,%d",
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
    case END_TURN:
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
    case WM_RBUTTONDOWN: {
        int x = GET_X_LPARAM(param), y = GET_Y_LPARAM(param);
        if (x < 0 || y < 0 || x >= SIZE_PX || y >= SIZE_PX ||
            (t->computer && (t->computer->encounter_result ||
                             (t->computer->combat && t->computer->combat->capture_pending))))
            return 0;
        W2cPoint tile = {(int16_t)(s->viewport.x + x / 40), (int16_t)(s->viewport.y + y / 40)};
        if (!w2c_humanRouteTileVisible(t, tile))
            return 0;
        if (message == WM_LBUTTONDOWN) {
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
    case WM_KEYDOWN:
        switch (key) {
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

int w2c_playBoardWindow(W2cTurn *turn, const char *army_file)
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
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, SIZE_PX, SIZE_PX + 84};
    AdjustWindowRect(&r, style, TRUE);
    HWND w = CreateWindowA(wc.lpszClassName, "Warlords II Classic", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, NULL, bar, wc.hInstance, b);
    if (w) {
        b->status = CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 4, SIZE_PX + 3, SIZE_PX - 8, 42, w,
                                  NULL, wc.hInstance, NULL);
        CreateWindowA(
            "STATIC",
            "Left click to select. Right click to set a route.\r\nM moves the army. Arrow keys scroll.",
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
