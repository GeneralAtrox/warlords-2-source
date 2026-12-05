#include "pilot_s.h"

#include <string.h>

#include "pilot_c.h"
#include "pilot_h.h"
#include "pilot_i.h"
#include "pilot_p.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static int16_t int16At(const uint8_t *block, uint16_t at)
{
    return (int16_t)word16(block, at);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* 1.02 4d71:033a (FUN_4d71_033a): Mark eligible tiles near type 6 as type 5 and redraw them.
 * workspace is the block behind DAT_451b_002a. miniMapOn is DS:26c2,
 * and terrain is the minimap terrain block at 1158:0000. */
void w2c_markTilesNearTerrain6(uint8_t *workspace, const uint8_t *miniMapOn,
                               const uint8_t *terrain)
{
    enum { mapWidth = 112, mapHeight = 156, tileBase = 0x6120 };

    for (int16_t x = 0; x < mapWidth; ++x) {
        for (int16_t y = 0; y < mapHeight; ++y) {
            uint16_t offset = tileBase + y * mapWidth + x;
            uint8_t tile = workspace[offset];
            if (tile == 6 || tile == 5) {
                continue;
            }
            if (w2c_terrainNear(x, y, 6, workspace)) {
                workspace[offset] = 5;
                w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
            }
        }
    }
}

static int16_t siteCoordinate(const uint8_t *sites, uint16_t index, uint16_t field)
{
    /* Wrap the segment offset before rebasing to the count word. */
    uint16_t offset = (uint16_t)(index * 0x41u + 0x157du + field);
    return int16At(sites + (offset - 0x157b), 0);
}

/* 1.02 5311:0e22 (FUN_5311_0e22): Mark two unused sites at distance 30 through 70.
 * r is the random state. sites is DAT_3c04_157b and the records following it. */
int16_t w2c_pickDistantSitePair(W2cRandom *r, uint8_t *selection, uint8_t *firstOut,
                                uint8_t *secondOut, const uint8_t *sites)
{
    enum { selectionOffset = 600, attempts = 80 };

    for (;;) {
        uint16_t first = UINT16_MAX;
        for (int16_t attempt = 0; attempt < attempts; ++attempt) {
            uint16_t candidate = w2c_dice(r, 1, int16At(sites, 0), -1);
            if (selection[(uint16_t)(selectionOffset + candidate)] == 0) {
                first = candidate;
                break;
            }
        }
        if (first == UINT16_MAX) {
            return 0;
        }

        selection[(uint16_t)(selectionOffset + first)] = 1;
        int16_t firstX = siteCoordinate(sites, first, 0);
        int16_t firstY = siteCoordinate(sites, first, 2);
        uint16_t second = UINT16_MAX;
        int16_t bestRoll = -1;

        for (uint16_t remaining = word16(sites, 0); remaining != 0;) {
            uint16_t candidate = --remaining;
            if (selection[(uint16_t)(selectionOffset + candidate)] != 0) {
                continue;
            }

            int16_t y = siteCoordinate(sites, candidate, 2);
            int16_t x = siteCoordinate(sites, candidate, 0);
            int16_t distance = w2c_mapDistance(firstX, firstY, x, y);
            if (distance < 30 || distance > 70) {
                continue;
            }

            int16_t roll = w2c_dice(r, 1, 1000, 0);
            if (roll > bestRoll) {
                bestRoll = roll;
                second = candidate;
            }
        }

        if (second != UINT16_MAX) {
            selection[(uint16_t)(selectionOffset + second)] = 1;
            put16(firstOut, 0, first);
            put16(secondOut, 0, second);
            return 1;
        }
    }
}

/* 1.02 4c49:0ce7 (FUN_4c49_0ce7): Convert type-2 tiles to type 3 near types 7, 5 or 6.
 * workspace is the block behind DAT_451b_002a. miniMapOn is DS:26c2,
 * and terrain is the minimap terrain block at 1158:0000. */
void w2c_convertTile2NearTypes5To7(uint8_t *workspace, const uint8_t *miniMapOn,
                                  const uint8_t *terrain)
{
    enum { mapWidth = 112, mapHeight = 156, tileBase = 0x6120 };

    for (int16_t x = 0; x < mapWidth; ++x) {
        for (int16_t y = 0; y < mapHeight; ++y) {
            uint16_t tile = tileBase + y * mapWidth + x;
            if (workspace[tile] != 2) {
                continue;
            }

            if (w2c_mapWorkspaceNeighbourIsTile7(x, y, workspace)) {
                workspace[tile] = 3;
                w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
            }
            if (w2c_terrainNear(x, y, 5, workspace)) {
                workspace[tile] = 3;
                w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
            }
            if (w2c_terrainNear(x, y, 6, workspace)) {
                workspace[tile] = 3;
                w2c_drawMiniMapCell(x, y, miniMapOn, terrain, workspace);
            }
        }
    }
}

/* 1.02 6536:1610 (sage_build_offer_list): Build the sage's offer list from
 * the records and names in DAT_3c04, the position at ds:4128, and the
 * special names at ds:0c84. Store the list and count at ds:482e onward. */
void w2c_sageBuildOfferList(const uint8_t *world, const uint8_t *sagePosition,
                           const uint8_t *specialNames, uint8_t *offers)
{
    uint16_t count = 0;
    uint8_t listedType4 = 0;
    uint8_t listedType5 = 0;

    for (int16_t index = 0; index < int16At(world, 0x80f); ++index) {
        uint16_t record = (uint16_t)(index * 0x1fu);
        if (word16(world, (uint16_t)(record + 0x82c)) == 0) {
            continue;
        }

        uint16_t playerMask = (uint16_t)(UINT32_C(1) << (world[0x110] & 31));
        if (word16(world, (uint16_t)(record + 0x82e)) & playerMask) {
            continue;
        }

        int16_t distance = w2c_mapDistance(
            int16At(world, (uint16_t)(record + 0x811)),
            int16At(world, (uint16_t)(record + 0x813)),
            int16At(sagePosition, 2), int16At(sagePosition, 0));
        if (distance >= 0x23) {
            continue;
        }

        uint8_t type = world[(uint16_t)(record + 0x829)];
        uint16_t offerId;
        const uint8_t *name;
        if (type == 4) {
            if (listedType4) {
                continue;
            }
            listedType4 = 1;
            offerId = 0xffff;
            name = specialNames;
        } else if (type == 5) {
            if (listedType5) {
                continue;
            }
            listedType5 = 1;
            offerId = 0xfffe;
            name = specialNames + 5;
        } else if (type == 2) {
            uint8_t rawIndex = world[(uint16_t)(record + 0x82a)];
            int16_t nameIndex = rawIndex < 0x80 ? rawIndex : rawIndex - 0x100;
            offerId = (uint16_t)nameIndex;
            name = world + (uint16_t)(0xce9 + nameIndex * 0x1d);
        } else {
            continue;
        }

        /* The two destination offsets wrap in DS before rebasing. */
        uint16_t idOffset = (uint16_t)(0x4bfcu + count * 2u);
        uint16_t textOffset = (uint16_t)(0x483cu + count * 0x20u);
        put16(offers + (idOffset - 0x482e), 0, offerId);
        strcpy((char *)offers + (textOffset - 0x482e), (const char *)name);
        ++count;
    }

    put16(offers, 0, count);
}

/* 1.02 5311:0565 (FUN_5311_0565): Find the minimum signed distance to
 * a present point in the caller's parallel arrays of 50 coordinates. */
int16_t w2c_nearestListedPointDistance(const uint8_t *locations, int16_t x, int16_t y)
{
    int16_t nearest = 10000;

    for (uint16_t remaining = 50; remaining != 0; --remaining) {
        uint16_t offset = (remaining - 1) * 2;
        int16_t pointX = int16At(locations, offset);
        if (pointX == -1) {
            continue;
        }

        int16_t pointY = int16At(locations, offset + 0x64);
        int16_t distance = w2c_mapDistance(x, y, pointX, pointY);
        if (distance < nearest) {
            nearest = distance;
        }
    }

    return nearest;
}

/* 1.02 5311:0f4b (FUN_5311_0f4b): Mark nearby locations in the caller's
 * buffer using the count and coordinate records at DAT_3c04_157b onward. */
void w2c_markNearbyLocations(uint8_t *flags, int16_t x, int16_t y, const uint8_t *world)
{
    for (uint16_t remaining = word16(world, 0x157b); remaining != 0; --remaining) {
        uint16_t index = remaining - 1;
        uint16_t coordinateOffset = (uint16_t)(0x157du + index * 0x41u);
        int16_t locationX = int16At(world, coordinateOffset);
        int16_t locationY = int16At(world, (uint16_t)(coordinateOffset + 2u));

        if (w2c_mapDistance(x, y, locationX, locationY) < 10) {
            flags[(uint16_t)(0x258u + index)] = 1;
        }
    }
}

/* 1.02 57ea:0981 (FUN_57ea_0981): Find the nearest record on class-10
 * terrain using tiles at 3bfc:0000, the class table at DAT_3c04_0710,
 * and the count and records at DAT_3c04_157b. */
int16_t w2c_nearestTerrainClassTenDistance(int16_t x, int16_t y, int16_t ownerFilter,
                                           const uint8_t *tiles, const uint8_t *terrainClasses,
                                           const uint8_t *records)
{
    const int32_t countOffset = 0x157b;
    int16_t bestDistance = 10000;

    for (uint16_t remaining = word16(records, 0); remaining != 0; --remaining) {
        uint16_t recordOffset = (uint16_t)((remaining - 1u) * 0x41u);
        /* Wrap the effective offsets before rebasing to the count word. */
        int32_t yOffset = (uint16_t)(recordOffset + 0x157fu) - countOffset;
        int32_t xOffset = (uint16_t)(recordOffset + 0x157du) - countOffset;
        int16_t recordY = int16At(records + yOffset, 0);
        int16_t recordX = int16At(records + xOffset, 0);
        uint16_t tileOffset = (uint16_t)(recordY * 0xe0 + recordX * 2);
        if (terrainClasses[tiles[tileOffset]] != 10) {
            continue;
        }

        if (ownerFilter != -1) {
            int32_t ownerOffset = (uint16_t)(recordOffset + 0x1592u) - countOffset;
            uint8_t owner = records[ownerOffset];
            int16_t signedOwner = owner < 0x80 ? owner : owner - 0x100;
            if (signedOwner != ownerFilter) {
                continue;
            }
        }

        int16_t distance = w2c_mapDistance(x, y, recordX, recordY);
        if (distance < bestDistance) {
            bestDistance = distance;
        }
    }

    return bestDistance;
}

/* 1.02 4f5f:05ae (FUN_4f5f_05ae): Converts interior terrain 7 to 5 in the
 * workspace behind DS:3f8a. Redraws use the flag at DS:26c2 and terrain at 1158:0000. */
void w2c_expandTerrainFive(uint8_t *colours, const uint8_t *miniMapOn, const uint8_t *terrain)
{
    enum { mapWidth = 112, mapHeight = 156, tilesOffset = 0x6120 };

    for (int16_t x = 1; x < mapWidth - 1; ++x) {
        for (int16_t y = 1; y < mapHeight - 1; ++y) {
            uint8_t *tile = colours + tilesOffset + y * mapWidth + x;
            if (*tile != 7) {
                continue;
            }

            int16_t neighbours = tile[mapWidth] == 5;
            neighbours += tile[-mapWidth] == 5;
            neighbours += tile[1] == 5;
            neighbours += tile[-1] == 5;
            if (neighbours >= 3) {
                *tile = 5;
                w2c_drawMiniMapCell(x, y, miniMapOn, terrain, colours);
            }
        }
    }
}

static uint16_t armyOffset(uint16_t army)
{
    return (uint16_t)(0x8880u + 0x16u * army);
}

/* 1.02 6087:11f8 (FUN_6087_11f8): Store the nearest available visible army and its distance.
 * map includes the army table at 2e1d:8880. visibility is at 29d9:0000.
 * records, terrainClasses, cityCount, cities, ownerBeforeCities, and currentSide
 * are the blocks in segment 3c04 used by the visibility test. */
void w2c_findNearestVisibleArmyTarget(int16_t slot, uint8_t *selection,
    const uint8_t *records, const uint8_t *visibility, const uint8_t *map,
    const uint8_t *terrainClasses, const uint8_t *cityCount, const uint8_t *cities,
    const uint8_t *ownerBeforeCities, const uint8_t *currentSide)
{
    uint16_t currentArmy = word16(selection, (uint16_t)(2u * (uint16_t)slot));
    uint16_t currentArmyAt = armyOffset(currentArmy);
    uint16_t bestRecord = UINT16_MAX;
    int16_t bestDistance = 100;
    int16_t maxDistance = (map[(uint16_t)(currentArmyAt + 0x0eu)] & 0x0f) == 1 ? 5 : 15;

    for (int16_t record = 21; record >= 0; --record) {
        uint16_t recordAt = record * 0x1d;
        int16_t x = int16At(records, recordAt + 3);
        int16_t y = int16At(records, recordAt + 5);
        if (!w2c_armyRecordVisibleToSide(record, records, visibility, map,
                terrainClasses, cityCount, cities, ownerBeforeCities, currentSide)) {
            continue;
        }

        uint8_t available = 1;
        for (int16_t otherSlot = 5; otherSlot >= 0; --otherSlot) {
            if (otherSlot == slot) {
                continue;
            }
            uint16_t otherArmy = word16(selection, 2 * otherSlot);
            if (otherArmy == UINT16_MAX) {
                continue;
            }
            uint16_t otherArmyAt = armyOffset(otherArmy);
            if ((map[(uint16_t)(otherArmyAt + 0x0eu)] & 0x0f) == 2 &&
                (map[(uint16_t)(otherArmyAt + 0x0fu)] >> 1) == record) {
                available = 0;
            }
        }
        if (!available) {
            continue;
        }

        int16_t currentY = int16At(map, (uint16_t)(currentArmyAt + 2u));
        int16_t currentX = int16At(map, currentArmyAt);
        int16_t distance = w2c_mapDistance(x, y, currentX, currentY);
        if (distance <= maxDistance && distance < bestDistance) {
            bestRecord = record;
            bestDistance = distance;
        }
    }

    put16(selection, 0x3c, bestRecord);
    put16(selection, 0x3e, (uint16_t)bestDistance);
}

