#include "palette_cycle.h"
#include "deluxe.h"
#include "scenario.h"
#include <string.h>

static W2DColorCycle *add_cycle(W2DPaletteCycles *cycles, int16_t first, int16_t length, int8_t delay)
{
    for (int i = 0; i < 8; ++i) {
        W2DColorCycle *slot = &cycles->slots[i];
        if (slot->active) continue;
        slot->active = 1;
        slot->first = first;
        slot->length = length;
        slot->delay = delay;
        slot->last_tick = 0;
        cycles->enabled = 1;
        return slot;
    }
    return NULL;
}

void w2d_xAddGroupColorCycle(W2DPaletteCycles *cycles, int16_t first, int16_t length, int8_t delay)
{
    if ((unsigned)first >= 256 || length == 0 ||
        length < first - 256 || length > 256 - first) return;
    add_cycle(cycles, first, length, delay);
}

void w2d_xAddSingleColorCycle(W2DPaletteCycles *cycles, int16_t color, int8_t delay,
                              int16_t count, const uint8_t *sequence)
{
    if ((unsigned)color >= 256 || count < 1 || count > 16 || !sequence) return;
    W2DColorCycle *slot = add_cycle(cycles, color, 1, delay);
    if (!slot) return;
    slot->frame = 0;
    slot->count = (uint8_t)count;
    memcpy(slot->sequence, sequence, 3 * count);
}

void w2d_xStopColorCycle(W2DPaletteCycles *cycles, int16_t first)
{
    int still_active = 0;
    for (int i = 0; i < 8; ++i) {
        W2DColorCycle *slot = &cycles->slots[i];
        if (slot->first == first) slot->active = 0;
        else if (slot->active) still_active = 1;
    }
    if (!still_active) cycles->enabled = 0;
}

void w2d_xStopAllColorCycle(W2DPaletteCycles *cycles)
{
    cycles->enabled = 0;
    for (int i = 0; i < 8; ++i) cycles->slots[i].active = 0;
}

int w2d_xUpdateColorCycle(W2DPaletteCycles *cycles, W2DDisplayPalette *palette, uint32_t bios_ticks)
{
    if (!cycles->enabled) return 0;
    int updated = 0;
    for (int i = 0; i < 8; ++i) {
        W2DColorCycle *slot = &cycles->slots[i];
        if (!slot->active) continue;
        /* The DOS code uses signed comparisons and also advances when the BIOS
         * clock rolls back at midnight. It advances at most one frame per call. */
        uint32_t due = slot->last_tick + (uint32_t)(int32_t)slot->delay;
        if ((int32_t)bios_ticks <= (int32_t)due && (int32_t)bios_ticks >= (int32_t)slot->last_tick) continue;
        uint8_t (*rgb)[3] = &palette->colors[slot->first];
        int count = slot->length;
        uint8_t saved[3];
        if (count == 1) {
            /* A reused group of length one retains its earlier sequence.
             * A fresh slot has no frames until a single-colour sequence is supplied. */
            if (!slot->count) continue;
            for (int c = 0; c < 3; ++c) rgb[0][c] = slot->sequence[slot->frame][c] & 63;
            if (++slot->frame == slot->count) slot->frame = 0;
        } else if (count < 0) {
            count = -count;
            memcpy(saved, rgb[count - 1], 3);
            memmove(rgb + 1, rgb, (count - 1) * 3);
            memcpy(rgb, saved, 3);
        } else {
            memcpy(saved, rgb, 3);
            memmove(rgb, rgb + 1, (count - 1) * 3);
            memcpy(rgb[count - 1], saved, 3);
        }
        slot->last_tick = bios_ticks;
        updated = 1;
    }
    return updated;
}

void w2d_startMapColorCycles(W2DPaletteCycles *cycles, const int16_t rows[3][3])
{
    w2d_xAddGroupColorCycle(cycles, 137, -7, 3);
    for (int i = 0; i < 3 && rows[i][0] != -1; ++i) {
        w2d_xAddGroupColorCycle(cycles, rows[i][0], rows[i][1], (int8_t)rows[i][2]);
        cycles->map_first[i] = rows[i][0];
    }
}

void w2d_stopMapColorCycles(W2DPaletteCycles *cycles)
{
    w2d_xStopColorCycle(cycles, 137);
    for (int i = 0; i < 3; ++i) {
        if (cycles->map_first[i] == -1) continue;
        w2d_xStopColorCycle(cycles, cycles->map_first[i]);
        cycles->map_first[i] = -1;
    }
}

int w2d_loadMapColorCycles(W2DPaletteCycles *cycles, W2DDisplayPalette *palette,
                           const char *install, const char *scenario, const char *terrain)
{
    const char *group = "SCENARIO", *directory = scenario;
    FILE *file = w2d_openGameAsset(install, group, directory, "W2DELUXE", ".PAL");
    if (!file) {
        group = "TERRAIN";
        directory = terrain;
        file = w2d_openGameAsset(install, group, directory, "W2DELUXE", ".PAL");
    }
    if (file) {
        W2DDisplayPalette custom;
        size_t size = fread(custom.colors, 1, sizeof(custom.colors), file);
        size_t attrs = fread(custom.attributes, 1, sizeof(custom.attributes), file);
        int valid = size == sizeof(custom.colors) && (!attrs || attrs == sizeof(custom.attributes)) && !ferror(file);
        fclose(file);
        if (!valid) return 0;
        if (!attrs) w2d_clearPaletteAttributes(custom.attributes);
        *palette = custom;
    }
    int16_t rows[3][3] = {{-1}, {-1}, {-1}};
    file = w2d_openGameAsset(install, group, directory, "ANIM", ".PAL");
    if (file) {
        char line[80];
        for (int i = 0; i < 3 && fgets(line, sizeof(line), file); ++i) {
            int first, length, delay;
            if (sscanf(line, "%d,%d,%d", &first, &length, &delay) != 3 || first == -1) break;
            if (first < 0 || first >= 256 || length < -256 || length > 256) break;
            rows[i][0] = (int16_t)first;
            rows[i][1] = (int16_t)length;
            rows[i][2] = (int8_t)delay;
        }
        fclose(file);
    }
    w2d_xStopAllColorCycle(cycles);
    for (int i = 0; i < 3; ++i) cycles->map_first[i] = -1;
    w2d_startMapColorCycles(cycles, rows);
    return 1;
}
