#include "saved_turn_internal.h"
#include "computer_assault.h"
#include "first_turn.h"
#include "deluxe.h"
#include <string.h>

static void finish_local_diplomacy(W2DSavedCitySession *s, int side)
{
    W2DSavedPlayer *p = s->player;
    for (int i = 0; i < 8; ++i) {
        if (i == side || !w2d_savedWord(p->state + 0x137 + 2*i)) continue;
        uint8_t *out = p->orders.relations + 8*side + i;
        uint8_t *back = p->orders.relations + 8*i + side;
        int current = *out & 3, previous = *out >> 6;
        if (current == previous) continue;
        int penalty = 0;
        if (current == 2 && previous == 0) penalty = 10 + w2d_xDice(&p->seed,1,10,0);
        else if ((current == 1 && previous == 0) || (current == 2 && previous == 1))
            penalty = 1 + w2d_xDice(&p->seed,1,2,0);
        if (penalty) {
            uint8_t *record = p->state + 0x10e3 + 2*side;
            put_word(record,(uint16_t)w2d_savedWord(record) + (unsigned)penalty);
            s->world.penalties[side] = w2d_savedWord(record);
        }
        *out = (*out & 63) | (uint8_t)(current << 6);
        if ((*back >> 6) < current) *back = (*back & 63) | (uint8_t)(current << 6);
    }
}

static void retire_defeated_side(W2DSavedCitySession *s, int side)
{
    W2DSavedPlayer *p=s->player;
    int removed=0;
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *army=s->map.armies+i;
        if (army->owner!=side) continue;
        if (army->type==28) w2d_dropHeroItems(s,i);
        w2d_clearArmyRecord(army);
        removed=1;
    }
    if (removed) w2d_rebuildOccupancy(&s->production);
    w2d_recordSideNews(p->state,(int16_t)side,4,(int16_t)side,0,NULL);
    s->game.gold[side]=0;
    put_word(p->state+0x137+2*side,0);
    put_word(p->state+0x185+20*side,0);
    for (int i=0; i<8; ++i) {
        uint8_t *outgoing=p->orders.relations+8*side+i;
        uint8_t *incoming=p->orders.relations+8*i+side;
        *outgoing=(*outgoing&0xf0)|5;
        *incoming=(*incoming&0xf0)|5;
    }
}

static int end_local_turn(W2DSavedCitySession *s, int allow_computer)
{
    W2DSavedPlayer *p = s->player;
    if (!p || !p->ready || !p->visibility) return 0;
    int computer_finished = allow_computer && s->levels[s->world.side]==1 &&
                            p->turn_dialog==W2D_COMPUTER_POST_PRODUCTION;
    if (p->turn_dialog && !computer_finished) return 0;
    uint8_t *g = p->state;
    int side = s->world.side, next = -1, cursor = w2d_savedWord(g + 0x173);
    int wrap = w2d_savedWord(g + 0x118), new_round = 0, players = 0, computers = 0;
    if (cursor < 0 || cursor > 8 || (cursor == 8 && !wrap) || w2d_savedWord(g + 0x15b) ||
        w2d_savedWord(g + 0x2ee1) || w2d_savedWord(g + 0x124) || w2d_savedWord(g + 0x11e))
        return 0;
    int16_t counts[8];
    unsigned defeated=0;
    w2d_countCitiesBySide(s->game.cities,s->game.city_count,counts);
    for (int i = 0; i < 8; ++i) {
        if (!w2d_savedWord(g + 0x137 + 2 * i)) continue;
        if (!counts[i]) {
            if (!computer_finished || i==side) return 0;
            for (int j=0; j<s->map.army_count; ++j) {
                const W2DArmy *hero=s->map.armies+j;
                if (hero->owner==i && hero->type==28 &&
                    (hero->position.x<0 || hero->position.x>=112 || hero->position.y<0 ||
                     hero->position.y>=156 || hero->bytes8to11[2]>=40)) return 0;
            }
            defeated|=1u<<i;
        } else {
            ++players;
            computers += s->levels[i] != 0;
        }
    }
    int sole_computer=players==1 && computers==1 && computer_finished;
    if (players<2 && !sole_computer)
        return 0;
    for (int n = 0; n < 8; ++n) {
        if (wrap) {
            if (w2d_savedWord(g + 0x122) || s->turn >= 32767)
                return 0;
            new_round = 1;
            cursor = 0;
            wrap = 0;
        }
        next = new_round ? cursor : w2d_savedWord(g + 0x163 + 2 * cursor);
        if (next < 0 || next >= 8)
            return 0;
        wrap = ++cursor == 8;
        if (!(defeated&(1u<<next)) && w2d_savedWord(g + 0x137 + 2 * next))
            break;
        next = -1;
    }
    if (next < 0 || !counts[next]) return 0;
    int transfer_control=new_round && sole_computer && s->levels[next]==1;
    int next_computer=s->levels[next] && !transfer_control;
    if ((new_round && computers && !allow_computer) || (computer_finished && next_computer) ||
        (next_computer && (!allow_computer || s->levels[next] != 1)))
        return 0;
    if (new_round && w2d_savedWord(g + 0x11a) > 1) {
        for (int i = 0; i < s->game.city_count; ++i) {
            uint8_t *city = s->game.cities[i].bytes;
            if (city[21] == 15 && city[48])
                return 0;
        }
    }
    for (int i = 0; i < 8; ++i) {
        unsigned r = p->orders.relations[next * 8 + i];
        if (i != next && (r & 3) != ((r & 12) >> 2))
            return 0;
    }
    for (int i = 0; i < s->map.ruin_count; ++i) {
        W2DPoint at = p->ruins[i].position;
        if (at.x < 0 || at.x >= 112 || at.y < 0 || at.y >= 156)
            return 0;
    }
    if (next_computer) {
        int due = 0;
        for (int i = 0; i < s->game.city_count; ++i) {
            const uint8_t *city = s->game.cities[i].bytes;
            if (city[21] != next) continue;
            if (w2d_savedWord(city + 49)) {
                int destination=w2d_getCityAt(s->game.movement_cities,s->game.city_count,
                    w2d_savedWord(city+51),w2d_savedWord(city+53));
                if (destination < 0) {
                    if (!s->production.items || !s->production.roads) return 0;
                } else if (s->game.cities[destination].bytes[21]!=next) return 0;
            }
            if (s->turn == 1 && (int8_t)city[45] > 0)
                return 0;
            if (city[45] == 1) ++due;
        }
        if (due) {
            for (int i = 0; i < s->production.capacity && due; ++i)
                if (s->map.armies[i].owner == -1) --due;
            if (due) return 0;
        }
        for (int i = 0; i < s->map.army_count; ++i) {
            const W2DArmy *army=s->map.armies+i;
            if (army->owner!=next) continue;
            if (army->position.x<0 && !w2d_isArmyInTransit(army)) return 0;
            if (army->position.x==-2 && (!s->production.items || !s->production.roads)) return 0;
            if (s->turn==1 && army->type==28) return 0;
        }
    }
    finish_local_diplomacy(s,side);
    for (int i=0; i<8; ++i)
        if (defeated&(1u<<i)) retire_defeated_side(s,i);
    if (new_round) {
        ++s->turn;
        put_word(g + 0x135, s->turn);
        for (int i = 0; i < 8; ++i) {
            put_word(g + 0x163 + 2 * i, i);
            if (!w2d_savedWord(g + 0x137 + 2 * i) && !s->levels[i]) {
                s->levels[i] = 1;
                put_word(g + 0xd0 + 2 * i, 1);
            }
        }
        if (transfer_control) {
            put_word(g+0x15b,1);
            s->levels[next]=0;
            put_word(g+0xd0+2*next,0);
            w2d_recordSideNews(g,(int16_t)next,7,(int16_t)next,0,NULL);
        }
    }
    /* The visible-map computer close skips the outgoing human visibility update. */
    if (computer_finished) w2d_restoreAssaultRally(s);
    else {
        for (unsigned i = 0; i < 17472u; ++i)
            if (p->roads[i] & 32)
                p->visibility[i] |= (uint8_t)(1u << side);
    }
    s->map.selected = NULL;
    memset(s->map.group, 0, sizeof(s->map.group));
    s->world.panel.city = -1;
    s->world.side = (int16_t)next;
    put_word(g + 0x110, next);
    put_word(g + 0x118, wrap);
    put_word(g + 0x173, cursor);
    s->production.strength_bonus = w2d_savedWord(g + 0xf0 + 2 * next);
    if (s->levels[next]) {
        w2d_prepareSideMap(s,next);
        put_word(g+0x159,w2d_savedWord(g+0x147+2*next));
        p->turn_dialog = W2D_COMPUTER_OPENING;
    } else w2d_prepareHumanTurn(s);
    return 1;
}

int w2d_endSavedTurn(W2DSavedCitySession *s)
{
    return end_local_turn(s,0);
}

int w2d_endScenarioTurn(W2DSavedCitySession *s)
{
    return end_local_turn(s,1);
}
