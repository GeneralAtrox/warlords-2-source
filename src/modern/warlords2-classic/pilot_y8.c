#include "pilot_y.h"

static uint16_t rd(const uint8_t *b, uint32_t at) { return (uint16_t)(b[at] | b[at + 1] << 8); }
static void wr(uint8_t *b, uint32_t at, uint16_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }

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
    int16_t first[9];
    for (int cx = 0; cx < 9; ++cx)
        for (int dx = 0; dx < 0x1d; ++dx)
            if (table[cx * 0x1d + dx] == 0) {
                first[cx] = (int16_t)dx;
                break;
            }
    for (int dx = 0; dx < 9; ++dx)
        wr(view, (uint32_t)(4 + dx * 2), 0);
    for (int si = 0; si < 9; ++si)
        for (int di = 0; di < 9; ++di) {
            uint8_t *rec = view + 0x16 + si * 0x48 + di * 8;
            for (int k = 0; k < 8; ++k)
                rec[k] = 0;
            rec[0] |= 1;
            int16_t owner = tiles[(uint16_t)(((int16_t)rd(viewport, 0) + di) * 0xe0 +
                                             ((int16_t)rd(viewport, 2) + si) * 2 + 1)] & 0xf;
            if (owner > 8)
                owner = 8;
            rec[1] = (uint8_t)((rec[1] & 0x83) | (uint8_t)((first[owner] & 0x1f) << 2));
        }
    view[0x29e] = 1;
    view[0x29f] &= 0xfe;
}

/* 1.02 8611:2d7c (FUN_8611_2d7c): for each of the 22 site records (0x1d bytes from 3c04:0xcff, from the last) of state 1
   and whose position (words +3 x, +5 y) is in the viewport: a site whose seen byte has bit 6 sets the record's
   byte +3 bit 0, its low bits 1..4 to the site's index, view flag +0x29e bit 6 and word 4 + 2 * index = 1; one without
   it gets +3 bit 6 and +0x29e bit 5. (The word at 4 + 2 * index runs past the 9-word table for indices above 8, as
   in the original.) */
void w2c_constructItemDataBlock(uint8_t *view, const uint8_t *viewport, const uint8_t *sites, const uint8_t *seen)
{
    for (int16_t cx = 0x15; cx >= 0; --cx) {
        const uint8_t *s = sites + cx * 0x1d;
        if (s[0] != 1)
            continue;
        int16_t x = (int16_t)rd(s, 3), y = (int16_t)rd(s, 5);
        if (x < (int16_t)rd(viewport, 2) || x > (int16_t)rd(viewport, 6) || y < (int16_t)rd(viewport, 0) ||
            y > (int16_t)rd(viewport, 4))
            continue;
        int16_t si = (int16_t)(x - (int16_t)rd(viewport, 2)), di = (int16_t)(y - (int16_t)rd(viewport, 0));
        uint8_t *rec = view + si * 0x48 + di * 8;
        if ((seen[(uint16_t)(y * 0x70 + x)] >> 6) & 1) {
            rec[0x19] |= 1;
            rec[0x19] = (uint8_t)((rec[0x19] & 0xe1) | (uint8_t)((cx & 0xf) << 1));
            view[0x29e] |= 0x40;
            wr(view, (uint32_t)(4 + cx * 2), 1);
        } else {
            rec[0x19] |= 0x40;
            view[0x29e] |= 0x20;
        }
    }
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
    if (leader == NULL || (int16_t)rd(count, 0) <= 0 || !((int16_t)rd(start, 0) < (int16_t)rd(count, 0)))
        return;
    int16_t y0 = (int16_t)rd(viewport, 0), y1 = (int16_t)rd(viewport, 4);
    int16_t x0 = (int16_t)rd(viewport, 2), x1 = (int16_t)rd(viewport, 6);
    for (int16_t cx = (int16_t)rd(start, 0); (int16_t)rd(count, 0) - 1 > cx; ++cx) {
        int16_t x = (int16_t)rd(route, (uint32_t)(4 + cx * 4)), y = (int16_t)rd(route, (uint32_t)(6 + cx * 4));
        if (x < x0 || x > x1 || y < y0 || y > y1)
            continue;
        int mark = cx < (int16_t)rd(split, 0) ? 1 : 2;
        uint8_t *rec = view + (x - x0) * 0x48 + (y - y0) * 8;
        rec[0x1b] = (uint8_t)((rec[0x1b] & 0xcf) | (uint8_t)(mark << 4));
        view[0x29e] |= 0x80;
    }
    int16_t dx = (int16_t)rd(route, 0), dy = (int16_t)rd(route, 2);
    if (dx < x0 || dx > x1 || dy < y0 || dy > y1)
        return;
    uint8_t *rec = view + (dx - x0) * 0x48 + (dy - y0) * 8;
    rec[0x1b] |= 0x40;
    uint16_t bits = (uint16_t)((int16_t)(int8_t)leader[4] & 0x1f);
    wr(rec, 0x1b, (uint16_t)((rd(rec, 0x1b) & 0xf07f) | (bits << 7)));
    view[0x29f] |= 1;
    wr(view, 0x2a0, (uint16_t)(dx - x0));
    wr(view, 0x2a2, (uint16_t)(dy - y0));
    wr(view, 0x2a4, (uint16_t)(int16_t)(int8_t)leader[4]);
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
    if (rd(hidden, 0) != 0)
        w2c_updateFogTilesBlock(-1, fogY, hidden, viewport, flag, counter, cache, seen, lookup, dx, dy);
    int16_t cx = 0;
    for (int16_t di = (int16_t)rd(viewport, 2); (int16_t)rd(viewport, 6) >= di; ++di, ++cx) {
        int16_t si = 0;
        for (int16_t row = (int16_t)rd(viewport, 0); (int16_t)rd(viewport, 4) >= row; ++row, ++si) {
            uint8_t *rec = view + cx * 0x48 + si * 8;
            uint8_t t0 = tiles[(uint16_t)(row * 0xe0 + di * 2)], t1 = tiles[(uint16_t)(row * 0xe0 + di * 2 + 1)];
            if (t0 >= 0x60) {
                uint16_t v = (uint16_t)((t0 - 0x60) & 0xff);
                wr(rec, 0x16, (uint16_t)((rd(rec, 0x16) & 0xfc03) | (v << 2)));
                rec[0x16] |= 2;
                view[0x29e] |= 2;
            } else {
                wr(rec, 0x16, (uint16_t)((rd(rec, 0x16) & 0xfc03) | (t0 << 2)));
            }
            if ((t1 >> 7) & 1) {
                rec[0x19] |= 0x20;
                view[0x29e] |= 0x10;
            }
            if ((t1 >> 5) & 1) {
                rec[0x1b] |= 8;
                view[0x29e] |= 4;
            }
            uint8_t s = seen[(uint16_t)(row * 0x70 + di)] & 0x1f;
            if (s != 0) {
                rec[0x1a] |= 0x20;
                wr(rec, 0x1a, (uint16_t)((rd(rec, 0x1a) & 0xf83f) | (uint16_t)(((s - 1) & 0x1f) << 6)));
                view[0x29e] |= 8;
            }
            if ((int8_t)cache[cx * 9 + si] >= 0) {
                rec[0x19] |= 0x80;
                rec[0x1a] = (uint8_t)((rec[0x1a] & 0xe0) | (cache[cx * 9 + si] & 0x1f));
            }
        }
    }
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
    int16_t x0 = (int16_t)rd(viewport, 2), x1 = (int16_t)rd(viewport, 6);
    int16_t y0 = (int16_t)rd(viewport, 0), y1 = (int16_t)rd(viewport, 4);
    for (int16_t cx = (int16_t)rd(armyCount, 0); cx-- > 0;) {
        const uint8_t *a = armies + cx * 0x16;
        int16_t x = (int16_t)rd(a, 0), y = (int16_t)rd(a, 2);
        if (x < 0 || a[5] == 0xff || y < y0 || y > y1 || x < x0 || x > x1)
            continue;
        int16_t di = (int16_t)(x - x0), row = (int16_t)(y - y0);
        uint8_t *rec = view + di * 0x48 + row * 8;
        uint16_t count = (uint16_t)(((rd(rec, 0x17) >> 7) & 0x1f) + 1) & 0x1f;
        wr(rec, 0x17, (uint16_t)((rd(rec, 0x17) & 0xf07f) | (count << 7)));
        int16_t owner = a[5] == 0xf ? 8 : (int8_t)a[5];
        rec[0x18] = (uint8_t)((rec[0x18] & 0xf) | (uint8_t)((owner & 0xf) << 4));
        int8_t mine = (int8_t)table[((rec[0x18] >> 4) & 0xf) * 0x1d + (int8_t)a[4]];
        int8_t shown = (int8_t)table[((rec[0x18] >> 4) & 0xf) * 0x1d + ((rec[0x17] >> 2) & 0x1f)];
        if (mine > shown)
            rec[0x17] = (uint8_t)((rec[0x17] & 0x83) | (uint8_t)(((int8_t)a[4] & 0x1f) << 2));
        if ((rd(a, 0xc) & 0x1000) && !((tiles[(uint16_t)(y * 0xe0 + x * 2 + 1)] >> 7) & 1))
            rec[0x17] = (uint8_t)((rec[0x17] & 0x83) | 0x14);
        wr(view, (uint32_t)(4 + ((rec[0x18] >> 4) & 0xf) * 2), 1);
    }
    if (leader == NULL)
        return;
    int16_t x = (int16_t)rd(leader, 0), y = (int16_t)rd(leader, 2);
    if (x < x0 || x > x1 || y < y0 || y > y1)
        return;
    uint8_t *rec = view + (x - x0) * 0x48 + (y - y0) * 8;
    int16_t type = (rd(leader, 0xc) & 0x1000) ? 5 : (int8_t)leader[4];
    rec[0x17] = (uint8_t)((rec[0x17] & 0x83) | (uint8_t)((type & 0x1f) << 2));
    rec[0x1c] |= 0x10;
    rec[0x18] = (uint8_t)((rec[0x18] & 0xf) | (uint8_t)(((int8_t)leader[5] & 0xf) << 4));
}
