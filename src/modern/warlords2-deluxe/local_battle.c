#include "tutorial.h"
#include <stdlib.h>
#include <string.h>

static void write_word(uint8_t *data, int16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)((uint16_t)value >> 8);
}

static void sync_treasuries(W2DSavedCitySession *s)
{
    for (int side = 0; side < 8; ++side)
        write_word(s->player->state + 0x185 + 20*side,s->game.gold[side]);
}

int16_t w2d_attackSelectedSquare(W2DSavedCitySession *s, int16_t x, int16_t y)
{
    W2DSavedPlayer *p = s->player;
    W2DArmy *army = s->map.selected;
    if (!p || !p->ready || p->turn_dialog || s->world.active || !army ||
        x < 0 || x >= 112 || y < 0 || y >= 156 ||
        abs(army->position.x - x) > 1 || abs(army->position.y - y) > 1) return -1;
    unsigned cell = 112u * y + x;
    int terrain = s->map.finder->table.tile_classes[s->map.tiles[2u*cell]];
    int other = s->map.tiles[2u*cell+1] & 15, side = s->world.side;
    if ((other > 7 && other != 15) || other == side || terrain < 0 || terrain >= 12) return -1;
    int road = p->roads[cell] & 31, terrain_cost = s->map.finder->table.class_costs[terrain];
    if (!road && (terrain_cost == 7 || (p->orders.status != 2 && terrain_cost < 1))) return -1;
    int result = terrain == 10 ? 5 : 3;
    int city = w2d_getCityAt(s->game.movement_cities,s->game.city_count,x,y);
    if (result == 5 && city < 0) return -1;
    int relation = other < 8 ? p->orders.relations[8*side+other] & 3 : 2;
    if (w2d_savedWord(p->state+0x11c) && other != 15 && (!relation || (relation == 1 && city > 0))) return -1;
    if (w2d_savedWord(p->state+0x11e) && w2d_savedWord(p->state+0x1103+12*side)) return -1;

    W2DPoint target;
    target.x = x;
    target.y = y;
    if (w2d_resolveLocalBattle(&p->orders,(int16_t)result,NULL,NULL,&s->game,p->state,p->plans,target,1) < 0) return -1;
    if (w2d_moveSavedArmy(s,x,y) != result) return -1;
    W2DBattle *b = &p->last_battle;
    memset(b,0,sizeof(*b));
    b->seed = p->seed;
    b->tutorial = w2d_savedWord(p->state + 0x12e);
    b->large_dice = w2d_savedWord(p->state + 0x126);
    s->game.bonus_cap = w2d_savedWord(p->state + 0x112);
    s->game.game_turn = s->turn;
    for (int i = 0; i < 6; ++i) s->game.camera[i] = w2d_savedWord(p->state + 0x175 + 2*i);
    W2DFieldRoster roster;
    memset(&roster,0,sizeof(roster));
    int16_t won = w2d_resolveLocalBattle(&p->orders,(int16_t)result,b,&roster,&s->game,p->state,p->plans,target,0);
    if (won < 0) return -1;
    p->seed = b->seed;
    for (int i = 0; i < 6; ++i) write_word(p->state + 0x175 + 2*i,s->game.camera[i]);
    sync_treasuries(s);
    if (won && s->map.selected) {
        int16_t winner = (int16_t)(s->map.selected - s->map.armies);
        w2d_selectSavedArmy(s, winner);
    }
    if (won && result == 5) {
        s->world.razing_allowed = w2d_savedWord(p->state + 0x114);
        s->world.raze_visible = 1;
        w2d_beginConquest(&s->world,(int16_t)side,(int16_t)other,(int16_t)city);
        /* The original selects one STRING.TEX entry from each of groups 67 and 68. */
        w2d_rand(&p->seed);
        w2d_rand(&p->seed);
        if (b->tutorial && !p->tutorial_city_victory_seen) {
            p->tutorial_city_victory_seen = 1;
            w2d_tutorialPage(s,W2D_TUTORIAL_CITY_VICTORY,0);
        }
    }
    return won;
}

int w2d_finishLocalConquest(W2DSavedCitySession *s, W2DConquestChoice choice)
{
    W2DVictory *v = &s->world;
    if (!v->active || choice < W2D_OCCUPY || choice > W2D_RAZE) return 0;
    if (!(w2d_victoryLegal(v) & (1u << (choice-1)))) return 0;
    unsigned offset = 0x10e3 + 2u*v->side;
    v->penalties[v->side] = w2d_savedWord(s->player->state + offset);
    w2d_victoryEvent(v,9,choice);
    write_word(s->player->state + offset,v->penalties[v->side]);
    sync_treasuries(s);
    if (choice == W2D_OCCUPY) w2d_tutorialProduction(s);
    return 1;
}
