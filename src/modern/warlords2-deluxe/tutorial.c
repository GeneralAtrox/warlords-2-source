#include "tutorial.h"

void w2d_tutorialPage(W2DSavedCitySession *s, int page, uint8_t seen_bit)
{
    W2DSavedPlayer *p = s->player;
    if (!p || !w2d_savedWord(p->state + 0x12e) || (p->state[0x134] & seen_bit))
        return;
    p->state[0x134] |= seen_bit;
    if (p->tutorial_page) p->tutorial_page(p->tutorial_context,page);
}

void w2d_tutorialArmyPosition(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p = s->player;
    W2DArmy *army = s->map.selected;
    if (!army || !w2d_savedWord(p->state + 0x12e)) return;
    if (army->position.x < 0 || army->position.x >= 112 || army->position.y < 0 || army->position.y >= 156) return;
    if (!(p->state[0x134] & 16)) {
        for (int16_t y = -1; y <= 1; ++y) {
            for (int16_t x = -1; x <= 1; ++x) {
                if (!x && !y) continue;
                int city = w2d_getCityAt(s->game.movement_cities,s->game.city_count,
                                         army->position.x + x,army->position.y + y);
                if (city >= 0 && s->game.cities[city].bytes[21] != s->world.side)
                    w2d_tutorialPage(s,W2D_TUTORIAL_FIGHT,16);
            }
        }
    }
    unsigned cell = (unsigned)army->position.y * 112u + (unsigned)army->position.x;
    if (army->type == 28 && p->state[0x710 + s->map.tiles[2u*cell]] == 11)
        w2d_tutorialPage(s,W2D_TUTORIAL_SEARCH,128);
}

void w2d_tutorialProduction(W2DSavedCitySession *s)
{
    w2d_tutorialPage(s,W2D_TUTORIAL_PRODUCTION,2);
    if (s->player && w2d_savedWord(s->player->state + 0x12e)) {
        int owned = 0;
        for (int i = 0; i < s->game.city_count; ++i)
            owned += s->game.cities[i].bytes[21] == s->world.side;
        if (owned > 1) w2d_tutorialPage(s,W2D_TUTORIAL_MORE_PRODUCTION,32);
    }
}
