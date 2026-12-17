#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include "map_window.h"
#include "dlane_fe.h"
#include "dlane6_ui.h"
#include "map_pictures.h"
#include "palette_cycle.h"
#include "saved_player.h"
#include "first_turn.h"
#include "scenario.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BOARD_SIZE = W2D_VIEW_TILES * W2D_TILE_PIXELS };

typedef struct {
    BITMAPINFOHEADER header;
    RGBQUAD colors[256];
} BoardBitmap;

typedef struct {
    W2DSavedCitySession *session;
    W2DMapPictures pictures;
    W2DPaletteCycles cycles;
    W2DMapViewport view;
    W2DPoint center;
    W2DMapDisplay current, previous;
    BoardBitmap bitmap;
    uint8_t frame[BOARD_SIZE * BOARD_SIZE];
} BoardWindow;

static void set_display_colors(BoardWindow *b)
{
    for (int i = 0; i < 256; ++i) {
        const uint8_t *rgb = b->pictures.palette.colors[i];
        RGBQUAD *entry = &b->bitmap.colors[i];
        entry->rgbRed = (uint8_t)((rgb[0] << 2) | (rgb[0] >> 4));
        entry->rgbGreen = (uint8_t)((rgb[1] << 2) | (rgb[1] >> 4));
        entry->rgbBlue = (uint8_t)((rgb[2] << 2) | (rgb[2] >> 4));
    }
}

static uint32_t bios_ticks_today(void)
{
    SYSTEMTIME local;
    GetLocalTime(&local);
    uint32_t ms = ((local.wHour * 60u + local.wMinute) * 60u + local.wSecond) * 1000u +
                  local.wMilliseconds;
    return (uint32_t)((uint64_t)ms * 1193182 / 65536000);
}

static int valid_map(const W2DSavedCitySession *s)
{
    if (!s->player || !s->player->roads || !s->map.tiles || !s->map.armies ||
        s->map.army_count < 0 || s->map.army_count > 1000 ||
        s->map.route.index < 0 || s->map.route.length > W2D_PATH_LENGTH) return 0;
    for (int i = 0; i < s->map.army_count; ++i) {
        const W2DArmy *a = &s->map.armies[i];
        if (a->owner == -1 || a->position.x < 0) continue;
        if ((a->owner != 15 && (unsigned)a->owner >= 8) || (unsigned)a->type >= 29 ||
            a->position.x >= W2D_MAP_WIDTH || (unsigned)a->position.y >= W2D_MAP_HEIGHT) return 0;
    }
    return 1;
}

static W2DPoint initial_center(const W2DSavedCitySession *s)
{
    if (s->map.selected) return s->map.selected->position;
    W2DPoint p = {w2d_savedWord(s->player->state + 0x17d), w2d_savedWord(s->player->state + 0x17f)};
    if (p.x >= 4 && p.x <= 108 && p.y >= 4 && p.y <= 152) return p;
    for (int i = 0; i < s->game.city_count; ++i)
        if (s->game.cities[i].bytes[21] == s->world.side)
            return s->game.movement_cities[i].position;
    return p;
}

static void redraw(BoardWindow *b, W2DPoint target)
{
    W2DSavedCitySession *s = b->session;
    b->center.x = target.x < 4 ? 4 : target.x > 108 ? 108 : target.x;
    b->center.y = target.y < 4 ? 4 : target.y > 152 ? 152 : target.y;
    b->view.bounds.low.x = b->center.x - 4;
    b->view.bounds.low.y = b->center.y - 4;
    b->view.bounds.high.x = b->center.x == 108 ? 111 : b->center.x + 4;
    b->view.bounds.high.y = b->center.y == 152 ? 155 : b->center.y + 4;
    W2DMapContents contents = {s->player->state, &s->map, s->player->orders.affordable, 1};
    W2DMapPainter p = w2d_mapPicturePainter(&b->pictures);
    w2d_redrawMapDisplay(&b->view, &contents, b->center, &b->current, &b->previous, &p);
    for (int row = 0; row < W2D_VIEW_TILES; ++row)
        memcpy(b->frame + row * BOARD_SIZE * W2D_TILE_PIXELS, b->pictures.pictures[146 + row].pixels,
               BOARD_SIZE * W2D_TILE_PIXELS);
}

static RECT board_rect(HWND window)
{
    RECT area, board;
    GetClientRect(window, &area);
    int size = area.right < area.bottom ? area.right : area.bottom;
    if (size >= BOARD_SIZE) size = size / BOARD_SIZE * BOARD_SIZE;
    board.left = (area.right - size) / 2;
    board.top = (area.bottom - size) / 2;
    board.right = board.left + size;
    board.bottom = board.top + size;
    return board;
}

static void paint(HWND window, BoardWindow *b, HDC dc)
{
    RECT client, r = board_rect(window);
    GetClientRect(window, &client);
    FillRect(dc, &client, (HBRUSH)GetStockObject(BLACK_BRUSH));
    int size = r.right - r.left;
    if (!size) return;
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, r.left, r.top, size, size, 0, 0, BOARD_SIZE, BOARD_SIZE, b->frame,
                  (const BITMAPINFO *)&b->bitmap, DIB_RGB_COLORS, SRCCOPY);
}

static void set_caption(HWND window, BoardWindow *b, const char *action, const W2DArmy *a)
{
    char title[180];
    if (a)
        snprintf(title, sizeof(title), "Warlords II Deluxe | %s | Army %d at (%d,%d), movement %d",
                 action, (int)(a - b->session->map.armies), a->position.x, a->position.y, a->movement);
    else
        snprintf(title, sizeof(title), "Warlords II Deluxe | %s | Side %d", action, b->session->world.side);
    if (window) SetWindowTextA(window, title);
    else {
        fe_rect(18, 413, 351, 22, 0);
        fe_text(18, 415, 351, action, 95);
    }
}

static void order_square(HWND window, BoardWindow *b, W2DPoint pos, int move)
{
    if (pos.x > b->view.bounds.high.x || pos.y > b->view.bounds.high.y) return;
    W2DSavedCitySession *s = b->session;
    if (move) {
        const W2DArmy *ordered = s->map.selected;
        int result = w2d_moveSavedArmy(s, pos.x, pos.y);
        const char *status = result < 0 ? "Select an army first" : result == 2 ? "Movement exhausted" :
            result == 3 || result == 5 ? "Enemy encountered" : result == 1 ? "No route" : "Order processed";
        set_caption(window, b, status, ordered);
        if (result == 3 || result == 5)
            printf("Enemy encountered. Use attack %d %d to engage.\n", s->player->orders.encounter.x, s->player->orders.encounter.y);
    } else {
        for (int i = s->map.army_count; i-- > 0;) {
            const W2DArmy *a = &s->map.armies[i];
            if (a->owner == s->world.side && a->position.x == pos.x && a->position.y == pos.y &&
                w2d_selectSavedArmy(s, (int16_t)i)) {
                set_caption(window, b, "Selected", s->map.selected);
                break;
            }
        }
    }
    redraw(b, b->center);
    if (window) InvalidateRect(window, NULL, FALSE);
}

static LRESULT CALLBACK map_proc(HWND window, UINT msg, WPARAM key, LPARAM arg)
{
    BoardWindow *b = (BoardWindow *)GetWindowLongPtr(window, GWLP_USERDATA);
    if (msg == WM_NCCREATE) { b = ((CREATESTRUCT *)arg)->lpCreateParams; SetWindowLongPtr(window, GWLP_USERDATA, (LONG_PTR)b); }
    if (!b) return DefWindowProc(window, msg, key, arg);
    switch (msg) {
    case WM_TIMER:
        if (key == 1 && w2d_xUpdateColorCycle(&b->cycles, &b->pictures.palette, bios_ticks_today())) {
            set_display_colors(b); InvalidateRect(window, NULL, FALSE);
        }
        return 0;
    case WM_DESTROY: PostThreadMessage(GetCurrentThreadId(), WM_NULL, 0, 0); return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(window, &ps);
        paint(window, b, dc);
        EndPaint(window, &ps);
        return 0;
    }
    case WM_PRINT:
    case WM_PRINTCLIENT:
        paint(window, b, (HDC)key);
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_KEYDOWN: {
        W2DPoint p = b->center;
        switch (key) {
        case VK_ESCAPE: DestroyWindow(window); return 0;
        case VK_LEFT: --p.x; break;
        case VK_RIGHT: ++p.x; break;
        case VK_UP: --p.y; break;
        case VK_DOWN: ++p.y; break;
        default: return DefWindowProc(window, msg, key, arg);
        }
        redraw(b, p);
        InvalidateRect(window, NULL, FALSE);
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN: {
        POINT pt = {GET_X_LPARAM(arg), GET_Y_LPARAM(arg)};
        RECT r = board_rect(window);
        int size = r.right - r.left;
        if (size && PtInRect(&r, pt)) {
            W2DPoint pos = {(int16_t)(b->view.bounds.low.x + (pt.x - r.left) * 9 / size),
                            (int16_t)(b->view.bounds.low.y + (pt.y - r.top) * 9 / size)};
            order_square(window, b, pos, msg == WM_RBUTTONDOWN);
        }
        return 0;
    }
    }
    return DefWindowProc(window, msg, key, arg);
}

static void bind_view(BoardWindow *b, W2DSavedCitySession *session)
{
    b->session = session;
    b->view.tiles = session->map.tiles;
    b->view.roads = session->player->roads;
    b->view.visibility_bit = 32;
    b->view.hidden_map = w2d_savedWord(session->player->state + 0x124) != 0;
    w2d_clearFogTiles(&b->view);
    redraw(b, initial_center(session));
}

int w2d_showMapWindow(W2DSavedCitySession *session, const char *install, const char *army_file)
{
    if (!valid_map(session)) return 0;
    char terrain[9], army[9], prefix[9];
    if (!w2d_assetDirectoryName(prefix, session->scenario, 8)) return 0;
    FILE *set = w2d_openMapArmySet(install, prefix, session->player->state, terrain, army);
    if (!set) return 0;
    fclose(set);
    if (army_file) {
        const char *base = army_file;
        for (const char *c = base; *c; ++c) if (*c == '/' || *c == '\\') base = c + 1;
        const char *dot = strrchr(base, '.');
        if (!dot || !w2d_assetDirectoryName(army, base, (size_t)(dot - base))) return 0;
    }
    BoardWindow *b = (BoardWindow *)calloc(1, sizeof(*b));
    if (!b) return 0;
    int shown = 0;
    if (!w2d_loadMapPictures(&b->pictures, install, prefix, terrain, army)) goto done;
    if (!w2d_loadMapColorCycles(&b->cycles, &b->pictures.palette, install, prefix, terrain)) goto done;
    bind_view(b, session);
    b->bitmap.header.biSize = sizeof(BITMAPINFOHEADER);
    b->bitmap.header.biWidth = BOARD_SIZE;
    b->bitmap.header.biHeight = -BOARD_SIZE;
    b->bitmap.header.biPlanes = 1;
    b->bitmap.header.biBitCount = 8;
    set_display_colors(b);
    HINSTANCE instance = GetModuleHandle(NULL);
    WNDCLASSA cls = {0};
    cls.lpfnWndProc = map_proc;
    cls.hInstance = instance;
    cls.hCursor = LoadCursor(NULL, IDC_ARROW);
    cls.lpszClassName = "Warlords2DeluxeMap";
    if (!RegisterClassA(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) goto done;
    RECT rect = {0, 0, BOARD_SIZE, BOARD_SIZE};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    HWND window = CreateWindowA(cls.lpszClassName, "Warlords II Deluxe", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
                                NULL, NULL, instance, b);
    if (!window) goto done;
    SetTimer(window, 1, 30, NULL);
    set_caption(window, b, "Map", b->session->map.selected);
    STARTUPINFOA startup = {0};
    startup.cb = sizeof(startup);
    GetStartupInfoA(&startup);
    ShowWindow(window, (startup.dwFlags & STARTF_USESHOWWINDOW) ? startup.wShowWindow : SW_SHOWNORMAL);
    UpdateWindow(window);
    MSG message;
    while (IsWindow(window) && GetMessage(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    if (IsWindow(window)) DestroyWindow(window);
    shown = 1;
done:
    w2d_stopMapColorCycles(&b->cycles);
    w2d_freeMapPictures(&b->pictures);
    free(b);
    return shown;
}

static int map_frame(BoardWindow *b)
{
    W2DSavedCitySession *s = b->session;
    uint8_t shields[320*152];
    const char *shield = fe.sets[SHIELD_SET];
    if (!fe_picture("PICTS", "", "W2MAIN", 5, 640, 480, w2_screenPixels(fe.screen)) ||
        !fe_picture("SHIELD", shield, shield, 1, 320, 152, shields)) return 0;
    char info[80];
    snprintf(info, sizeof(info), "%.20s     Turn %d     %.20s     %d gold",
             fe.scenario.title, s->turn, (char *)s->player->state + s->world.side*20, s->game.gold[s->world.side]);
    fe_text(0, 0, 640, info, 0);
    fe_rect(18, 440, 351, 22, 0);
    fe_text(18, 442, 351, "N:Next  C:City  D:Status  E:End  L:Sel  R:Move", 95);
    fe_rect(404, 374, 215, 56, 0);
    fe_text(404, 380, 215, fe.scenario.title, 95);
    fe_text(404, 403, 215, s->player->turn_dialog ? "Opening hero" : "Esc   Exit", 255);
    for (int i = 0; i < 8; ++i) {
        if (!w2d_savedWord(s->player->state + 0x137 + 2*i)) continue;
        fe_blit(shields + 320*19*i, 320, 415, 55+i*33, 32, 19);
        snprintf(info, sizeof(info), "%.20s", (char *)s->player->state + i*20);
        fe_text(452, 55+i*33, 158, info, 95);
    }
    set_caption(NULL, b, "Map", NULL);
    return 1;
}

static void host_redraw(void *ctx, W2DPoint target) { redraw((BoardWindow *)ctx, target); }
static int host_frame(void *ctx) { return map_frame((BoardWindow *)ctx); }
static void host_blit(void *ctx) {
    BoardWindow *b = (BoardWindow *)ctx;
    fe_blit(b->frame, BOARD_SIZE, 16, 30, BOARD_SIZE, BOARD_SIZE);
    w2d_xSetPalette(&b->pictures.palette.colors[0][0]);
}
static void host_status(void *ctx, const char *msg, const W2DArmy *a) { set_caption(NULL, (BoardWindow *)ctx, msg, a); }

static int map_loop(BoardWindow *b)
{
    W2DFeGameHost host = {b->session, &b->center, host_redraw, host_frame, host_blit, host_status, b};
    for (;;) {
        host_blit(b);
        w2_screenPresent(fe.screen);
        if (w2_screenHeadless(fe.screen)) {
            unsigned colors = 0; uint8_t used[256] = {0};
            for (size_t i = 0; i < sizeof(b->frame); ++i) used[b->frame[i]] = 1;
            for (int i = 0; i < 256; ++i) colors += used[i];
            printf("Deluxe %s: 640x480 indexed, 256 colors, %u map indices at %d,%d.\n",
                   fe.scenario.prefix, colors, b->center.x, b->center.y);
            return colors > 1 && !fe.failed && fe_shot("map");
        }
        W2Event e; W2EventType type = w2_screenNextEvent(fe.screen, &e);
        if (type == W2_EVENT_CLOSED || e.key == 27 || e.key == 17) return 1;
        if (type == W2_EVENT_KEY && !fe_handleGameKey(&host, e.key)) {
            W2DPoint p = b->center;
            if (e.key == W2_KEY_LEFT) --p.x; else if (e.key == W2_KEY_RIGHT) ++p.x;
            else if (e.key == W2_KEY_UP) --p.y; else if (e.key == W2_KEY_DOWN) ++p.y;
            redraw(b, p);
        } else if ((type == W2_EVENT_LEFT_DOWN || type == W2_EVENT_RIGHT_DOWN) &&
                   e.x >= 16 && e.x < 376 && e.y >= 30 && e.y < 390) {
            W2DPoint p = {(int16_t)(b->view.bounds.low.x + (e.x-16)/40),
                          (int16_t)(b->view.bounds.low.y + (e.y-30)/40)};
            fe_handleGameClick(&host, p, type == W2_EVENT_RIGHT_DOWN);
        } else if (type == W2_EVENT_NONE) {
            w2_screenWaitUntil(fe.screen, w2_screenMillis(fe.screen) + 20);
            w2d_xUpdateColorCycle(&b->cycles, &b->pictures.palette, bios_ticks_today());
        }
    }
}

int fe_map(void)
{
    if (!valid_map(&fe.session)) return 0;
    BoardWindow *b = calloc(1, sizeof(*b));
    if (!b) return 0;
    const char *prefix = fe.scenario.prefix, *terrain = fe.sets[TERRAIN_SET];
    /* Start with terrain defaults. The picker supersedes SCENARIO/CITYNAME. */
    int ok = w2d_loadMapPictures(&b->pictures, fe.root, "", terrain, fe.sets[ARMY_SET]) &&
             w2d_rebuildCityPictures(&b->pictures, fe.root, terrain, fe.sets[CITY_SET]) &&
             w2d_loadMapColorCycles(&b->cycles, &b->pictures.palette, fe.root, prefix, terrain);
    if (ok) {
        bind_view(b, &fe.session);
        ok = map_frame(b) && w2d_offerInstalledStartingHero(&fe.session, fe.root);
        if (ok) {
            fe_blit(b->frame, BOARD_SIZE, 16, 30, BOARD_SIZE, BOARD_SIZE);
            w2d_xSetPalette(&b->pictures.palette.colors[0][0]);
            fe_draw();
            if (w2_screenHeadless(fe.screen)) w2_screenQueueKey(fe.screen, 13, 0);
            int answer = fe.failed ? -1 : fe_input();
            if (answer > 0) {
                ok = w2d_answerStartingHero(&fe.session, answer == 1);
                if (ok) {
                    redraw(b, b->center);
                    ok = map_frame(b) && map_loop(b);
                }
            }
        }
    }
    w2d_stopMapColorCycles(&b->cycles);
    w2d_freeMapPictures(&b->pictures);
    free(b);
    return ok;
}

/* Direct Windows builds use the original pair of entry files. CMake
   lists the native services as separate translation units. */
#ifndef W2D_NATIVE_FE
#include "dlane_fe_backend.c"
#include "dlane_fe_catalog.c"
#include "dlane_fe_draw.c"
#include "dlane_fe_flow.c"
#include "dlane_fe_services.c"
#endif
