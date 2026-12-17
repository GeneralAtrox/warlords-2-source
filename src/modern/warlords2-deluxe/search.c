#include "movement.h"
#include "deluxe.h"

static const int8_t dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static const int8_t dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

static int16_t word(int32_t n)
{
    uint16_t bits = (uint16_t)n;
    return (int16_t)(bits <= INT16_MAX ? (int32_t)bits : (int32_t)bits - 65536);
}

static int16_t magnitude(int16_t n)
{
    return n < 0 ? word(-(int32_t)n) : n;
}

static int16_t lesser(int16_t a, int16_t b) { return a < b ? a : b; }
static int16_t greater(int16_t a, int16_t b) { return a > b ? a : b; }

static int inside(int x, int y)
{
    return x >= 0 && y >= 0 && x < W2D_MAP_WIDTH && y < W2D_MAP_HEIGHT;
}

static void visit(W2DScanState *s, W2DMovementFrame *frame, const W2DMove *move, int x, int y)
{
    int16_t weight = frame->weights[x][y];
    if (weight > 0) return;
    s->scanned = 1;
    weight = frame->weights[x][y] = word(-(int32_t)weight);
    int medium = frame->terrain[x][y] & 24;
    /* The DOS edge tables override the random-map rule at all four borders. */
    int cardinal = s->random_map && x && y && x != W2D_MAP_WIDTH - 1 && y != W2D_MAP_HEIGHT - 1;
    for (int i = 0; i < 8; ++i) {
        int direction = (i + 7) % 8;
        if (cardinal && (direction & 1)) continue;
        int nx = x + dx[direction], ny = y + dy[direction];
        if (!inside(nx, ny)) continue;
        int16_t old = frame->weights[nx][ny];
        if (old == 30001) continue;
        int terrain = frame->terrain[nx][ny];
        int16_t cost = terrain & 7;
        if (move->status == 2) {
            if ((terrain & 24) == 8 || cost == 0 || cost > 2) cost = 2;
        } else {
            if (!(medium & terrain)) continue;
            if (cost > 2 && (((move->bonus & 1) && (terrain & 32)) ||
                             ((move->bonus & 2) && (terrain & 64)))) cost = 2;
            if ((medium == 8 && (terrain & 16)) || (medium == 24 && (terrain & 24) == 8))
                cost = word((int32_t)cost + s->port_penalty);
        }
        int16_t total = word((int32_t)weight + cost);
        if (total < magnitude(old)) frame->weights[nx][ny] = word(-(int32_t)total);
    }
    if (x == move->to.x && y == move->to.y && !(move->bonus & 16)) s->reached = 1;
}

static void sweep(W2DScanState *s, W2DMovementFrame *frame, const W2DMove *move,
                  int reverse_x, int reverse_y)
{
    /* Reverse loops first decrement the original high bound, then apply the clip. */
    int x0 = greater(s->active.low.x, s->limit.low.x);
    int x1 = lesser((int16_t)(s->active.high.x - reverse_x), s->limit.high.x);
    int y0 = greater(s->active.low.y, s->limit.low.y);
    int y1 = lesser((int16_t)(s->active.high.y - reverse_y), s->limit.high.y);
    if (x0 > x1 || y0 > y1) return;
    for (int x = reverse_x ? x1 : x0; x >= x0 && x <= x1; x += reverse_x ? -1 : 1)
        for (int y = reverse_y ? y1 : y0; y >= y0 && y <= y1; y += reverse_y ? -1 : 1)
            visit(s, frame, move, x, y);
}

void w2d_trySweep1(W2DScanState *s, W2DMovementFrame *f, const W2DMove *m) { sweep(s, f, m, 0, 0); }
void w2d_trySweep2(W2DScanState *s, W2DMovementFrame *f, const W2DMove *m) { sweep(s, f, m, 1, 1); }
void w2d_trySweep3(W2DScanState *s, W2DMovementFrame *f, const W2DMove *m) { sweep(s, f, m, 0, 1); }
void w2d_trySweep4(W2DScanState *s, W2DMovementFrame *f, const W2DMove *m) { sweep(s, f, m, 1, 0); }

int16_t w2d_doScan(W2DPathfinder *state, const W2DMove *move, int16_t pass)
{
    W2DScanState *s = &state->search;
    W2DPoint from = move->from, to = move->to;
    W2DPoint plus, minus;
    plus.x = greater(1, (to.x - from.x) / 2);
    plus.y = greater(1, (to.y - from.y) / 2);
    minus.x = greater(1, (from.x - to.x) / 2);
    minus.y = greater(1, (from.y - to.y) / 2);
    int16_t extent;
    s->reached = 0;
    if (s->random_map && pass) return 0;
    if (move->bonus & 16) {
        s->positive.x = s->positive.y = s->negative.x = s->negative.y = 3;
        plus.x = plus.y = minus.x = minus.y = 5;
        extent = state->scan_radius;
    } else {
        if (!pass) s->positive.x = s->positive.y = s->negative.x = s->negative.y = 2;
        extent = pass ? 50 : 6;
    }
    s->limit.low.x = greater(0, lesser(from.x, to.x) - extent);
    s->limit.low.y = greater(0, lesser(from.y, to.y) - extent);
    s->limit.high.x = lesser(W2D_MAP_WIDTH - 1, greater(from.x, to.x) + extent);
    s->limit.high.y = lesser(W2D_MAP_HEIGHT - 1, greater(from.y, to.y) + extent);
    int remaining = 3;
    for (int iteration = 0; remaining; ++iteration) {
        s->scanned = 0;
        if ((move->bonus & 16) && iteration >= extent) break;
        s->active.high.x = lesser(W2D_MAP_WIDTH - 1, from.x + s->positive.x);
        s->active.high.y = lesser(W2D_MAP_HEIGHT - 1, from.y + s->positive.y);
        s->active.low.x = greater(0, from.x - s->negative.x);
        s->active.low.y = greater(0, from.y - s->negative.y);
        s->phase = word((int32_t)s->phase + 1);
        switch (s->phase % 3) {
            case 0: w2d_trySweep1(s, state->frame, move); break;
            case 1: w2d_trySweep2(s, state->frame, move); break;
            case 2: w2d_trySweep3(s, state->frame, move); break;
            default: w2d_trySweep4(s, state->frame, move); break;
        }
        s->positive.x = word((int32_t)s->positive.x + plus.x);
        s->positive.y = word((int32_t)s->positive.y + plus.y);
        s->negative.x = word((int32_t)s->negative.x + minus.x);
        s->negative.y = word((int32_t)s->negative.y + minus.y);
        if (s->reached) --remaining;
        if (!s->scanned) return s->reached;
    }
    return 1;
}

void w2d_generatePath(const W2DPathfinder *state, W2DMove *move)
{
    static const uint8_t preference[8] = {0, 7, 1, 6, 2, 5, 3, 4};
    const W2DMovementFrame *frame = state->frame;
    uint8_t reverse[W2D_PATH_LENGTH];
    int count = 0;
    W2DPoint at = move->to;
    int16_t best = word((int32_t)magnitude(frame->weights[at.x][at.y]) + 1);
    while (at.x != move->from.x || at.y != move->from.y) {
        int preferred = w2d_lordsDirection(at.x, at.y, move->from.x, move->from.y);
        int choice = -1;
        int medium = frame->terrain[at.x][at.y] & 24;
        for (int i = 0; i < 8; ++i) {
            int d = (preferred + preference[i]) % 8;
            int x = at.x + dx[d], y = at.y + dy[d];
            if (!inside(x, y)) continue;
            int terrain = frame->terrain[x][y];
            if (state->search.random_map && (d & 1)) {
                uint8_t tile = state->table.tile_bytes[2u * (y * W2D_MAP_WIDTH + x)];
                if (!(terrain & 8) || state->table.tile_classes[tile] == 1) continue;
            }
            int16_t weight = frame->weights[x][y];
            if (weight == 30000 || weight == 30001 || (move->status == 1 && !(medium & terrain))) continue;
            weight = magnitude(weight);
            if (weight < best || (state->search.random_map && choice < 0 && weight == best)) {
                best = weight;
                choice = d;
            }
        }
        if (choice < 0 || count >= W2D_PATH_LENGTH - 2) {
            move->from = at;
            break;
        }
        at.x += dx[choice];
        at.y += dy[choice];
        reverse[count++] = (uint8_t)choice;
    }
    for (int i = 0; i < count; ++i)
        move->path[i] = (reverse[count - i - 1] + 4) % 8;
}
