#include "sites.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static uint16_t tiles[W2C_MAP_WIDTH * W2C_MAP_HEIGHT];
    static W2cTurn turn;
    static uint8_t item_file[4 + 26 * 20];
    static W2cSite sites[10];
    static W2cItem items[22];
    W2cRandom rng;
    static W2cArmyWorld world;
    static W2cMovement movement;
    static W2cSelection selection;
    static W2cSearch rules;
    uint8_t contents[10] = {0}, guards[10] = {0};
    W2cStartup startup = {0};
    W2cSiteSetup setup = {0};
    memcpy(item_file, "20\r\n", 4);
    for (int i = 0; i < 20; ++i) {
        char row[27], name[20];
        sprintf(name, "Item_%d", i);
        sprintf(row, "%-20s %d %d\r\n", name, i < 5 ? 6 : 1, 1);
        memcpy(item_file + 4 + 26 * i, row, 26);
    }
    world.tiles = tiles;
    world.site_count = 10;
    world.selection = &selection;
    selection.movement = &movement;
    movement.search = &rules;
    turn.world = &world;
    turn.hide_sites = 1;
    turn.active[0] = 1;
    startup.turn = &turn;
    setup.sites = sites;
    setup.items = items;
    setup.contents = contents;
    setup.guards = guards;
    setup.item_file = item_file;
    setup.item_bytes = sizeof(item_file);
    setup.random = &rng;
    for (int i = 0; i < 10; ++i) {
        sites[i].position.x = (int16_t)(i + 8);
        sites[i].position.y = 20;
        tiles[20 * 112 + i + 8] = 0x4f07;
    }
    sites[0].type = 1;
    w2c_srand(&rng, 22);
    if (!w2c_setupRandomSites(&startup, &setup))
        return 1;
    int rich = 0, placed = 0;
    for (int i = 0; i < 10; ++i) {
        rich += sites[i].rich != 0;
        if (tiles[20 * 112 + i + 8] != 0x0f07 || sites[i].revealed_to != (sites[i].rich ? 0 : 255))
            return 1;
        if (sites[i].type == 2) {
            ++placed;
            W2cItem *it = &items[contents[i]];
            if (it->location != 2 || it->carrier != i || w2c_itemReserved(it) != sites[i].rich)
                return 1;
        }
    }
    if (sites[0].type != 1 || sites[0].rich || guards[0] || rich != 3 || !placed)
        return 1;
    for (int i = 8; i < 22; ++i) {
        if (!strchr(items[i].name, ' ') || w2c_itemReserved(&items[i]) != (i < 10))
            return 1;
        for (int j = 8; j < i; ++j)
            if (!strcmp(items[i].name, items[j].name))
                return 1;
    }
    printf("Ten sites: %d rich, %d assigned unique items.\n", rich, placed);
    return 0;
}
