#include "pilot_dc.h"

#include <string.h>

#include "army.h"
#include "combat.h"
#include "map_display.h"
#include "pilot_da.h"
#include "saved_player.h"

enum { ARMY_BASE = 0x8880, ARMY_RECORD = 22 };

static int16_t word16(const uint8_t *block, uint32_t at)
{
    return (int16_t)(block[at] | block[at + 1] << 8);
}

static void put_word16(uint8_t *block, uint32_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* The original names an army by a far pointer into the army segment: the C pointer for it, NULL for 0000:0000. */
static W2DArmy *army_from_far(uint8_t *armies, const uint8_t *far_pointer)
{
    if (!word16(far_pointer, 0) && !word16(far_pointer, 2))
        return NULL;
    return (W2DArmy *)(armies + (uint16_t)word16(far_pointer, 0) - ARMY_BASE);
}

/* 2.2.4 6e89:0836 (2.2.6 6eb2:0836, ds offsets +0x90 there): the selected army is the far pointer ds:0x804c
   (selected is its block), group the eight far pointers at ds:0x8028, attributes the six-byte unit records at
   ds:0x8160 (the first byte marks a transport), water_change the word ds:0x7fd0; the terrain comes from the
   pathfinder frame (frame) through the terrainInfo far call. */
void w2d_finishArmyMoveTileBlocks(const uint8_t *frame, uint8_t *tiles, uint8_t *armies, const uint8_t *state,
                                  const uint8_t *selected, const uint8_t *group, const uint8_t *attributes,
                                  uint8_t *water_change, int16_t status, int16_t bonus)
{
    W2DArmyMap map;
    W2DPathfinder finder;
    uint8_t transport[29];
    memset(&map, 0, sizeof(map));
    memset(&finder, 0, sizeof(finder));
    for (int i = 0; i < 29; ++i)
        transport[i] = attributes[6 * i];
    finder.frame = (W2DMovementFrame *)frame;
    finder.world.side = word16(state, 0x110);
    map.finder = &finder;
    map.tiles = tiles;
    map.selected = (W2DArmy *)selected;
    map.type_transport = transport;
    map.water_change = word16(water_change, 0);
    for (int i = 0; i < 8; ++i)
        map.group[i] = army_from_far(armies, group + 4 * i);
    w2d_finishArmyMoveTile(&map, status, bonus);
    put_word16(water_change, 0, (uint16_t)map.water_change);
}

/* 2.2.4 8f1a:0999 (2.2.6 8f45:0999): the army is a far pointer (offset, segment). It asks the item query
   (9095:00cf) about the items the army carries, which leaves the matching slots, their count and their names in
   the query's scratch (pilot_da.c reproduces those writes). */
int16_t w2d_countHeroFlightItemsBlocks(const uint8_t *state, int16_t offset, int16_t segment, uint8_t *count,
                                       uint8_t *list, uint8_t *names, uint16_t army_segment)
{
    int16_t army = w2d_armyIndexFromFar(state, (uint16_t)offset, (uint16_t)segment, army_segment);
    w2d_itemQueryScratch(state, army, count, list, names);
    return w2d_countHeroFlightItems(state, army);
}

/* 2.2.4 bb3d:2221 (2.2.6 bb69:2221): both display buffers (669 bytes) are globals: the current one at ds:0x9d26
   and the snapshot at ds:0x9fc3 (2.2.6 ds:0x9db4 and 0xa051). */
void w2d_rememberMapDisplayBlocks(const uint8_t *current, uint8_t *previous)
{
    W2DMapDisplay now, before;
    memcpy(&now, current, sizeof(now));
    memcpy(&before, previous, sizeof(before));
    w2d_rememberMapDisplay(&before, &now);
    memcpy(previous, &before, sizeof(before));
}

/* 2.2.4 bb3d:30b6 (2.2.6 bb69:30b6): display is the buffer at ds:0x9d26 (its far pointer is the argument), the
   view bounds the words 0x175 to 0x17b of the game-state segment 3ba8, selected the far pointer ds:0x804c. */
void w2d_constructArmyDisplayDataBlocks(const uint8_t *state, const uint8_t *tiles, const uint8_t *armies,
                                        const uint8_t *selected, uint8_t *display)
{
    W2DMapViewport view;
    W2DMapContents world;
    W2DArmyMap map;
    W2DMapDisplay shown;
    memset(&view, 0, sizeof(view));
    memset(&map, 0, sizeof(map));
    view.bounds.low.x = word16(state, 0x177);
    view.bounds.low.y = word16(state, 0x175);
    view.bounds.high.x = word16(state, 0x17b);
    view.bounds.high.y = word16(state, 0x179);
    view.tiles = tiles;
    map.armies = (W2DArmy *)armies;
    map.army_count = word16(state, 0x181) < 0 ? 0 : word16(state, 0x181);
    map.selected = (W2DArmy *)selected;
    world.state = state;
    world.map = &map;
    world.affordable = world.show_route = 0;
    memcpy(&shown, display, sizeof(shown));
    w2d_constructArmyDisplayData(&view, &world, &shown);
    memcpy(display, &shown, sizeof(shown));
}

/* 2.2.4 8360:0966 (2.2.6 838b:0966; its ds offsets are 0x90 higher): no arguments; the battle is spread over
   globals of the data segment. Attacker arrays (8 entries): types ds:0x83cc, hits 0x83f4, strengths 0x841c, alive
   0x837c, count byte 0x8444. Defender arrays (32 entries): hits 0x83fc, strengths 0x8424, alive 0x8384, count byte
   0x8445. Also the casualty count 0x830c with its log from 0x830d, the unopposed word 0x830a, the attacker's side
   byte 0x8352, the defender's side byte 0x8353 and the dice state. state holds the dice size (0x126), the tutorial word (0x12e) and the player
   levels (0xd0). */
uint8_t w2d_runFightBlocks(const uint8_t *state, uint8_t *seed, uint8_t *unopposed, uint8_t *casualties,
                           uint8_t *log, const uint8_t *attacker_side, const uint8_t *defender_side,
                           const uint8_t *att_types, uint8_t *att_hits, const uint8_t *att_strength,
                           uint8_t *att_alive, const uint8_t *att_count, uint8_t *def_hits,
                           const uint8_t *def_strength, uint8_t *def_alive, const uint8_t *def_count)
{
    W2DBattle b;
    memset(&b, 0, sizeof(b));
    b.attackers.count = (int8_t)att_count[0];
    b.defenders.count = (int8_t)def_count[0];
    for (int i = 0; i < 8; ++i) {
        b.attackers.types[i] = (int8_t)att_types[i];
        b.attackers.hits[i] = (int8_t)att_hits[i];
        b.attackers.strength[i] = (int8_t)att_strength[i];
        b.attackers.alive[i] = (int8_t)att_alive[i];
    }
    for (int i = 0; i < 32; ++i) {
        b.defenders.hits[i] = (int8_t)def_hits[i];
        b.defenders.strength[i] = (int8_t)def_strength[i];
        b.defenders.alive[i] = (int8_t)def_alive[i];
    }
    b.large_dice = word16(state, 0x126);
    b.tutorial = word16(state, 0x12e) != 0;
    b.attacker_human = word16(state, 0xd0 + 2 * (attacker_side[0] & 7)) == 0;
    b.defender_side = defender_side[0];
    b.seed = (uint32_t)(uint16_t)word16(seed, 0) | (uint32_t)(uint16_t)word16(seed, 2) << 16;
    memcpy(b.losses, log, sizeof(b.losses));
    b.casualties = casualties[0];
    b.unopposed = word16(unopposed, 0);
    int16_t won = w2d_runFight(&b);
    for (int i = 0; i < 8; ++i) {
        att_hits[i] = (uint8_t)b.attackers.hits[i];
        att_alive[i] = (uint8_t)b.attackers.alive[i];
    }
    for (int i = 0; i < 32; ++i) {
        def_hits[i] = (uint8_t)b.defenders.hits[i];
        def_alive[i] = (uint8_t)b.defenders.alive[i];
    }
    put_word16(seed, 0, (uint16_t)b.seed);
    put_word16(seed, 2, (uint16_t)(b.seed >> 16));
    put_word16(unopposed, 0, (uint16_t)b.unopposed);
    casualties[0] = b.casualties;
    memcpy(log, b.losses, sizeof(b.losses));
    return (uint8_t)won;
}
