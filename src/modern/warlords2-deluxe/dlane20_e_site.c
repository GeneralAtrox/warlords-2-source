#include "dlane20_e.h"

#include <stddef.h>

/* Searching the site under the selected army (Deluxe 2.2.4, a979:0000). The live game has the computer's own
   dispatcher (computer_hero_orders.c visit_hero_site, static) over the live site routines; this is the original's,
   which also serves a human side (the temple and sage dialogs) and a group without a hero. */

enum { ROW = 0xe0, CLASSES = 0x710, SITES = 0x811, SITE_SIZE = 31, SITE_KIND = 0x18 };
enum { CLASS_SITE = 11, CLASS_PLAIN = 7, KIND_TEMPLE = 1, KIND_SAGE = 3, SEARCHED = 0x40 };
enum { SAGE_POINTS = 3, NEWS_SITE = 6, NEWS_SAGE = 0x65 };

/* 2.2.4 a979:0000: the selected army (moves left) searches the site of its square. */
void w2d_searchSelectedArmySite(const uint8_t *selected, const uint8_t *hero, const uint8_t *state,
                                const uint8_t *map, uint8_t *spot)
{
    if (l20e_null(selected))
        return;
    const uint8_t *army = map + (uint16_t)l20e_rd16(selected, 0);
    if ((int8_t)army[7] <= 0)
        return;
    int16_t x = l20e_rd16(army, 0), y = l20e_rd16(army, 2);
    l20e_wr16(spot, 2, x);
    l20e_wr16(spot, 0, y);
    uint16_t tile = (uint16_t)(y * ROW + x * 2);
    int16_t terrain_class = (int8_t)state[CLASSES + map[tile]];
    int16_t site = 0;
    const uint8_t *record = NULL;
    if (terrain_class == CLASS_SITE) {
        site = W2D_CALL(w2d_l20_e_getRuinAt)(x, y);
        if (site < 0)
            terrain_class = CLASS_PLAIN;
        else
            record = state + (uint16_t)(site * SITE_SIZE + SITES);
    }
    if (l20e_null(hero)) {
        if (terrain_class == CLASS_SITE && record[SITE_KIND] == KIND_TEMPLE)
            W2D_CALL(w2d_l20_e_bless)(site);
        return;
    }
    if (terrain_class != CLASS_SITE || (map[(uint16_t)(tile + 1)] & SEARCHED))
        return;
    const uint8_t *leader = map + (uint16_t)l20e_rd16(hero, 0);
    if (record[SITE_KIND] == KIND_SAGE) {
        W2D_CALL(w2d_l20_e_heroStat)(leader, SAGE_POINTS);
        W2D_CALL(w2d_l20_e_addEvent)(l20e_rd16(state, L20E_SIDE_TO_MOVE), NEWS_SITE, NEWS_SAGE, site,
                                     l20e_hero_name(leader));
        if (!W2D_CALL(w2d_l20_e_computerActing)())
            W2D_CALL(w2d_l20_e_sageWelcome)(site);
        else
            W2D_CALL(w2d_l20_e_consultSage)(site);
        W2D_CALL(w2d_l20_e_markSearched)(x, y);
    } else if (record[SITE_KIND] == KIND_TEMPLE) {
        if (!W2D_CALL(w2d_l20_e_computerActing)())
            W2D_CALL(w2d_l20_e_templeDialog)();
        else
            W2D_CALL(w2d_l20_e_bless)(site);
    } else {
        W2D_CALL(w2d_l20_e_searchRuin)(L20E_GAME_FAR((uint16_t)(site * SITE_SIZE + SITES)), x, y);
    }
}
