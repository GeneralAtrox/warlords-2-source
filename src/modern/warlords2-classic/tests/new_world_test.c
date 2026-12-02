#include "new_world.h"
#include <stdio.h>
#include <string.h>

enum { CELLS = W2C_MAP_WIDTH * W2C_MAP_HEIGHT };

int main(void)
{
    static W2cNewWorld map;
    static W2cTurn turn;
    static W2cSearch rules;
    static W2cMovement movement;
    static W2cArmyWorld world;
    static W2cSelection selection;
    static W2cStartup start;
    static W2cCity cities[8];
    static int16_t weights[CELLS];
    static uint8_t overlay[CELLS], explored[CELLS];
    static uint8_t raw[12001];
    uint8_t ids[6], costs[6];
    memset(raw + 0x157d, 0xa5, 65 * 100);
    raw[0x137] = 1;
    w2c_prepareScenarioData(raw);
    if (raw[0xc0] || raw[0xc2] != 3 || strcmp((const char *)raw + 20, "Not used"))
        return 1;
    for (int i = 0; i < 100; ++i)
        for (int j = 0; j < 65; ++j)
            if (raw[0x157d + 65 * i + j] != (j < 44 || j == 47 ? 0xa5 : 0))
                return 1;
    turn.world = &world;
    turn.world_map = &map;
    world.selection = &selection;
    selection.movement = &movement;
    movement.search = &rules;
    movement.weights = weights;
    rules.cities = cities;
    rules.city_count = 8;
    rules.hidden_map = 1;
    rules.current_side = 3;
    map.overlay = overlay;
    map.explored = explored;
    start.turn = &turn;
    start.cities = cities;
    turn.active[3] = 1;
    for (int i = 0; i < 8; ++i) {
        cities[i].position.x = (int16_t)(20 + i * 4);
        cities[i].position.y = 20;
        cities[i].owner = i == 2 ? 3 : 15;
    }
    memset(overlay, 0x85, CELLS);
    w2c_initSeen(&start, &map);
    int seen = 0;
    for (int i = 0; i < CELLS; ++i) {
        if (overlay[i] != 0x25)
            return 1;
        seen += explored[i] == 8;
    }
    if (seen != 36 || map.viewport_dirty[80] != 255)
        return 1;
    w2c_loadSideExploration(&turn);
    unsigned cell = 20u * W2C_MAP_WIDTH + 28;
    if (overlay[cell] != 0x25 || overlay[0] != 5)
        return 1;
    overlay[cell] = 5;
    w2c_fillVisibilityGaps(overlay);
    if (overlay[cell] != 0x25 || overlay[0] != 5)
        return 1;
    w2c_saveSideExploration(&turn);
    if (overlay[cell] != 0xa5 || explored[cell] != 8)
        return 1;
    turn.active[1] = 1;
    overlay[0] = 0x25;
    w2c_saveSideExploration(&turn);
    if (overlay[0] != 0x25 || explored[0] != 8)
        return 1;
    for (int i = 0; i < CELLS; ++i)
        weights[i] = 30000;
    for (int i = 0; i < 8; ++i) {
        unsigned p = (unsigned)cities[i].position.x * W2C_MAP_HEIGHT + 19;
        weights[p] = (int16_t)(-1 - i);
    }
    if (w2c_selectCityNeighbours(&movement, 4, ids, costs) != 7)
        return 1;
    static const uint8_t expected[6] = {0, 1, 2, 5, 6, 7};
    for (int i = 0; i < 6; ++i)
        if (ids[i] != expected[i] || costs[i] != ids[i] + 1)
            return 1;
    puts("Owned-city visibility, side transitions and direction-balanced approach costs matched.");
    return 0;
}
