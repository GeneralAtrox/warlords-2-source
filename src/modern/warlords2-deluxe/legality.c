#include "movement.h"
#include <string.h>

static int16_t tile_class(const W2DPathfinder *state, W2DPoint point)
{
    unsigned index = 2u * (point.y * W2D_MAP_WIDTH + point.x);
    return state->table.tile_classes[state->table.tile_bytes[index]];
}

void w2d_resetCity(W2DPathfinder *state, int16_t city, int16_t setup)
{
    W2DPoint at = state->world.cities[city].position;
    uint8_t cost = setup ? (uint8_t)state->table.class_costs[10] : 0;
    for (int x = at.x; x <= at.x + 1; ++x)
        for (int y = at.y; y <= at.y + 1; ++y)
            state->frame->terrain[x][y] = (state->frame->terrain[x][y] & 248) | cost;
}

void w2d_resetLegal(W2DPathfinder *state, const W2DMove *move, int16_t setup)
{
    W2DMovementWorld *world = &state->world;
    if (state->search.random_map || (!world->legality_set && !setup)) return;
    int city_target = tile_class(state, move->to) == 10;
    if (!world->computer_controlled && !city_target) return;
    for (int i = world->city_count; i > 0; --i) {
        const W2DCity *city = &world->cities[i-1];
        if (city->owner == world->side) continue;
        if (city_target && city->position.x <= move->to.x && move->to.x <= city->position.x + 1 &&
                           city->position.y <= move->to.y && move->to.y <= city->position.y + 1)
            w2d_resetCity(state, (int16_t)(i - 1), setup);
        if (world->computer_controlled && city->owner == 15 && move->status == 1)
            w2d_resetCity(state, (int16_t)(i - 1), setup);
    }
    world->legality_set = setup;
}

void w2d_setLegal(W2DPathfinder *state, const W2DMove *move, int16_t distance)
{
    (void)distance;
    W2DMovementWorld *world = &state->world;
    int hidden_blocks = world->hidden_map && !world->computer_controlled;
    w2d_resetLegal(state, move, 1);
    for (int x = 0; x < W2D_MAP_WIDTH; ++x) {
        for (int y = 0; y < W2D_MAP_HEIGHT; ++y) {
            uint8_t terrain = state->frame->terrain[x][y];
            uint8_t cost = terrain & 7;
            int blocked = cost == 7 || (cost == 0 && (move->status == 1 || (terrain & 128))) ||
                          (hidden_blocks && !(world->map_flags[y * W2D_MAP_WIDTH + x] & 32));
            state->frame->weights[x][y] = blocked ? 30001 : 30000;
        }
    }
    int cost = state->frame->terrain[move->to.x][move->to.y] & 7;
    if (cost != 7 && (move->status != 1 || cost || world->computer_controlled))
        state->frame->weights[move->to.x][move->to.y] = 30000;
}

void w2d_setTerrain(W2DPathfinder *state, int16_t player, int16_t forced)
{
    W2DMovementWorld *world = &state->world;
    if (world->refresh_costs) world->refresh_costs(state->context);
    if (!state->ready) w2d_setMoveMemory(state);
    if (!forced && player == world->terrain_player) return;
    world->terrain_player = player;
    state->search.random_map = player == 14;
    const int16_t *costs = state->search.random_map ? world->random_costs : state->table.class_costs;
    for (int x = 0; x < W2D_MAP_WIDTH; ++x) {
        for (int y = 0; y < W2D_MAP_HEIGHT; ++y) {
            unsigned tile = (unsigned)y * W2D_MAP_WIDTH + x;
            uint8_t terrain = state->table.tile_bytes[2u * tile];
            uint8_t owner_port = state->table.tile_bytes[2u * tile + 1];
            int16_t kind = state->table.tile_classes[terrain];
            uint8_t value = (world->map_flags[tile] & 31) ? 1 : (uint8_t)costs[kind];
            switch (kind) {
                case 1: value |= 24; break;
                case 2: case 3: value |= 8; break;
                case 4: value |= 80; break;
                case 5: value |= 48; break;
                case 10:
                    if ((owner_port & 15) != player) value = 0;
                    if (w2d_inPortCity(&state->table, (int16_t)x, (int16_t)y)) value |= 8;
                    value |= 144;
                    break;
                default: value |= 16; break;
            }
            if (owner_port & 128) value |= 24;
            state->frame->terrain[x][y] = value;
        }
    }
    for (int i = world->city_count; i > 0; --i) {
        W2DPoint at = world->cities[i-1].position;
        if (tile_class(state, at) == 10 || !w2d_inPortCity(&state->table, at.x, at.y)) continue;
        for (int x = at.x; x <= at.x + 1; ++x)
            for (int y = at.y; y <= at.y + 1; ++y) state->frame->terrain[x][y] |= 24;
    }
}


void w2d_setMoveData(W2DMoveData *move, W2DPoint position, W2DPoint order,
                     int16_t bonus, int16_t status, uint8_t *path)
{
    move->from = position;
    move->to = order;
    move->bonus = bonus;
    move->status = status;
    move->path = path;
}

void w2d_setupRandomMoveCost(int16_t *costs, const char *directory, char *filename,
                             const W2DTerrainFile *files)
{
    char line[128];
    int available[4];
    strcpy(filename, directory);
    strcat(filename, "\\TERRINFO.DAT");
    int16_t handle = files->open(files->context, 1, filename, 0x8001);
    if (handle < 0) return;
    for (int i = 0; i < 32; ++i) files->read_line(files->context, handle, line, 127);
    for (int i = 0; i < 4; ++i) {
        files->read_line(files->context, handle, line, 127);
        available[i] = line[0] != '0';
    }
    files->close(files->context, handle);
    if (available[0] && available[1] && available[2] && available[3]) return;
    costs[4] = available[0] ? 4 : 6;
    costs[5] = available[1] ? 5 : 6;
    costs[6] = 6;
    costs[8] = available[3] ? 5 : 6;
}
