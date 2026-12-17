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

void w2d_rewardAlliedSite(W2DSavedCitySession *s, int16_t hero_id, int16_t site, int allies, uint32_t seed)
{
    W2DSavedPlayer *p=s->player;
    W2DArmy *hero=s->map.armies+hero_id;
    W2DPoint at=hero->position;
    const uint8_t *ruin=p->state+0x811+31*site;
    unsigned tile=2u*(112u*at.y+at.x)+1;
    p->seed=seed;
    w2d_awardHeroExperience(p->state,hero,3);
    s->map.tiles[tile]|=0x40;
    for (int i=0; i<allies; ++i)
        w2d_installAllyArmy(&s->production,at,ruin[26],p->unit_strength[ruin[26]],p->unit_movement[ruin[26]]);
    p->state[0x181]=(uint8_t)s->map.army_count;
    p->state[0x182]=(uint8_t)(s->map.army_count>>8);
    const char *name=(const char *)p->state+0x223+20*hero->bytes8to11[2];
    w2d_recordSideNews(p->state,s->world.side,6,100,site,name);
}

void w2d_prepareOccupiedSiteSearch(W2DSavedCitySession *s, int16_t hero_id, int16_t site)
{
    W2DArmy *hero=s->map.armies+hero_id;
    memset(s->map.group,0,sizeof(s->map.group));
    s->map.group[0]=s->map.selected=hero;
    hero->bytes14to17[0]&=0xf0;
    hero->bytes14to17[1]=(hero->bytes14to17[1]&1)|(uint8_t)(site<<1);
    hero->bytes14to17[3]=0;
    hero->flags&=0xff5f;
    hero->order=hero->position;
    w2d_prepareGroupMovement(s,1);
}

void w2d_searchAlliedSite(W2DSavedCitySession *s, int16_t hero_id, int16_t site, int allies, uint32_t seed)
{
    w2d_prepareOccupiedSiteSearch(s,hero_id,site);
    w2d_rewardAlliedSite(s,hero_id,site,allies,seed);
}

static void add_site_gold(W2DSavedCitySession *s, int amount)
{
    int side=s->world.side;
    int32_t gold=(int32_t)s->game.gold[side]+amount;
    s->game.gold[side]=(int16_t)(gold>30000 ? 30000 : gold);
    uint8_t *treasury=s->player->state+0x185+20*side;
    treasury[0]=(uint8_t)s->game.gold[side];
    treasury[1]=(uint8_t)((uint16_t)s->game.gold[side]>>8);
}

int w2d_consultComputerSage(W2DSavedCitySession *s, int16_t hero_id, int16_t site)
{
    W2DSavedPlayer *p=s->player;
    W2DArmy *hero=s->map.armies+hero_id;
    W2DPoint at=hero->position;
    unsigned tile=2u*(112u*at.y+at.x)+1;
    int16_t side=s->world.side, name=hero->bytes8to11[2];
    if (name>=40 || w2d_savedWord(p->state+0x124)) return 0;
    for (int i=0; i<s->map.ruin_count; ++i) {
        const uint8_t *ruin=p->state+0x811+31*i;
        W2DPoint hidden=s->map.ruins[i].position;
        if (!w2d_savedWord(ruin+27) || (w2d_savedWord(ruin+29)&(1u<<side)) ||
            (s->map.tiles[2u*(112u*hidden.y+hidden.x)+1]&64)) continue;
        int distance=w2d_lordsDistance(at.x,at.y,hidden.x,hidden.y);
        if (ruin[24]==5 && distance<35) return 0;
        if (ruin[24]!=2 || ruin[25]>=22) continue;
        int item=p->state[0xce9+29*ruin[25]+20];
        if ((item==5 && distance<11) || (item==6 && distance<16)) return 0;
    }
    w2d_awardHeroExperience(p->state,hero,3);
    w2d_recordSideNews(p->state,side,6,101,site,(const char *)p->state+0x223+20*name);
    add_site_gold(s,w2d_xDice(&p->seed,3,500,500));
    if (s->production.send) s->production.send(s->production.context,0x1b,(int16_t)side);
    s->map.tiles[tile]|=64;
    return 1;
}

static void add_site_stat(uint8_t *field, int amount)
{
    unsigned value=(uint16_t)w2d_savedWord(field)+(unsigned)amount;
    field[0]=(uint8_t)value;
    field[1]=(uint8_t)(value>>8);
}

static void lose_hero_to_guardian(W2DSavedCitySession *s, int hero_id, uint32_t seed)
{
    W2DSavedPlayer *p=s->player;
    W2DArmy *hero=s->map.armies+hero_id;
    int16_t side=s->world.side;
    int16_t packed_location=(int16_t)((uint8_t)hero->position.x+(uint16_t)((uint16_t)hero->position.y<<8));
    const char *name=(const char *)p->state+0x223+20*hero->bytes8to11[2];
    w2d_awardHeroExperience(p->state,hero,3);
    w2d_recordSideNews(p->state,side,1,-2,packed_location,name);
    uint8_t *stats=p->state+0x1167+0x5a*side;
    add_site_stat(stats,1);
    add_site_stat(stats+4,w2d_dropHeroItems(s,hero_id));
    p->seed=seed;
    w2d_clearArmyRecord(hero);
    w2d_rebuildOccupancy(&s->production);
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
        if (w2d_xDice(&seed,1,100,0)>chance) {
            lose_hero_to_guardian(s,hero_id,seed);
            return 1;
        }
        ruin[26]=0;
    }
    int16_t grade=w2d_savedWord(ruin+27) ? 1000 : 500;
    int amount=w2d_xDice(&seed,3,grade,grade);
    p->seed=seed;
    int16_t side=s->world.side;
    add_site_gold(s,amount);
    s->map.tiles[tile]|=64;
    w2d_awardHeroExperience(p->state,hero,3);
    const char *name=(const char *)p->state+0x223+20*name_id;
    w2d_recordSideNews(p->state,side,6,102,site,name);
    return 1;
}

int w2d_searchItemSite(W2DSavedCitySession *s, int16_t hero_id, int16_t site)
{
    W2DSavedPlayer *p=s->player;
    W2DArmy *hero=s->map.armies+hero_id;
    uint8_t *ruin=p->state+0x811+31*site;
    W2DPoint at=hero->position;
    unsigned tile=2u*(112u*at.y+at.x)+1;
    int name=hero->bytes8to11[2], guardian=ruin[26], item=ruin[25];
    if (ruin[24]!=2 || (s->map.tiles[tile]&64) || hero->movement<=0 ||
        guardian>=10 || name>=40 || item>=22) return 0;
    uint32_t seed=p->seed;
    if (guardian) {
        int strength=(int8_t)hero->bytes8to11[0]+w2d_heroItemStrength(p->state,hero_id);
        int chance=90+3*army_count_at(&s->map,at)+
            5*(strength-w2d_savedWord(p->state+0x1007+2*guardian));
        if (w2d_xDice(&seed,1,100,0)>chance) {
            lose_hero_to_guardian(s,hero_id,seed);
            return 1;
        }
    }
    p->seed=seed;
    uint8_t *reward=p->state+0xce9+29*item;
    reward[22]=3;
    reward[23]=(uint8_t)hero_id;
    reward[24]=(uint8_t)((uint16_t)hero_id>>8);
    memset(reward+25,0,4);
    ruin[24]=ruin[26]=0;
    p->ruins[site].kind=0;
    s->map.tiles[tile]|=0x40;
    w2d_awardHeroExperience(p->state,hero,3);
    w2d_recordSideNews(p->state,s->world.side,6,(int16_t)item,site,(const char *)p->state+0x223+20*name);
    return 1;
}

void w2d_blessArmiesAtTemple(W2DSavedCitySession *s, int16_t site)
{
    W2DArmyMap *map = &s->map;
    if (site < 0 || site >= map->ruin_count || map->ruins[site].kind != 1) return;
    int temple = 0;
    for (int i = 0; i < site; ++i)
        temple += map->ruins[i].kind == 1;
    uint16_t flag = temple < 4 ? (uint16_t)(2u << temple) : 0;
    int count = map->group_mode ? 8 : 1;
    for (int i = 0; i < count; ++i) {
        W2DArmy *army = map->group_mode ? map->group[i] : map->selected;
        if (!army) continue;
        if (flag && !(army->flags & flag)) {
            uint8_t strength = (uint8_t)(army->bytes8to11[0] + 1);
            army->bytes8to11[0] = (int8_t)strength > 9 ? 9 : strength;
            army->flags |= flag;
            w2d_awardHeroExperience(s->player->state, army, 1);
        }
        if (s->production.send)
            s->production.send(s->production.context, 0x13, (int16_t)(army - map->armies));
    }
}

void w2d_bindArmyMissionScratch(W2DSavedCitySession *s, int (*slot_one)(void *context), void *context)
{
    if (!s->player) return;
    s->player->mission_slot_one_scratch=slot_one;
    s->player->mission_scratch_context=context;
}

int w2d_nextArmyMissionGroup(const W2DSavedCitySession *s, int first_group)
{
    const W2DSavedPlayer *p=s->player;
    /* The DOS allocator initializes slots 2 through 254 and retains the byte for slot 1. */
    if (p->mission_slot_one_scratch)
        first_group=p->mission_slot_one_scratch(p->mission_scratch_context) ? 2 : 1;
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

static int assign_hero_party(W2DSavedCitySession *s, W2DArmy *hero, int task, int objective,
                             int in_city, int first_group)
{
    W2DArmyMap *map = &s->map;
    int n = 0;
    memset(map->group,0,sizeof(map->group));
    if (in_city) {
        map->group[n++] = hero;
        if (in_city==2) {
            for (int i=map->army_count; i-- > 0;) {
                W2DArmy *army=map->armies+i;
                if (army==hero || army->owner!=s->world.side || army->type<0 || army->type>=28 ||
                    army->position.x!=hero->position.x || army->position.y!=hero->position.y ||
                    (army->bytes14to17[0]&0x7f)!=(hero->bytes14to17[0]&0x7f) ||
                    !s->player->attributes[army->type][0]) continue;
                map->group[n++]=army;
                break;
            }
        }
    } else {
        int current_task = hero->bytes14to17[0] & 0x7f;
        for (int i = map->army_count; i-- > 0 && n < 8;) {
            W2DArmy *a = map->armies + i;
            if (a->position.x == hero->position.x && a->position.y == hero->position.y &&
                a->owner == s->world.side && (a->bytes14to17[0] & 0x7f) == current_task)
                map->group[n++] = a;
        }
    }
    const int8_t *priority = s->player->orders.army_priorities + 29*s->world.side;
    int group = n > 1 ? w2d_nextArmyMissionGroup(s,first_group) : 0;
    int best = -1;
    map->selected = NULL;
    for (int i = 0; i < n; ++i) {
        W2DArmy *a = map->group[i];
        if (priority[a->type] > best) {
            best = priority[a->type];
            map->selected = a;
        }
        a->bytes14to17[0] = (a->bytes14to17[0] & 0xf0) | (uint8_t)task;
        a->bytes14to17[1] = (a->bytes14to17[1] & 1) | (uint8_t)(objective << 1);
        a->bytes14to17[3] = (uint8_t)group;
        if (task==3) a->order = map->ruins[objective].position;
        a->flags &= 0xff5f;
    }
    if (in_city==2) map->selected=hero;
    w2d_prepareGroupMovement(s,n);
    return n;
}

int w2d_assignHeroSiteMission(W2DSavedCitySession *s, W2DArmy *hero, int site, int in_city, int first_group)
{
    return assign_hero_party(s,hero,3,site,in_city,first_group);
}

void w2d_assignHeroItemMission(W2DSavedCitySession *s, W2DArmy *hero, int item, int in_city,
                               int first_group, W2DPoint destination)
{
    assign_hero_party(s,hero,4,item,in_city,first_group);
    W2DArmy *leader = s->map.selected;
    leader->order = destination;
    if (s->production.send)
        s->production.send(s->production.context,0x13,(int16_t)(leader-s->map.armies));
}
