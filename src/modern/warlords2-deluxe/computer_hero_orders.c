#include "computer_hero_internal.h"
#include "computer_cities.h"
#include "computer_site.h"
#include "deluxe.h"
#include <string.h>

int w2d_isNearVisibleTile(const uint8_t *roads, int16_t x, int16_t y)
{
    for (int i=x-1; i<=x+1; ++i) {
        for (int j=y-1; j<=y+1; ++j)
            if (i>=0 && i<112 && j>=0 && j<156 && (roads[112*j+i]&32)) return 1;
    }
    return 0;
}

static int distance(W2DPoint a,W2DPoint b)
{
    return w2d_lordsDistance(a.x,a.y,b.x,b.y);
}

int w2d_isComputerHeroSiteEligible(W2DSavedCitySession *s, int16_t site, int16_t hero)
{
    W2DPoint at=s->map.ruins[site].position;
    const uint8_t *record=s->player->state+0x811+31*site;
    W2DComputerPlan *p=&s->player->plans[s->world.side];
    int turn=s->turn<1 ? 1 : s->turn;
    int radius=2*turn;
    if (!w2d_savedWord(p->bytes+0x48)) radius+=w2d_savedWord(record+27) ? 22 : 10;
    return distance(at,s->map.armies[hero].position)<radius &&
           w2d_isNearVisibleTile(s->player->roads,at.x,at.y) && terrain(s,at)==11 &&
           (record[24]==1 || !(s->map.tiles[2u*cell(at)+1]&64));
}

int w2d_isComputerHeroItemEligible(W2DSavedCitySession *s, int16_t item)
{
    const uint8_t *r=s->player->state+0xce9+29*item;
    if (r[22]!=1) return 0;
    W2DPoint pos;
    pos.x=w2d_savedWord(r+25); pos.y=w2d_savedWord(r+27);
    if (!w2d_isNearVisibleTile(s->player->roads,pos.x,pos.y)) return 0;
    if (terrain(s,pos)==10) {
        int id=w2d_getCityAt(s->game.movement_cities,s->game.city_count,pos.x,pos.y);
        return id>=0 && s->game.cities[id].bytes[21]==s->world.side;
    }
    int flags=s->map.tiles[2u*cell(pos)+1];
    return !(flags&16) || (flags&15)==s->world.side;
}

int16_t w2d_chooseComputerHeroObjective(W2DComputerHeroes *h, int slot, int garrison, uint32_t *seed)
{
    int roll=w2d_xDice(seed,1,20,20);
    int choice=h->quest!=-1, score=choice ? 100-h->quest_distance+roll : 0;
    int next=100-h->site_distance+w2d_xDice(seed,1,20,20);
    if (h->site!=-1 && score<next) { choice=3; score=next; }
    if (h->city[slot]==-1 || garrison>4) {
        next=100-h->enemy_distance+w2d_xDice(seed,1,20,0);
        if (h->enemy_city!=-1 && score<next) { choice=4; score=next; }
        next=100-h->item_distance+w2d_xDice(seed,1,20,0);
        if (h->item!=-1 && score<next) choice=2;
    }
    return (int16_t)choice;
}

void w2d_finishComputerArmyOrder(W2DArmyMap *map)
{
    w2d_finishLocalArmyOrder(map);
}

static int rank_hero_cities(W2DSavedCitySession *s, int id, W2DComputerHeroes *h, uint32_t *seed)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    W2DArmy *hero=s->map.armies+id;
    const uint8_t *plan=p->plans[side].bytes;
    int count=0;
    memset(s->map.group,0,sizeof(s->map.group));
    for (int i=s->map.army_count; i-- > 0 && count<8;) {
        W2DArmy *army=s->map.armies+i;
        if (army->owner==side && army->position.x==hero->position.x && army->position.y==hero->position.y &&
            !(army->bytes14to17[0]&0x7f)) s->map.group[count++]=army;
    }
    if (!count) return 1;
    s->map.selected=s->map.group[0];
    w2d_prepareGroupMovement(s,count);
    int target=(hero->bytes14to17[0]&15)==1 ? hero->bytes14to17[1]>>1 : -1;
    int highest=0, needed=count<3 ? 95 : 75;
    for (int city=s->game.city_count; city-- > 0;) {
        W2DPoint pos=s->game.movement_cities[city].position;
        int owner=s->game.cities[city].bytes[21];
        if (owner>=8 || owner==side || (p->orders.relations[8*side+owner]&3)!=2 ||
            terrain(s,pos)!=10 || (plan[0x11e+city]&1)) continue;
        int range=distance(hero->position,pos);
        if (range>h->enemy_distance && city!=target) continue;
        int odds=w2d_predictCityVictory(&p->orders,&s->game,pos,w2d_savedWord(plan+0x20),
                                       w2d_savedWord(p->state+0x126),p->state,seed);
        if (odds<0) return 0;
        if (city==target) odds+=20;
        if (odds>=needed && (odds>highest || (odds==highest && range<h->enemy_distance))) {
            h->enemy_city=(int16_t)city;
            h->enemy_distance=(int16_t)range;
            highest=odds;
        }
    }
    return 1;
}

static int hero_site_already_assigned(const W2DSavedCitySession *s, const W2DComputerHeroes *heroes,
                                      int slot, int site)
{
    for (int i=0; i<6; ++i) {
        if (i==slot || heroes->army[i]<0) continue;
        const W2DArmy *hero=s->map.armies+heroes->army[i];
        if ((hero->bytes14to17[0]&15)==3 && (hero->bytes14to17[1]>>1)==site) return 1;
    }
    return 0;
}

static int rank_hero_targets(W2DSavedCitySession *s, W2DComputerHeroes *h, int slot)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    int id=h->army[slot];
    const W2DArmy *hero=s->map.armies+id;
    const W2DComputerPlan *plan=&p->plans[side];
    W2DPoint at=hero->position;
    h->quest=h->site=h->item=h->enemy_city=-1;
    h->quest_distance=h->site_distance=h->item_distance=100;
    h->enemy_distance=20;
    int range=(hero->bytes14to17[0]&15) ? 5 : 25;
    int site_range=range;
    if (w2d_savedWord(plan->bytes+0x48) && site_range>2*s->turn) site_range=2*s->turn;
    int temple=0;
    for (int i=0; i<s->map.ruin_count; ++i) {
        const W2DRuin *r=s->map.ruins+i;
        int is_temple=r->kind==1;
        if (is_temple && temple>=4) return 0;
        int available=is_temple ? !(hero->flags&(2u<<temple)) : !hero_site_already_assigned(s,h,slot,i);
        if (available && w2d_isComputerHeroSiteEligible(s,(int16_t)i,(int16_t)id)) {
            int d=distance(r->position,at);
            if (d<=site_range && d<h->site_distance) {
                h->site=(int16_t)i;
                h->site_distance=(int16_t)d;
            }
        }
        temple+=is_temple;
    }
    int items=0;
    for (int i=0; i<22; ++i) {
        const uint8_t *r=p->state+0xce9+29*i;
        if (r[22]==3 && w2d_savedWord(r+23)==id) ++items;
        if (r[22]==1 && (w2d_savedWord(r+25)<0 || w2d_savedWord(r+25)>=112 ||
                          w2d_savedWord(r+27)<0 || w2d_savedWord(r+27)>=156)) return 0;
    }
    if (items<3) {
        for (int i=22; i-- > 0;) {
            if (!w2d_isComputerHeroItemEligible(s,(int16_t)i)) continue;
            const uint8_t *r=p->state+0xce9+29*i;
            W2DPoint pos;
            pos.x=w2d_savedWord(r+25); pos.y=w2d_savedWord(r+27);
            int d=distance(pos,at);
            if (d<=range && d<h->item_distance) { h->item=(int16_t)i; h->item_distance=(int16_t)d; }
        }
    } else h->item_distance=p->computer_heroes.item_distance;
    return 1;
}

static int visit_hero_site(W2DSavedCitySession *s, int16_t id, int16_t site)
{
    W2DSavedPlayer *p=s->player;
    W2DPoint target=s->map.ruins[site].position;
    int kind=p->state[0x811+31*site+24];
    if (kind==1) {
        if (!(s->map.tiles[2u*cell(target)+1]&0x40))
            w2d_blessArmiesAtTemple(s,site);
    } else if (kind==5) {
        uint32_t seed;
        int allies=w2d_checkAlliedSite(s,id,site,&seed);
        if (!allies) return 0;
        w2d_rewardAlliedSite(s,id,site,allies,seed);
    } else {
        switch (kind) {
        case 2: return w2d_searchItemSite(s,id,site);
        case 3: return w2d_consultComputerSage(s,id,site);
        case 4: return w2d_searchGoldSite(s,id,site);
        default: return 0;
        }
    }
    return 1;
}

static int issue_hero_orders(W2DSavedCitySession *s, W2DComputerHeroes *h, int slot,
                             int first_attempt, int allied_site)
{
    W2DSavedPlayer *p=s->player;
    const uint8_t *plan=p->plans[s->world.side].bytes;
    int id=h->army[slot], home=h->city[slot];
    W2DArmy *hero=s->map.armies+id;
    for (int attempt=first_attempt; attempt<2 && hero->movement>=(attempt ? 4 : 2); ++attempt) {
        /* A carried order runs once before the planner ranks fresh objectives. */
        int continuing=attempt==0 && (hero->bytes14to17[0]&15)==3;
        int site=hero->bytes14to17[1]>>1;
        int item=-1;
        if (continuing && (site>=s->map.ruin_count ||
                           !w2d_isComputerHeroSiteEligible(s,(int16_t)site,(int16_t)id))) {
            for (int i=s->map.army_count; i-- > 0;) {
                W2DArmy *unit=s->map.armies+i;
                if (unit->owner!=s->world.side || (unit->bytes14to17[0]&15)!=3 ||
                    unit->position.x!=hero->position.x || unit->position.y!=hero->position.y) continue;
                unit->bytes14to17[0]&=0xf0;
                unit->bytes14to17[1]&=1;
                unit->order.x=unit->order.y=-1;
            }
            continuing=0;
        }
        if (continuing) h->site=-1;
        else {
            uint32_t seed=p->seed;
            if (!rank_hero_targets(s,h,slot) || !rank_hero_cities(s,id,h,&seed)) return 0;
            int count=home<0 ? 0 : plan[0x182+home];
            int choice=w2d_chooseComputerHeroObjective(h,slot,count,&seed);
            p->seed=seed;
            if (!choice) break;
            if (choice==2) item=h->item;
            else if (choice==3) site=h->site;
            else return 0;
        }
        W2DPoint at=hero->position, target;
        if (item>=0) {
            const uint8_t *record=p->state+0xce9+29*item;
            target.x=w2d_savedWord(record+25);
            target.y=w2d_savedWord(record+27);
            w2d_assignHeroItemMission(s,hero,item,home>=0 ? 2 : 0,allied_site ? 1 : 2,target);
        } else {
            if (site<0 || site>=s->map.ruin_count) return 0;
            target=s->map.ruins[site].position;
            w2d_assignHeroSiteMission(s,hero,site,home>=0 ? 2 : 0,allied_site ? 1 : 2);
        }
        w2d_collectDroppedHeroItems(s,(int16_t)id,at);
        int result=w2d_orderSelectedArmy(&p->orders,target.x,target.y,1);
        if (hero->position.x==target.x && hero->position.y==target.y) {
            hero->order.x=hero->order.y=-1;
            if (item>=0) {
                w2d_collectDroppedHeroItems(s,(int16_t)id,target);
            } else if (hero->movement) {
                if (!visit_hero_site(s,(int16_t)id,(int16_t)site)) return 0;
            }
            for (int i=0; i<p->orders.group_count; ++i)
                s->map.group[i]->bytes14to17[0]&=0x80;
        } else if (result!=2 || s->map.water_change) return 0;
        w2d_finishComputerArmyOrder(&s->map);
    }
    return 1;
}

static int order_multiple_computer_heroes(W2DSavedCitySession *s, W2DComputerHeroes *h)
{
    W2DSavedPlayer *p=s->player;
    for (int slot=6; slot-- > 0;) {
        int id=h->army[slot], home=h->city[slot];
        if (id<0) continue;
        W2DArmy *hero=s->map.armies+id;
        int at_site=h->ruin[slot];
        int occupied_kind=-1;
        if (at_site>=0 && hero->movement>0 &&
            w2d_isComputerHeroSiteEligible(s,(int16_t)at_site,(int16_t)id))
            occupied_kind=p->state[0x811+31*at_site+24];
        int allied_site=occupied_kind==5;
        if (allied_site) {
            uint32_t seed;
            int allies=w2d_checkAlliedSite(s,(int16_t)id,(int16_t)at_site,&seed);
            if (!allies) return 0;
            w2d_searchAlliedSite(s,(int16_t)id,(int16_t)at_site,allies,seed);
            w2d_finishComputerArmyOrder(&s->map);
        } else if (occupied_kind==2) {
            w2d_prepareOccupiedSiteSearch(s,(int16_t)id,(int16_t)at_site);
            if (!w2d_searchItemSite(s,(int16_t)id,(int16_t)at_site)) return 0;
            w2d_finishComputerArmyOrder(&s->map);
            if (hero->owner<0) continue;
        }
        if (home>=0 && !w2d_arrangeNewComputerGarrison(s,(int16_t)home)) return 0;
        if (!issue_hero_orders(s,h,slot,0,allied_site)) return 0;
    }
    p->computer_heroes=*h;
    p->turn_dialog=W2D_COMPUTER_HERO_ORDERED;
    return 1;
}

int w2d_orderComputerHeroToSite(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_HERO_TARGET) return 0;
    int side=s->world.side;
    W2DComputerHeroes h=p->computer_heroes;
    int id=h.army[0], home=h.city[0];
    if (id<0) return 0;
    if (h.army[1]!=-1) return order_multiple_computer_heroes(s,&h);
    W2DArmy *hero=s->map.armies+id;
    W2DComputerPlan *plan=&p->plans[side];
    W2DPoint at=hero->position;
    for (int i=0; i<s->game.city_count; ++i) {
        W2DPoint pos=s->game.movement_cities[i].position;
        int owner=s->game.cities[i].bytes[21];
        if (terrain(s,pos)==10 && !(plan->bytes[0x11e+i]&1) && owner<8 &&
            (p->orders.relations[8*side+owner]&3)==2 && distance(at,pos)<=20) return 0;
    }
    for (int i=0; i<s->map.army_count; ++i) {
        W2DArmy *a=s->map.armies+i;
        if (a->owner!=side && a->owner!=15 && distance(a->position,at)<=14) return 0;
        if (a!=hero && a->owner==side && a->position.x==at.x && a->position.y==at.y &&
            p->attributes[a->type][0]) return 0;
    }
    if (!rank_hero_targets(s,&h,0)) return 0;
    uint32_t seed=p->seed;
    int garrison = home < 0 ? 0 : plan->bytes[0x182+home];
    int objective=w2d_chooseComputerHeroObjective(&h,0,garrison,&seed);
    if (!objective && (hero->bytes14to17[0]&15)==3 && (hero->flags&0x40)) {
        p->computer_heroes=h;
        p->seed=seed;
        p->turn_dialog=W2D_COMPUTER_HERO_ORDERED;
        return 1;
    }
    if (objective!=3) return 0;
    W2DPoint target=s->map.ruins[h.site].position;
    if (target.x==at.x && target.y==at.y) return 0;

    /* The preceding field movement leaves the first group-number byte set. */
    int continued=(hero->bytes14to17[0]&15)==3 && (hero->flags&0x40);
    int arrived=terrain(s,at)==11 && h.ruin[0]<0;
    int first_group=continued || arrived ? 2 : 1;
    w2d_assignHeroSiteMission(s,hero,h.site,home >= 0,first_group);
    p->computer_heroes=h;
    p->seed=seed;
    w2d_collectDroppedHeroItems(s,(int16_t)id,at);
    int result=w2d_orderSelectedArmy(&p->orders,target.x,target.y,1);
    if (hero->position.x==hero->order.x && hero->position.y==hero->order.y) {
        hero->order.x=hero->order.y=-1;
        if (hero->movement!=0) p->turn_dialog=W2D_COMPUTER_SITE_ARRIVAL;
        else {
            /* The original site-search callback returns immediately at zero
               movement. The mission cleanup clears the task and group bits. */
            hero->bytes14to17[0]&=0x80;
            p->turn_dialog=W2D_COMPUTER_HERO_ORDERED;
        }
    } else if (result==2 && !s->map.water_change) {
        p->turn_dialog=W2D_COMPUTER_HERO_ORDERED;
    } else p->turn_dialog=W2D_COMPUTER_MOVE_RESULT;
    if (p->turn_dialog==W2D_COMPUTER_HERO_ORDERED) w2d_finishComputerArmyOrder(&s->map);
    return 1;
}

int w2d_finishComputerSiteArrival(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_SITE_ARRIVAL) return 0;
    W2DComputerHeroes h=p->computer_heroes;
    int16_t id=h.army[0], site=h.site;
    if (id<0 || id>=s->map.army_count || site<0 || site>=s->map.ruin_count) return 0;
    W2DPoint at=s->map.armies[id].position, target=s->map.ruins[site].position;
    if (at.x!=target.x || at.y!=target.y || !visit_hero_site(s,id,site)) return 0;
    for (int i=0; i<p->orders.group_count; ++i) s->map.group[i]->bytes14to17[0]&=0x80;
    w2d_finishComputerArmyOrder(&s->map);
    if (s->map.armies[id].owner==s->world.side && !issue_hero_orders(s,&h,0,1,0)) return 0;
    p->computer_heroes=h;
    p->turn_dialog=W2D_COMPUTER_HERO_ORDERED;
    return 1;
}
