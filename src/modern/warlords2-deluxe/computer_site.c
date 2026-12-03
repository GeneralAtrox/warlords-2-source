#include "computer_site.h"
#include "deluxe.h"
#include "first_turn.h"
#include "saved_player.h"
#include <string.h>

static int army_count_at(const W2DArmyMap *map, W2DPoint at)
{
    int n = 0;
    for (int i = map->army_count; i-- > 0;) {
        const W2DArmy *a = map->armies + i;
        if (a->position.x == at.x && a->position.y == at.y) ++n;
    }
    return n;
}

int w2d_checkAlliedSite(W2DSavedCitySession *s, int16_t hero_id, int16_t site, uint32_t *seed)
{
    W2DSavedPlayer *p = s->player;
    W2DArmy *hero = s->map.armies + hero_id;
    const uint8_t *ruin = p->state + 0x811 + 31*site;
    W2DPoint at = hero->position;
    if (ruin[24] != 5 || ruin[26] >= 29 || hero->movement <= 0 ||
        hero->bytes8to11[2] >= 40 || !w2d_isComputerHeroSiteEligible(s,site,hero_id))
        return 0;
    if (!memchr(p->state+0x223+20*hero->bytes8to11[2],0,16)) return 0;
    *seed = p->seed;
    int allies = w2d_xDice(seed,1,2,0) + (w2d_savedWord(ruin+27) ? 2 : 0);
    int free_slots = 0;
    for (int i = 0; i < s->production.capacity && free_slots < allies; ++i)
        free_slots += s->map.armies[i].owner == -1;
    /* A blocked or full square invokes the original's random adjacent-square search. */
    if (free_slots < allies || army_count_at(&s->map,at) + allies > 8) return 0;
    unsigned tile = 2u * (112u * at.y + at.x) + 1;
    int terrain = p->finder.table.tile_classes[s->map.tiles[tile-1]];
    if (p->finder.table.class_costs[terrain] == 7 || (s->map.tiles[tile] & 15) != s->world.side)
        return 0;
    return allies;
}

void w2d_searchAlliedSite(W2DSavedCitySession *s, int16_t hero_id, int16_t site, int allies, uint32_t seed)
{
    W2DSavedPlayer *p=s->player;
    W2DArmy *hero=s->map.armies+hero_id;
    W2DPoint at=hero->position;
    const uint8_t *ruin=p->state+0x811+31*site;
    unsigned tile=2u*(112u*at.y+at.x)+1;
    p->seed = seed;
    memset(s->map.group,0,sizeof(s->map.group));
    s->map.group[0] = s->map.selected = hero;
    hero->bytes14to17[0] &= 0xf0;
    hero->bytes14to17[1] = (hero->bytes14to17[1] & 1) | (uint8_t)(site << 1);
    hero->bytes14to17[3] = 0;
    hero->flags &= 0xff5f;
    hero->order = at;
    w2d_prepareGroupMovement(s,1);
    w2d_awardHeroExperience(p->state,hero,3);
    s->map.tiles[tile] |= 0x40;
    for (int i = 0; i < allies; ++i) {
        int16_t id = 0;
        while (s->map.armies[id].owner != -1) ++id;
        W2DArmy *army = s->map.armies + id;
        w2d_prepareNewArmy(&s->production,army,&id);
        army->position = at;
        army->type = (int8_t)ruin[26];
        army->byte6 = p->unit_movement[ruin[26]];
        army->movement = (int8_t)army->byte6;
        army->bytes8to11[0] = p->unit_strength[ruin[26]];
        memset(army->bytes8to11 + 1,0,3);
        w2d_installNewArmy(&s->production,id,army);
    }
    p->state[0x181] = (uint8_t)s->map.army_count;
    p->state[0x182] = (uint8_t)(s->map.army_count >> 8);
    const char *name = (const char *)p->state + 0x223 + 20*hero->bytes8to11[2];
    w2d_recordSideNews(p->state,s->world.side,6,100,site,name);
}

int w2d_searchGoldSite(W2DSavedCitySession *s, int16_t hero_id, int16_t site)
{
    W2DSavedPlayer *p=s->player;
    W2DArmy *hero=s->map.armies+hero_id;
    uint8_t *ruin=p->state+0x811+31*site;
    W2DPoint at=hero->position;
    unsigned tile=2u*(112u*at.y+at.x)+1;
    int name_id=(int8_t)hero->bytes8to11[2];
    int guardian=(int8_t)ruin[26];
    if (ruin[24]!=4 || (s->map.tiles[tile]&64) || hero->movement<=0 ||
        guardian<0 || guardian>=10 || name_id<0 || name_id>=40) return 0;

    uint32_t seed=p->seed;
    if (guardian) {
        int strength=(int8_t)hero->bytes8to11[0]+w2d_heroItemStrength(p->state,hero_id);
        int chance=90+3*army_count_at(&s->map,at)+
            5*(strength-w2d_savedWord(p->state+0x1007+2*guardian));
        if (w2d_xDice(&seed,1,100,0)>chance) return 0;
        ruin[26]=0;
    }
    int grade=w2d_savedWord(ruin+27) ? 1000 : 500;
    int amount=w2d_xDice(&seed,3,grade,grade);
    p->seed=seed;
    int side=s->world.side;
    int32_t gold=(int32_t)s->game.gold[side]+amount;
    s->game.gold[side]=(int16_t)(gold>30000 ? 30000 : gold);
    uint8_t *treasury=p->state+0x185+20*side;
    treasury[0]=(uint8_t)s->game.gold[side];
    treasury[1]=(uint8_t)((uint16_t)s->game.gold[side]>>8);
    s->map.tiles[tile]|=64;
    w2d_awardHeroExperience(p->state,hero,3);
    const char *name=(const char *)p->state+0x223+20*name_id;
    w2d_recordSideNews(p->state,side,6,102,site,name);
    return 1;
}

static int field_group_number(const W2DSavedCitySession *s, int first_group)
{
    uint8_t taken[256] = {0};
    for (int i = 0; i < s->map.army_count; ++i) {
        const W2DArmy *army = s->map.armies + i;
        if (army->owner == s->world.side && army->position.x >= 0)
            taken[army->bytes14to17[3]] = 1;
    }
    for (int i = first_group; i < 255; ++i)
        if (!taken[i]) return i;
    return 0;
}

int w2d_assignHeroSiteMission(W2DSavedCitySession *s, W2DArmy *hero, int site, int in_city, int first_group)
{
    W2DArmyMap *map = &s->map;
    int n = 0;
    memset(map->group,0,sizeof(map->group));
    if (in_city) {
        map->group[n++] = hero;
    } else {
        unsigned task = hero->bytes14to17[0] & 0x7f;
        for (int i = map->army_count; i-- > 0 && n < 8;) {
            W2DArmy *a = map->armies + i;
            if (a->position.x == hero->position.x && a->position.y == hero->position.y &&
                a->owner == s->world.side && (a->bytes14to17[0] & 0x7f) == task)
                map->group[n++] = a;
        }
    }
    const int8_t *priority = s->player->orders.army_priorities + 29*s->world.side;
    int group = n > 1 ? field_group_number(s,first_group) : 0;
    int best = -1;
    map->selected = NULL;
    for (int i = 0; i < n; ++i) {
        W2DArmy *a = map->group[i];
        if (priority[a->type] > best) {
            best = priority[a->type];
            map->selected = a;
        }
        a->bytes14to17[0] = (a->bytes14to17[0] & 0xf0) | 3;
        a->bytes14to17[1] = (a->bytes14to17[1] & 1) | (uint8_t)(site << 1);
        a->bytes14to17[3] = (uint8_t)group;
        a->order = map->ruins[site].position;
        a->flags &= 0xff5f;
    }
    w2d_prepareGroupMovement(s,n);
    return n;
}
