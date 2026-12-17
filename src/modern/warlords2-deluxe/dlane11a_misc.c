#include "dlane11a.h"
#include <stdio.h>
#include <string.h>

/* _xInitDice: the original reads time() and seeds the Borland rand state with its low word. */
void w2d_xInitDiceBlocks(uint32_t *state, uint8_t *stage)
{
    w2d_xInitDice(state, W2D_CALL(w2d_l11_aTime)(stage));
}

static void put16(uint8_t *p, unsigned n)
{
    p[0] = (uint8_t)n;
    p[1] = (uint8_t)(n >> 8);
}

static void put32(uint8_t *p, uint32_t n)
{
    put16(p, n & 0xffffu);
    put16(p + 2, n >> 16);
}

/* The palette resource as W2.FGI stores it: a PALT.RES group holding one type 10 entry whose
 * record is the id word, 768 colours and 256 attributes. */
static void write_archive(FILE *file, int16_t id, const uint8_t *record)
{
    uint8_t header[128] = { 'P', 'A', 'L', 'T', '.', 'R', 'E', 'S' };
    uint8_t entry[12], group[96], leaf[12], id_word[2];
    uint32_t group_bytes = 96u + 12u + 1026u;
    memset(entry, 0, sizeof entry);
    memset(group, 0, sizeof group);
    memset(leaf, 0, sizeof leaf);
    put32(header + 16, 12u + group_bytes);
    put16(entry, 10);
    put32(entry + 4, 12);
    put32(entry + 8, group_bytes);
    put16(group + 4, 1);
    put16(leaf, 10);
    put16(leaf + 2, (uint16_t)id);
    put32(leaf + 4, 96u + 12u);
    put32(leaf + 8, 1026);
    put16(id_word, (uint16_t)id);
    fwrite(header, 1, sizeof header, file);
    fwrite(entry, 1, sizeof entry, file);
    fwrite(group, 1, sizeof group, file);
    fwrite(leaf, 1, sizeof leaf, file);
    fwrite(id_word, 1, 2, file);
    fwrite(record + 2, 1, 1024, file);
}

/* _xSetPal: the original asks the resource manager for palette type 10 and sets the DAC from the
 * record. The adapter asks the same stub, gives the live reader the record as an archive, then
 * applies the palette it returned to the DAC model and the attribute table. */
int16_t w2d_xSetPalBlocks(int16_t id, uint8_t *record, uint8_t *attributes, uint8_t *dac)
{
    W2DDisplayPalette palette;
    int16_t result;
    FILE *archive = tmpfile();
    int found = W2D_CALL(w2d_l11_aFindResource)(10, id, record);
    (void)dac;
    if (!archive) return -1;
    if (found) write_archive(archive, id, record);
    rewind(archive);
    memset(&palette, 0, sizeof palette);
    result = w2d_xSetPal(archive, id, &palette);
    fclose(archive);
    if (result == 0) {
        memcpy(record + 2, palette.colors, sizeof palette.colors);
        W2D_CALL(w2d_l11_aSetPalette)(record + 2);
        memcpy(attributes, palette.attributes, sizeof palette.attributes);
    }
    return result;
}
