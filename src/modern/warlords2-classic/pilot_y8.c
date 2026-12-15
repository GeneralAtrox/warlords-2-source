#include "pilot_y.h"
#include "image_bridge_g3.h"
#include "map_display.h"
#include <string.h>

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

enum { DISPLAY = sizeof(W2cMapDisplay) }; /* 0x2a6: the display block of the view, the original's layout */

/* The view's viewport words (y0, x0, y1, x1 at 3c04:0x175) as the live view's corners. */
static void view_corners(W2cMapView *view, const uint8_t *viewport)
{
    view->low.y = w2c_bridgeWord(viewport, 0);
    view->low.x = w2c_bridgeWord(viewport, 2);
    view->high.y = w2c_bridgeWord(viewport, 4);
    view->high.x = w2c_bridgeWord(viewport, 6);
}

/* The map view block at ds:0x5f25: words +0, +2 (view size), 9 words from +4, then the 9 x 9 tile records of 8 bytes
   from +0x16 (a row of 9 is 0x48 bytes, indexed [x][y]); flag bytes at +0x29e and +0x29f. The viewport (3c04:0x175..)
   words are y0, x0, y1, x1. */

/* 1.02 8611:25ec (FUN_8611_25ec): clears the 9 words at +4 and the 81 tile records and sets bit 0 of each record's first
   byte; each record's second byte takes bits 2..6 from the first zero byte in the row of the table at 3c04:0x60b (29
   bytes per owner) picked by the tile's owner nibble (at most 8). Then +0x29e = 1 and bit 0 of +0x29f is cleared. A row
   without a zero byte would use an uninitialised stack word in the original. */
void w2c_initializeMapSquaresBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *tiles,
                                   const uint8_t *table)
{
    static const uint8_t army_bytes[2 * 2 * W2C_MAP_WIDTH];
    W2cBridge *b = w2c_bridgeReset();
    W2cMapView live;
    W2cMapDisplay display;
    memset(&live, 0, sizeof(live));
    memcpy(&display, view, DISPLAY);
    view_corners(&live, viewport);
    w2c_bridgeMapIn(b, tiles, W2C_MAP_HEIGHT);
    live.tiles = b->tiles;
    live.army_bytes = army_bytes;
    live.priorities = table;
    w2c_initializeMapSquares(&live, &display);
    memcpy(view, &display, DISPLAY);
}

/* 1.02 8611:2d7c (FUN_8611_2d7c): for each of the 22 site records (0x1d bytes from 3c04:0xcff, from the last) of state 1
   and whose position (words +3 x, +5 y) is in the viewport: a site whose seen byte has bit 6 sets the record's
   byte +3 bit 0, its low bits 1..4 to the site's index, view flag +0x29e bit 6 and word 4 + 2 * index = 1; one without
   it gets +3 bit 6 and +0x29e bit 5. (The word at 4 + 2 * index runs past the 9-word table for indices above 8, as
   in the original.) */
void w2c_constructItemDataBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *sites, const uint8_t *seen)
{
    uint8_t records[22 + 22 * W2C_BRIDGE_ITEM]; /* the block starts at each record's location byte, +22 */
    W2cBridge *b = w2c_bridgeReset();
    W2cMapView live;
    W2cMapActors actors;
    W2cMapDisplay display;
    W2cItem items[23];
    memset(records, 0, sizeof(records));
    memcpy(records + 22, sites, 22 * W2C_BRIDGE_ITEM);
    w2c_bridgeItemsIn(b, records);
    memset(&live, 0, sizeof(live));
    memset(&actors, 0, sizeof(actors));
    memcpy(&display, view, DISPLAY);
    view_corners(&live, viewport);
    live.overlay = seen;
    memcpy(items, b->items, sizeof(b->items));
    items[22].location = 1; /* one past the last item, in view: a loop that runs on shows */
    items[22].x = live.low.x;
    items[22].y = live.low.y;
    actors.items = items;
    w2c_constructItemData(&live, &actors, &display);
    memcpy(view, &display, DISPLAY);
}

/* 1.02 8611:2ef5 (FUN_8611_2ef5): with a leader army (far pointer ds:0x5e62; null means none) and a route (count
   ds:0x2ea6 > 0, start ds:0x2ea8 below it, split ds:0x2eaa, points of two words from ds:0x6475, destination words
   ds:0x6471, 0x6473 in `route` = the block from 0x6471): each route step from the start to the one before the last
   inside the viewport sets bits 4..5 of its tile record's byte +0x1b to 1 (before the split) or 2 and flag +0x29e bit 7.
   An in-view destination gets bit 6, the leader's byte +4 (low 5 bits) in bits 7..11 of word +0x1b, flag +0x29f bit 0
   and the destination and the leader's byte in words +0x2a0, +0x2a2, +0x2a4. */
void w2c_constructMovePathDataBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *leader,
                                    const uint8_t *route, const uint8_t *count, const uint8_t *start,
                                    const uint8_t *split)
{
    uint8_t record[W2C_BRIDGE_ARMY];
    W2cSelectedArmy army;
    W2cRoutePreview preview;
    W2cMapView live;
    W2cMapActors actors;
    W2cMapDisplay display;
    memset(&preview, 0, sizeof(preview));
    memset(&live, 0, sizeof(live));
    memset(&actors, 0, sizeof(actors));
    memcpy(&display, view, DISPLAY);
    view_corners(&live, viewport);
    preview.endpoint = w2c_bridgePoint(route, 0);
    preview.count = w2c_bridgeWord(count, 0);
    preview.cursor = w2c_bridgeWord(start, 0);
    preview.affordable = w2c_bridgeWord(split, 0);
    for (int i = 0; i < 10 && i < W2C_PATH_LENGTH; ++i)
        preview.points[i] = w2c_bridgePoint(route, 4u + 4u * (unsigned)i);
    if (leader != NULL) {
        memset(record, 0, sizeof(record));
        memcpy(record, leader, 8);
        w2c_bridgeArmyIn(&army, record);
        actors.selected = &army;
    }
    actors.route = &preview;
    w2c_constructMovePathData(&live, &actors, &display);
    memcpy(view, &display, DISPLAY);
}

/* 1.02 8611:2756 (FUN_8611_2756): fills the terrain parts of the 9 x 9 tile records of the view for the viewport. With the
   hidden map on it first calls updateFogTiles(-1, y) where y is, in the original, whatever the caller left in DI (the
   call pushes only one word); `fogY` is that word. For each tile of the viewport: the tile's first byte as the picture
   (word +0x16 bits 2..9; bytes from 0x60 give byte - 0x60, with bit 1 of +0x16 and view flag +0x29e bit 1), second-byte bit 7
   (+0x19 bit 5, flag bit 4), bit 5 (+0x1b bit 3, flag bit 2), a seen byte with low five bits set (+0x1a bit 5, its
   value less 1 in word +0x1a bits 6..10, flag bit 3), and a cache byte (ds:0x5ed4 + x * 9 + y) not negative (+0x19 bit 7,
   its low five bits in +0x1a). */
void w2c_constructTerrainDataBlock(uint8_t *view, int16_t fogY, const uint8_t *hidden, const uint8_t *viewport,
                                   const uint8_t *flag, uint8_t *counter, uint8_t *cache, const uint8_t *seen,
                                   const uint8_t *lookup, const uint8_t *dx, const uint8_t *dy,
                                   const uint8_t *tiles)
{
    W2cBridge *b = w2c_bridgeReset();
    W2cMapView live;
    W2cMapDisplay display;
    (void)fogY; /* the live code refreshes the whole viewport; the original's row is what its caller left in DI */
    (void)lookup; /* the live code holds the fog sprite table and direction tables the original keeps in ds */
    (void)dx;
    (void)dy;
    memset(&live, 0, sizeof(live));
    memcpy(&display, view, DISPLAY);
    view_corners(&live, viewport);
    w2c_bridgeMapIn(b, tiles, W2C_MAP_HEIGHT);
    live.tiles = b->tiles;
    live.overlay = seen;
    live.hidden = w2c_bridgeWord(hidden, 0);
    live.previous_view = w2c_bridgeWord(flag, 0);
    live.hidden_count = w2c_bridgeWord(counter, 0);
    memcpy(live.fog, cache, sizeof(live.fog));
    w2c_constructTerrainData(&live, &display);
    memcpy(view, &display, DISPLAY);
    memcpy(cache, live.fog, sizeof(live.fog));
    w2c_bridgePut(counter, 0, live.hidden_count);
}

/* 1.02 8611:2985 (FUN_8611_2985): puts the armies into the 9 x 9 tile records of the view. Each army record (22 bytes
   from 2e1d:0x8880, from the last of the count word 3c04:0x181) with x >= 0, an owner (byte +5) other than 0xff and a
   position in the viewport raises the count in bits 7..11 of the record's word +0x17, sets the owner nibble
   in +0x18 bits 4..7 (8 for owner 15), takes over the picture type (+0x17 bits 2..6) when the table at 3c04:0x60b
   (29 bytes per owner nibble) rates the army's type above the shown one, shows a flagged army (word +0xc bit 12) at a
   tile without bit 7 as type 5 (+0x17 = 0x14), and sets word 4 + 2 * owner nibble of the view to 1. Then the leader
   (far pointer ds:0x5e62, if non-null and in view) gets its type (5 when flagged, else byte +4), bit 4 of +0x1c and
   its owner nibble. */
void w2c_constructArmyDataBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *armies,
                                const uint8_t *armyCount, const uint8_t *tiles, const uint8_t *table,
                                const uint8_t *leader)
{
    uint8_t record[W2C_BRIDGE_ARMY];
    W2cSelectedArmy army;
    W2cBridge *b = w2c_bridgeReset();
    W2cMapView live;
    W2cMapActors actors;
    W2cMapDisplay display;
    memset(&live, 0, sizeof(live));
    memset(&actors, 0, sizeof(actors));
    memcpy(&display, view, DISPLAY);
    view_corners(&live, viewport);
    w2c_bridgeMapIn(b, tiles, W2C_MAP_HEIGHT);
    live.tiles = b->tiles;
    live.priorities = table;
    w2c_bridgeArmiesIn(b, w2c_bridgeWord(armyCount, 0), armies);
    actors.armies = b->armies;
    actors.army_count = b->world.army_count;
    if (leader != NULL) {
        memcpy(record, leader, W2C_BRIDGE_ARMY);
        w2c_bridgeArmyIn(&army, record);
        actors.selected = &army;
    }
    w2c_constructArmyData(&live, &actors, &display);
    memcpy(view, &display, DISPLAY);
}
