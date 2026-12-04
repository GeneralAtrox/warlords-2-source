#include "pilot_f.h"
#include "pilot_a.h"

static uint16_t get16(const uint8_t *p, uint16_t at) { return (uint16_t)(p[at] | p[(uint16_t)(at + 1)] << 8); }
static void put16(uint8_t *p, uint16_t at, uint16_t v)
{
    p[at] = (uint8_t)v;
    p[(uint16_t)(at + 1)] = (uint8_t)(v >> 8);
}

/*
 * 1.02 66d4:0b36 (FUN_66d4_0b36) - tile an order record points at. 'records' is the 29-byte order array from 0xcff:
 * signed kind byte +0, target index word +1, own tile words +3 and +5. Kind 1 gives the record's own tile, kind 2 the
 * tile (words +0 and +2) of site record 'index' (31 bytes each, 'sites' from 0x811), kind 3 that of army record
 * 'index' (22 bytes each, 'armies' from 0x8880). Kind 0 gives 0 and writes nothing; any other kind gives 1 and
 * writes nothing. The kind is jumped through a table at code byte 0xc19 (0, 1, 3, 2 -> its four targets).
 */
int16_t w2c_orderTargetTile(int16_t record, int16_t *x, int16_t *y, const uint8_t *records, const uint8_t *sites,
                            const uint8_t *armies)
{
    uint16_t at = (uint16_t)(record * 0x1d);
    uint16_t index = get16(records, (uint16_t)(at + 1));
    switch ((uint8_t)records[at]) {
    case 0:
        return 0;
    case 1:
        *x = (int16_t)get16(records, (uint16_t)(at + 3));
        *y = (int16_t)get16(records, (uint16_t)(at + 5));
        break;
    case 2:
        *x = (int16_t)get16(sites, (uint16_t)(index * 0x1f));
        *y = (int16_t)get16(sites, (uint16_t)(index * 0x1f + 2));
        break;
    case 3:
        *x = (int16_t)get16(armies, (uint16_t)(index * 0x16));
        *y = (int16_t)get16(armies, (uint16_t)(index * 0x16 + 2));
        break;
    default:
        break;
    }
    return 1;
}

/*
 * 1.02 5311:0ad0 (FUN_5311_0ad0) - up to 8 tries: roll 1d12-1, take that entry of the 4-byte (dx, dy) table at
 * data 0x382 into out, add (dx, dy) to it, and stop with 1 when the random-map workspace tile byte at
 * +0x6120 + y*0x70 + x is 7, 4 or 5. Gives 0 after 8 misses, with out left at the last try.
 * workspace is what the far pointer at 451b:002a points at.
 */
int16_t w2c_randomNearbyTileIs457(W2cRandom *random, int16_t dx, int16_t dy, int16_t *out, const uint8_t *offsets,
                                  const uint8_t *workspace)
{
    for (int tries = 8; tries > 0; --tries) {
        uint16_t pick = (uint16_t)w2c_dice(random, 1, 12, -1);
        out[0] = (int16_t)(get16(offsets, (uint16_t)(pick * 4)) + (uint16_t)dx);
        out[1] = (int16_t)(get16(offsets, (uint16_t)(pick * 4 + 2)) + (uint16_t)dy);
        uint8_t tile = workspace[(uint16_t)(out[1] * 0x70 + out[0] + 0x6120)];
        if (tile == 7 || tile == 4 || tile == 5)
            return 1;
    }
    return 0;
}

/*
 * 1.02 4d71:057b (random_map_link_nodes) - random-map workspace: node count at +0x611e, nodes of 14 bytes from
 * +0x5dd6 (x word, y word, kind word at +4, link count at +6, link list from +8). With at least 2 nodes each node
 * gets 1d2-1 links (kind 1) or 1d4-1 links (others), at most count-1, each the nearest node by Chebyshev distance
 * that is not itself and not already in its list (-1 when none is left under distance 10000).
 */
void w2c_linkRandomMapNodes(W2cRandom *random, uint8_t *workspace)
{
    int16_t count = (int16_t)get16(workspace, 0x611e);
    if (count <= 1)
        return;
    for (int16_t node = 0; node < (int16_t)get16(workspace, 0x611e); ++node) {
        uint16_t at = (uint16_t)(node * 0xe);
        int16_t roll = get16(workspace, (uint16_t)(at + 0x5dda)) == 1 ? w2c_dice(random, 1, 2, -1)
                                                                      : w2c_dice(random, 1, 4, -1);
        int16_t last = (int16_t)(get16(workspace, 0x611e) - 1);
        put16(workspace, (uint16_t)(at + 0x5ddc), (uint16_t)(last <= roll ? last : roll));
        for (int16_t link = 0; link < (int16_t)get16(workspace, (uint16_t)(at + 0x5ddc)); ++link) {
            int16_t best = 10000, bestNode = -1;
            for (int16_t other = 0; other < (int16_t)get16(workspace, 0x611e); ++other) {
                int16_t k = 0;
                if (other == node)
                    continue;
                while (k < link && (int16_t)get16(workspace, (uint16_t)(at + k * 2 + 0x5dde)) != other)
                    ++k;
                if (k != link)
                    continue;
                uint16_t o = (uint16_t)(other * 0xe);
                int16_t distance = w2c_chebyshevDistance(
                    (int16_t)get16(workspace, (uint16_t)(o + 0x5dd6)), (int16_t)get16(workspace, (uint16_t)(o + 0x5dd8)),
                    (int16_t)get16(workspace, (uint16_t)(at + 0x5dd6)), (int16_t)get16(workspace, (uint16_t)(at + 0x5dd8)));
                if (distance < best) {
                    best = distance;
                    bestNode = other;
                }
            }
            put16(workspace, (uint16_t)(at + link * 2 + 0x5dde), (uint16_t)bestNode);
        }
    }
}
