#include "saved_player.h"
#include "computer_assault.h"
#include "first_turn.h"
#include "deluxe.h"
#include <string.h>

static void put_word(uint8_t *p, int val)
{
    p[0] = (uint8_t)val;
    p[1] = (uint8_t)((uint16_t)val >> 8);
}

void w2d_countCitiesBySide(const W2DCityRecord *cities, int16_t count, int16_t totals[8])
{
    memset(totals,0,8*sizeof(*totals));
    for (int i = 0; i < count; ++i) {
        unsigned owner = cities[i].bytes[21];
        if (owner < 8) ++totals[owner];
    }
}

static void prepare_capital(W2DSavedCitySession *s, int side)
{
    uint8_t *position = s->player->state + 0x189 + 20 * side;
    int x = w2d_savedWord(position + 10), y = w2d_savedWord(position + 12);
    int cap = w2d_getCityAt(s->game.movement_cities, s->game.city_count, x, y);
    int valid = 0;
    if (cap >= 0 && s->game.movement_cities[cap].owner == side) {
        W2DPoint at = s->game.movement_cities[cap].position;
        valid = s->map.finder->table.tile_classes[s->map.tiles[2u * (112u * at.y + at.x)]] == 10;
    }
    if (!valid) {
        int nearest = 1000;
        int from_x = w2d_savedWord(position), from_y = w2d_savedWord(position + 2);
        for (int i = 0; i < s->game.city_count; ++i) {
            W2DCity *c = &s->game.movement_cities[i];
            if (c->owner != side)
                continue;
            int dist = w2d_lordsDistance(from_x, from_y, c->position.x, c->position.y);
            if (dist < nearest) {
                nearest = dist;
                x = c->position.x;
                y = c->position.y;
            }
        }
    }
    put_word(position, x);
    put_word(position + 2, y);
}

static void prepare_side_map(W2DSavedCitySession *s, int side)
{
    W2DSavedPlayer *p = s->player;
    for (int i = 0; i < s->map.ruin_count; ++i) {
        const uint8_t *ruin = p->state + 0x811 + 31 * i;
        W2DPoint at = p->ruins[i].position;
        s->map.tiles[2u * (112u * at.y + at.x)] = ruin[24] == 1              ? 11
                                                  : w2d_savedWord(ruin + 27) ? 10
                                                                             : 12;
    }
    w2d_rebuildOccupancy(&s->production);
    p->finder.world.side = (int16_t)side;
    w2d_setTerrain(&p->finder, (int16_t)side, 1);
    uint8_t *r = p->orders.relations;
    int rising = 0, falling = 0;
    for (int i = 0; i < 8; ++i) {
        int rel = r[8 * i + side];
        if (i == side)
            continue;
        if ((rel & 3) > ((rel & 12) >> 2))
            rising = 1;
        if ((rel & 3) < ((rel & 12) >> 2))
            falling = 1;
    }
    r[9 * side] =
        (r[9 * side] & 0xcf) | ((rising || falling) ? 0x10 : 0) | ((rising && !falling) ? 0x20 : 0);
    for (int i = 0; i < s->map.army_count; ++i) {
        W2DArmy *a = &s->map.armies[i];
        if (a->owner == side && a->flags &&
            w2d_getCityAt(s->game.movement_cities, s->game.city_count, a->position.x, a->position.y) >= 0)
            a->flags &= 0xefff;
    }
    prepare_capital(s, side);
}

static void refresh_side_armies(W2DSavedCitySession *s, int side)
{
    uint8_t group_size[256] = {0};
    for (int i = 0; i < s->map.army_count; ++i) {
        W2DArmy *a = &s->map.armies[i];
        if (a->owner == side && a->position.x >= 0)
            ++group_size[a->bytes14to17[3]];
    }
    for (int i = 0; i < s->map.army_count; ++i) {
        W2DArmy *a = &s->map.armies[i];
        if (a->owner != side || a->position.x < 0)
            continue;
        unsigned id = a->bytes14to17[3];
        if (id >= 2 && id < 255 && group_size[id] == 1)
            a->bytes14to17[3] = 0;
        int carry = a->movement < 3 ? a->movement : 2;
        a->movement = (int8_t)((a->flags & 0x1000 ? 20 : a->byte6) + carry);
        if (a->order.x == a->position.x && a->order.y == a->position.y)
            a->order.x = a->order.y = -1;
    }
    for (int i = s->map.army_count - 1; i >= 0; --i) {
        W2DArmy *hero = &s->map.armies[i];
        if (hero->owner != side || hero->type != 28)
            continue;
        int bonus = 0;
        for (int j = 0; j < 22; ++j) {
            const uint8_t *item = s->player->state + 0xce9 + 29 * j;
            if (item[22] == 3 && w2d_savedWord(item + 23) == i && item[20] == 6)
                bonus = 1;
        }
        if (!bonus)
            continue;
        for (int j = s->map.army_count - 1, n = 0; j >= 0 && n < 8; --j) {
            W2DArmy *a = &s->map.armies[j];
            if (a->position.x == hero->position.x && a->position.y == hero->position.y) {
                int v = a->movement + (int8_t)a->byte6;
                a->movement = (int8_t)(v < 99 ? v : 99);
                ++n;
            }
        }
    }
    for (int i = 0; i < s->map.army_count; ++i) {
        W2DArmy *a = &s->map.armies[i];
        if (a->owner != side)
            continue;
        if (a->movement < 0 || a->movement > 99)
            a->movement = 99;
        if (a->position.x >= 0 && !(a->flags & 1) && (int8_t)a->byte6 <= a->movement) {
            unsigned tile = 112u * a->position.y + a->position.x;
            int kind = s->map.finder->table.tile_classes[s->map.tiles[2u * tile]];
            if (kind == 7 || kind == 4 || kind == 5 || kind == 1 || kind == 8 || kind == 9 ||
                (s->player->roads[tile] & 31))
                s->map.tiles[2u * tile + 1] |= 0x20;
        }
        a->flags &= 0xfdbf;
    }
}

static void apply_treasury(W2DSavedCitySession *s, int side)
{
    int16_t income = 0, upkeep = 0, cities = 0, bonus = 0;
    for (int i = 0; i < s->game.city_count; ++i) {
        const uint8_t *c = s->game.cities[i].bytes;
        if (c[21] == side) {
            income += w2d_savedWord(c + 42);
            ++cities;
        }
    }
    for (int i = 0; i < s->map.army_count; ++i) {
        W2DArmy *a = &s->map.armies[i];
        if (a->owner != side)
            continue;
        if (a->position.x >= 0 && a->position.y >= 0) {
            int v = (int8_t)a->bytes8to11[3];
            upkeep += (a->flags & 0x1000) && v < 5 ? 4 : v;
        }
        if (a->type == 28) {
            for (int j = 0; j < 22; ++j) {
                const uint8_t *item = s->player->state + 0xce9 + 29 * j;
                if (item[22] == 3 && w2d_savedWord(item + 23) == i && item[20] == 7)
                    bonus += (int8_t)item[21];
            }
        }
    }
    s->player->income_exceeds_upkeep=(int16_t)(income + (int32_t)cities * bonus)>upkeep;
    s->player->income_balance=(int16_t)(income + (int32_t)cities * bonus - upkeep);
    int32_t total = (int32_t)s->game.gold[side] + s->player->income_balance;
    s->game.gold[side] = (int16_t)(total < 0 ? 0 : total > 30000 ? 30000 : total);
    put_word(s->player->state + 0x185 + 20 * side, s->game.gold[side]);
}

static void prepare_human_turn(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p = s->player;
    int side = s->world.side;
    prepare_side_map(s, side);
    for (unsigned i = 0; i < 17472u; ++i)
        p->roads[i] = (p->roads[i] & 0xdf) | ((p->visibility[i] & (1u << side)) ? 32 : 0);
    put_word(p->state + 0x159, 1);
    refresh_side_armies(s, side);
    apply_treasury(s, side);
    p->turn_dialog = 1;
}

int w2d_enterFirstSide(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p = s->player;
    if (!p || !p->ready || !p->visibility || p->turn_dialog || s->turn != 1 || s->levels[s->world.side] ||
        w2d_savedWord(p->state + 0x124) ||
        w2d_savedWord(p->state + 0x15b) || w2d_savedWord(p->state + 0x2ee1))
        return 0;
    prepare_human_turn(s);
    return 1;
}

static void finish_local_diplomacy(W2DSavedCitySession *s, int side)
{
    W2DSavedPlayer *p = s->player;
    for (int i = 0; i < 8; ++i) {
        if (i == side || !w2d_savedWord(p->state + 0x137 + 2*i)) continue;
        uint8_t *out = p->orders.relations + 8*side + i;
        uint8_t *back = p->orders.relations + 8*i + side;
        unsigned current = *out & 3, previous = *out >> 6;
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
    w2d_recordSideNews(p->state,side,4,(int16_t)side,0,NULL);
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
        prepare_side_map(s,next);
        put_word(g+0x159,w2d_savedWord(g+0x147+2*next));
        p->turn_dialog = W2D_COMPUTER_OPENING;
    } else prepare_human_turn(s);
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

static void promote_hero(W2DSavedCitySession *s, W2DArmy *hero, int slot)
{
    W2DSavedPlayer *p=s->player;
    uint8_t *g=p->state;
    ++g[0x5e3+slot];
    if (s->production.send) s->production.send(s->production.context,0x1c,(int16_t)slot);
    int strength=(int8_t)hero->bytes8to11[0]+1;
    hero->bytes8to11[0]=(uint8_t)(strength>9 ? 9 : strength);
    hero->byte6+=2;
    if (s->production.send)
        s->production.send(s->production.context,0x13,(int16_t)(hero-s->map.armies));
    w2d_recordSideNews(g,s->world.side,11,0,0,(const char *)g+0x223+20*slot);
}

static int check_hero_promotions(W2DSavedCitySession *s, int promote)
{
    static const uint8_t required_experience[]={15,30,60,64};
    int side=s->world.side;
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *hero=s->map.armies+i;
        if (hero->type!=28 || hero->owner!=side) continue;
        int slot=(int8_t)hero->bytes8to11[2];
        if (slot<0 || slot>39) return 0;
        unsigned skill=s->player->state[0x5e3+slot];
        if ((skill>>2)<required_experience[skill&3]) continue;
        if (!promote) return 0;
        promote_hero(s,hero,slot);
    }
    return 1;
}

int w2d_beginComputerOpening(W2DSavedCitySession *s, const char *install)
{
    W2DSavedPlayer *p = s->player;
    if (!install || !p || p->turn_dialog != W2D_COMPUTER_OPENING) return 0;
    if (s->turn == 1) {
        if (!w2d_recruitComputerOpeningHero(s,install)) return 0;
    } else {
        if (w2d_savedWord(p->state+0x15d) || !w2d_recruitLaterComputerHero(s,install) ||
            !check_hero_promotions(s,1)) return 0;
    }
    int side = s->world.side;
    apply_treasury(s,side);
    if (s->turn > 1) {
        w2d_advanceComputerProductionTimers(&s->production);
        put_word(p->state + 0x181,s->map.army_count);
    }
    refresh_side_armies(s,side);
    const uint8_t *home=p->state+0x189+20*side;
    p->standing_cursor.x=w2d_savedWord(home);
    p->standing_cursor.y=w2d_savedWord(home+2);
    p->turn_dialog = W2D_COMPUTER_PLANNING;
    return 1;
}

int w2d_beginInstalledSavedTurn(W2DSavedCitySession *s, const char *install)
{
    W2DSavedPlayer *p = s->player;
    if (!p || p->turn_dialog!=1 || s->turn<=1)
        return 0;
    if (w2d_savedWord(p->state+0x15b)) {
        if (w2d_runLocalCityProduction(&s->production,s->turn)<0) return 0;
        p->hero_offer_price=0;
        put_word(p->state+0x157,1);
        put_word(p->state+0x15d,1);
        put_word(p->state+0x15f,1);
        put_word(p->state+0x124,0);
        p->turn_dialog=0;
        return 1;
    }
    if (w2d_savedWord(p->state+0x15d)) return 0;
    uint32_t seed = p->seed;
    if (!check_hero_promotions(s,0)) return 0;
    int cities;
    int price=w2d_laterHeroOfferPrice(s,&seed,&cities);
    if (price)
        return install && w2d_prepareInstalledLaterHeroOffer(s,install,price,cities,seed) ? 2 : 0;
    if (w2d_runLocalCityProduction(&s->production, s->turn) < 0)
        return 0;
    p->seed = seed;
    p->turn_dialog = 0;
    return 1;
}

int w2d_beginSavedTurn(W2DSavedCitySession *s)
{
    return w2d_beginInstalledSavedTurn(s,NULL);
}
