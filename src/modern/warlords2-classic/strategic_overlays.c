#include "army_stack_dialogs.h"

/* 828e:06fd (War3/ds.cpp's getNearestSiteAt is the later version). Sites are the
 * 31-byte records at 3c04:0x811: x (+0), y (+2) and the mask of sides that know
 * the site (+0x1d). */

enum { SITE_SIZE = 0x1f, SITE_X = 0, SITE_Y = 2, SITE_KNOWN = 0x1d, FAR_AWAY = 1000 };

static int16_t word_at(const uint8_t *p)
{
    return (int16_t)(p[0] | p[1] << 8);
}

int16_t w2c_getNearestSiteAt(const W2cSiteSearch *s, int16_t x, int16_t y, int16_t seen_only)
{
    int16_t best = -1, nearest = FAR_AWAY;
    for (int i = 0; i < s->count; ++i) {
        const uint8_t *site = s->sites + i * SITE_SIZE;
        uint16_t bit = (uint16_t)(1u << (s->side & 0x1f));
        if (!((uint16_t)word_at(site + SITE_KNOWN) & bit))
            continue;
        int16_t sx = word_at(site + SITE_X), sy = word_at(site + SITE_Y);
        if (s->hidden_map && seen_only && !s->ops->visible(s->ops->context, 1, sx, sy))
            continue;
        int16_t distance = s->ops->distance(s->ops->context, x, y, sx, sy);
        if (distance < nearest) {
            best = (int16_t)i;
            nearest = distance;
        }
    }
    return best;
}
