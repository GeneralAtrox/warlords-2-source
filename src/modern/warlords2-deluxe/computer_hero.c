#include "computer_hero_internal.h"
#include "computer_cities.h"
#include "computer_site.h"
#include "deluxe.h"
#include <string.h>

static void put_word(uint8_t *p,int value)
{
    p[0]=(uint8_t)value;
    p[1]=(uint8_t)((uint16_t)value >> 8);
}

void w2d_updateComputerCityPostures(W2DSavedCitySession *s, W2DComputerPlan *plan)
{
    int side=s->world.side;
    uint8_t *p=plan->bytes;
    s->player->computer_posture[side]=w2d_savedWord(p+0x38);
    for (int i=s->game.city_count; i-- > 0;) {
        if (s->game.cities[i].bytes[21] != side) continue;
        if (p[0x56+i]==11 || p[0x56+i]==13) p[0x56+i]=s->turn<5 ? 4 : 8;
        if (w2d_savedWord(s->player->state+0x128) && w2d_savedWord(s->player->state+0x124)) {
            if (s->turn<=1) p[0x56+i]=13;
            else if (s->turn<3) p[0x56+i]=11;
        }
        p[0x11e+i] &= 0xfb;
    }
}

int16_t w2d_claimUnassignedCityRegion(W2DSavedCitySession *s, int16_t home)
{
    int side=s->world.side, best=-1, distance=40;
    W2DPoint capital=s->game.movement_cities[home].position;
    for (int i=s->game.city_count; i-- > 0;) {
        W2DPoint at=s->game.movement_cities[i].position;
        int owner=s->game.cities[i].bytes[47];
        if (terrain(s,at)!=10 || owner==side ||
            (owner!=15 && w2d_savedWord(s->player->state+0x137+2*owner))) continue;
        int d=w2d_lordsDistance(at.x,at.y,capital.x,capital.y);
        if (d<distance) { best=i; distance=d; }
    }
    if (best>=0) {
        s->game.cities[best].bytes[47]=(uint8_t)side;
        s->player->state[0x157d+65*best+47]=(uint8_t)side;
    }
    return (int16_t)best;
}

void w2d_collectComputerHeroes(W2DSavedCitySession *s, W2DComputerPlan *plan, W2DComputerHeroes *h)
{
    int n=0;
    for (int i=0; i<6; ++i) h->army[i]=-1;
    for (int i=s->map.army_count; i-- > 0 && n<6;) {
        const W2DArmy *a=s->map.armies+i;
        if (a->owner!=s->world.side || a->type!=28) continue;
        int kind=terrain(s,a->position);
        h->army[n]=(int16_t)i;
        h->city[n]=kind==10 ? w2d_getCityAt(s->game.movement_cities,s->game.city_count,a->position.x,a->position.y) : -1;
        h->ruin[n]=kind==11 ? w2d_getRuinAt(s->map.ruins,s->map.ruin_count,a->position.x,a->position.y) : -1;
        h->flight[n]=w2d_countHeroFlightItems(s->player->state,(int16_t)i)!=0;
        ++n;
    }
    put_word(plan->bytes+0xe,n);
}

void w2d_collectDroppedHeroItems(W2DSavedCitySession *s, int16_t hero, W2DPoint point)
{
    if (hero<0 || s->map.armies[hero].type!=28) return;
    int city_tile=terrain(s,point)==10;
    int city=city_tile ? w2d_getCityAt(s->game.movement_cities,s->game.city_count,point.x,point.y) : -1;
    if (city_tile && city<0) return;
    for (int i=22; i-- > 0;) {
        uint8_t *item=s->player->state+0xce9+29*i;
        if (item[22]!=1) continue;
        int x=w2d_savedWord(item+25), y=w2d_savedWord(item+27);
        if (city_tile) {
            W2DPoint corner=s->game.movement_cities[city].position;
            if (x<corner.x || x>corner.x+1 || y<corner.y || y>corner.y+1) continue;
        } else if (x!=point.x || y!=point.y) continue;
        item[22]=3;
        put_word(item+23,hero);
    }
}

static int in_city(W2DPoint at, W2DPoint corner)
{
    return at.x>=corner.x && at.x<=corner.x+1 && at.y>=corner.y && at.y<=corner.y+1;
}

static void initialize_hero_planning(W2DSavedCitySession *s, W2DComputerPlan *plan, int home)
{
    W2DSavedPlayer *p=s->player;
    p->state[0x153b+9*s->world.side]&=0xf0;
    w2d_updateComputerCityPostures(s,plan);
    w2d_claimUnassignedCityRegion(s,(int16_t)home);
    put_word(plan->bytes+0x46,-1);
    w2d_collectComputerHeroes(s,plan,&p->computer_heroes);
}

int w2d_prepareComputerHeroOrder(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_PLANNING || !p->plans) return 0;
    int side=s->world.side;
    uint8_t *g=p->state;
    if (w2d_savedWord(g+0x11c) || w2d_savedWord(g+0x11e) || w2d_savedWord(g+0x124) || w2d_savedWord(g+0x128)) return 0;
    uint8_t *capital=g+0x193+20*side;
    int home=w2d_getCityAt(s->game.movement_cities,s->game.city_count,w2d_savedWord(capital),w2d_savedWord(capital+2));
    W2DComputerPlan *plan=&p->plans[side];
    if (s->turn > 1) {
        int hero = -1, count=0;
        for (int i = 0; i < s->map.army_count; ++i) {
            if (s->map.armies[i].owner != side || s->map.armies[i].type != 28) continue;
            if (s->map.armies[i].position.x<0) return 0;
            hero = i;
            ++count;
        }
        if (hero < 0 || home < 0 || s->game.cities[home].bytes[21] != side) return 0;
        if (count>1) {
            if (count>6) return 0;
            initialize_hero_planning(s,plan,home);
            p->turn_dialog=W2D_COMPUTER_HERO_TARGET;
            return 1;
        }
        W2DPoint at = s->map.armies[hero].position;
        int16_t here=terrain(s,at)==11 ? w2d_getRuinAt(s->map.ruins,s->map.ruin_count,at.x,at.y) : -1;
        int visiting=here>=0 && w2d_isComputerHeroSiteEligible(s,here,(int16_t)hero);
        int16_t site;
        uint32_t seed=p->seed;
        int allies=0;
        if (visiting) {
            site=here;
            allies=w2d_checkAlliedSite(s,(int16_t)hero,site,&seed);
            if (!allies) return 0;
        } else {
            W2DArmy *a=s->map.armies+hero;
            site=a->bytes14to17[1]>>1;
            if ((a->bytes14to17[0]&15)!=3 || site>=s->map.ruin_count || terrain(s,at)==10 ||
                !w2d_isComputerHeroSiteEligible(s,site,(int16_t)hero)) return 0;
        }
        initialize_hero_planning(s,plan,home);
        if (visiting) w2d_searchAlliedSite(s,(int16_t)hero,site,allies,seed);
        else {
            W2DArmy *a=s->map.armies+hero;
            /* The continuation caller leaves the allocator's first candidate occupied. */
            w2d_assignHeroSiteMission(s,a,site,0,2);
            w2d_collectDroppedHeroItems(s,(int16_t)hero,at);
            W2DPoint target=s->map.ruins[site].position;
            int result=w2d_orderSelectedArmy(&p->orders,target.x,target.y,1);
            if (a->position.x==target.x && a->position.y==target.y) {
                s->map.selected->order.x=s->map.selected->order.y=-1;
                if (a->movement && !w2d_searchGoldSite(s,(int16_t)hero,site)) {
                    p->turn_dialog=W2D_COMPUTER_SITE_ARRIVAL;
                    return 0;
                }
                for (int i=0; i<p->orders.group_count; ++i)
                    s->map.group[i]->bytes14to17[0]&=0x80;
            } else if (result!=2 || s->map.water_change) {
                p->turn_dialog=W2D_COMPUTER_MOVE_RESULT;
                return 0;
            }
            w2d_finishComputerArmyOrder(&s->map);
        }
        p->turn_dialog = W2D_COMPUTER_HERO_TARGET;
        return 1;
    }
    if (home<0 || plan->bytes[0x56+home] || s->game.cities[home].bytes[21]!=side) return 0;
    W2DPoint corner=s->game.movement_cities[home].position;
    if (terrain(s,corner)!=10) return 0;
    int n=0, hero=-1, transport=0;
    int16_t units[3];
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *a=s->map.armies+i;
        if (a->owner==side && a->type==28 && !in_city(a->position,corner)) return 0;
        if (!in_city(a->position,corner)) continue;
        if (n==3 || a->owner!=side || a->type<0 || a->type>28 || (a->bytes14to17[0]&15)) return 0;
        if (a->type==28) {
            if (hero>=0 || terrain(s,a->position)!=10) return 0;
            hero=i;
        }
        transport |= p->attributes[a->type][4]!=0;
        units[n++]=(int16_t)i;
    }
    if (hero<0) return 0;
    for (int i=0; i<s->game.city_count; ++i) {
        int owner=s->game.cities[i].bytes[47];
        if (owner>7 && owner!=15) return 0;
    }
    initialize_hero_planning(s,plan,home);
    w2d_collectDroppedHeroItems(s,(int16_t)hero,s->map.armies[hero].position);
    plan->bytes[0x11e+home]=(plan->bytes[0x11e+home]&0xcf)|0x24|(transport ? 0x10 : 0);
    plan->bytes[0x182+home]=(uint8_t)n;
    plan->bytes[0x1e6+home]=0;
    if (n<2) plan->bytes[0x56+home]=4;
    /* The original formation-size table assigns zero units to the first
       corner for rosters of one, two or three. Corner one is the city origin. */
    for (int y=corner.y; y<=corner.y+1; ++y)
        for (int x=corner.x; x<=corner.x+1; ++x) s->map.tiles[2u*(112*y+x)+1]&=0xef;
    for (int i=0; i<n; ++i) {
        W2DArmy *a=s->map.armies+units[i];
        a->position=corner;
        a->order.x=a->order.y=-1;
        a->bytes14to17[3]=0;
        a->bytes14to17[0]&=0x8f;
        a->bytes14to17[2]=(uint8_t)home;
        a->flags&=0xffbf;
    }
    s->map.tiles[2u*cell(corner)+1]|=0x10;
    p->turn_dialog=W2D_COMPUTER_HERO_TARGET;
    return 1;
}
