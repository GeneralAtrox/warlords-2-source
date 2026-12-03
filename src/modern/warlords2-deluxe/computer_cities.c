#include "computer_cities.h"
#include "computer_assault.h"
#include "computer_neutral.h"
#include "scenario_garrison.h"
#include "deluxe.h"
#include <string.h>
#include <stdlib.h>

static void write_word(uint8_t *p, unsigned n)
{
    p[0]=(uint8_t)n;
    p[1]=(uint8_t)(n>>8);
}

static int terrain_at(const W2DSavedCitySession *s, W2DPoint point)
{
    unsigned cell=(unsigned)point.y*W2D_MAP_WIDTH+(unsigned)point.x;
    return s->map.finder->table.tile_classes[s->map.tiles[2u*cell]];
}

/* The original prioritizes a different square and retains the highest army
   index on equal distances. A successful search advances the shared cursor. */
int16_t w2d_findNextStandingArmy(const W2DArmyMap *map, int16_t side, W2DPoint *cursor)
{
    int16_t chosen=-1;
    int best_distance=10000;
    for (int i=map->army_count; i-- > 0;) {
        const W2DArmy *army=map->armies+i;
        if (army->owner!=side || army->position.x<0 || !(army->flags&1) || (army->flags&0x240)) continue;
        int distance=abs(army->position.x-cursor->x)+abs(army->position.y-cursor->y);
        if (distance==0) distance=9000;
        if (distance<best_distance) {
            chosen=(int16_t)i;
            best_distance=distance;
        }
    }
    if (chosen>=0) *cursor=map->armies[chosen].position;
    return chosen;
}

void w2d_markFlyerProduction(const W2DSavedCitySession *s, W2DComputerPlan *plan)
{
    for (int i=s->game.city_count; i-- > 0;) {
        if (terrain_at(s,s->game.movement_cities[i].position)!=10) continue;
        uint8_t *flags=plan->bytes+0x11e+i;
        *flags&=0xfd;
        for (int slot=4; slot-- > 0;) {
            int type=(int8_t)s->game.cities[i].bytes[22+slot];
            if (type>=0 && s->player->attributes[type][0]) {
                *flags|=2;
                break;
            }
        }
    }
}

int16_t w2d_findNearbyNeutralCities(const W2DSavedCitySession *s, int16_t origin, uint8_t nearby[6], uint8_t distances[6])
{
    const W2DSavedPlayer *player=s->player;
    const W2DComputerPlan *plan=player->plans+s->world.side;
    const uint8_t *routes=player->city_routes+6*origin;
    int16_t total=0;
    for (int i=0; i<6; ++i) {
        if (nearby) nearby[i]=255;
        if (distances) distances[i]=0;
        int city=routes[i];
        if (city==255 || city==w2d_savedWord(plan->bytes+0x46)) continue;
        if (terrain_at(s,s->game.movement_cities[city].position)!=10 || s->game.cities[city].bytes[21]!=15) continue;
        if (total && i>=2 && routes[600+i]>=20) continue;
        if (nearby) nearby[i]=(uint8_t)city;
        if (distances) distances[i]=routes[600+i];
        ++total;
    }
    return total;
}

/* On the path with no active assault groups the production pass still evaluates
   the strongest eight cities and clears the previous special-production marks. */
void w2d_rateComputerProduction(W2DSavedCitySession *s, int active_assault)
{
    int best[8]={0};
    int side=s->world.side;
    uint8_t *plan=s->player->plans[side].bytes;
    int cities=w2d_savedWord(plan+2);
    int advantage=w2d_savedWord(s->player->state+0xf0+2*side);
    memset(plan+0x3a,0,8);
    for (int i=s->game.city_count; i-- > 0;) {
        const W2DCityRecord *city=s->game.cities+i;
        if (city->bytes[21]!=side) continue;
        plan[0x11e+i]&=0x37;
        if (plan[0x56+i]==7) {
            if (!active_assault) plan[0x56+i]=8;
            continue;
        }
        int type=w2d_bestCityProductionType(city,3,s->player->attributes,advantage);
        if (type<0) continue;
        int slot=w2d_findCityProductionSlot(city,(int16_t)type);
        int score=(int8_t)city->bytes[30+slot]+(s->player->attributes[type][5]==1 ? 2 : 0);
        if ((cities>=9 && score<4) || (cities>=5 && score<3)) continue;
        int lowest=0;
        for (int j=1; j<8; ++j) if (best[j]<best[lowest]) lowest=j;
        if (score>best[lowest]) best[lowest]=score;
    }
    int threshold=4;
    for (int j=0; j<8; ++j) if (best[j] && best[j]<threshold) threshold=best[j];
    plan[0x3a]=(uint8_t)threshold;

    int groups=w2d_savedWord(plan+0x24a), active=0;
    for (int i=0; i<groups; ++i)
        if (w2d_savedWord(plan+0x24c+0x5c*i)) ++active;
    if (active<2) return;
    uint8_t eligible[100]={0};
    int fast_types=0, fast_cities=0, very_fast_cities=0, flying_cities=0;
    for (int i=s->game.city_count; i-- > 0;) {
        const uint8_t *city=s->game.cities[i].bytes;
        int posture=plan[0x56+i];
        if (city[21]!=side || (posture!=5 && posture!=6 && posture!=8)) continue;
        int rally=0;
        for (int g=0; g<groups; ++g) {
            const uint8_t *record=plan+0x24c+0x5c*g;
            if (w2d_savedWord(record) && w2d_savedWord(record+4)==i) rally=1;
        }
        if (rally) continue;
        eligible[i]=1;
        if (active!=4 || !(plan[0x11e+i]&2)) continue;
        for (int slot=3; slot>=0; --slot) {
            int type=(int8_t)city[22+slot];
            if (type<0 || (int8_t)city[30+slot]<=4 || !s->player->attributes[type][0]) continue;
            plan[0x11e+i]|=0x40;
            ++flying_cities;
            break;
        }
    }
    write_word(plan+0x3c,(unsigned)flying_cities);
    int extra_flying=flying_cities<4 ? flying_cities : flying_cities-4;
    for (int i=s->game.city_count; i-- > 0 && active>=3;) {
        if (!eligible[i]) continue;
        if (plan[0x11e+i]&0x40) {
            if (!extra_flying) continue;
            --extra_flying;
            plan[0x11e+i]&=0xbf;
        }
        const uint8_t *city=s->game.cities[i].bytes;
        for (int slot=3; slot>=0; --slot) {
            int type=(int8_t)city[22+slot];
            if (type<0 || ((int8_t)city[30+slot]<threshold && s->player->attributes[type][5]!=1) ||
                (int8_t)city[34+slot]<16) continue;
            plan[0x11e+i]|=0x80;
            ++very_fast_cities;
            break;
        }
    }
    write_word(plan+0x3e,(unsigned)very_fast_cities);
    int extra_very_fast=very_fast_cities<4 ? very_fast_cities : very_fast_cities-4;
    for (int i=s->game.city_count; i-- > 0;) {
        if (!eligible[i] || (plan[0x11e+i]&0x40)) continue;
        if (plan[0x11e+i]&0x80) {
            if (!extra_very_fast) continue;
            --extra_very_fast;
            plan[0x11e+i]&=0x7f;
        }
        const uint8_t *city=s->game.cities[i].bytes;
        for (int slot=3; slot>=0; --slot) {
            int type=(int8_t)city[22+slot];
            if (type<0 || ((int8_t)city[30+slot]<threshold && s->player->attributes[type][5]!=1) ||
                (int8_t)city[34+slot]<12) continue;
            ++fast_types;
            if (very_fast_cities<=7 || (int8_t)city[34+slot]>=16) plan[0x11e+i]|=8;
        }
        if (plan[0x11e+i]&8) ++fast_cities;
    }
    write_word(plan+0x40,(unsigned)fast_cities);
    int surplus=fast_cities<4 ? fast_cities : fast_cities-4;
    for (int i=s->game.city_count; i-- > 0 && surplus>0;)
        if (s->game.cities[i].bytes[21]==side && (plan[0x11e+i]&0xc8)==8) {
            plan[0x11e+i]&=0xf7;
            --surplus;
        }
    if (w2d_savedWord(plan+0x24c)) write_word(plan+0x2a4,fast_types>7 ? 12u : 8u);
    if (w2d_savedWord(plan+0x2a8)) {
        write_word(plan+0x300,fast_cities>=4 ? 12u : 8u);
        plan[0x302]=(plan[0x302]&0xef)|(fast_cities>=4 ? 0x10 : 0);
    }
    if (w2d_savedWord(plan+0x304)) {
        write_word(plan+0x35c,very_fast_cities>=4 ? 16u : 8u);
        plan[0x35e]=(plan[0x35e]&0xf7)|(very_fast_cities>=4 ? 8 : 0);
    }
    if (w2d_savedWord(plan+0x360)) {
        write_word(plan+0x3b8,flying_cities>=4 ? 12u : 8u);
        plan[0x3ba]=(plan[0x3ba]&0xdf)|(flying_cities>=4 ? 0x20 : 0);
    }
}

int w2d_cityApproachCost(const W2DMovementFrame *frame,W2DPoint at)
{
    static const uint8_t perimeter[]={0,2,2,4,4,4,6,6,6,0,0,0};
    int best=100;
    for (unsigned i=0;i<sizeof(perimeter);++i) {
        if (!w2d_lordsCurmv0(&at.x,&at.y,perimeter[i])) break;
        int32_t cost=frame->weights[at.x][at.y];
        if (cost<0) cost= -cost;
        if (cost<best) best=(int)cost;
    }
    return best;
}

static int rescue_field_army(W2DSavedCitySession *s,int id)
{
    W2DSavedPlayer *p=s->player;
    W2DArmy *a=s->map.armies+id;
    int side=s->world.side;
    const uint8_t *plan=p->plans[side].bytes;
    int radius=(a->bytes8to11[0]/2)*10;
    for (int i=0;i<s->game.city_count;++i) {
        W2DPoint pos=s->game.movement_cities[i].position;
        if (s->game.cities[i].bytes[21]!=side || terrain_at(s,pos)!=10) continue;
        int range=10+w2d_lordsDistance(a->position.x,a->position.y,pos.x,pos.y);
        if (range<radius) radius=range;
    }
    memset(s->map.group,0,sizeof(s->map.group));
    W2DArmy *troops[8];
    int count=0;
    for (int i=s->map.army_count; i-- > 0 && count<8;) {
        W2DArmy *army=s->map.armies+i;
        if (army->owner==side && army->movement>=8 && army->position.x==a->position.x && army->position.y==a->position.y)
            troops[count++]=army;
    }
    if (!count) return 0;
    memcpy(s->map.group,troops,(size_t)count*sizeof(*troops));
    s->map.selected=troops[0];
    w2d_prepareGroupMovement(s,count);
    w2d_scanThisArmyLoc(s->map.finder,(int16_t)radius,a->position.x,a->position.y,p->orders.status,p->orders.bonus);
    if (!s->map.finder->frame) return 0;
    int best[2]={1000,1000}, city[2]={-1,-1};
    uint32_t seed=p->seed;
    for (int i=s->game.city_count;i-- >0;) {
        W2DPoint at=s->game.movement_cities[i].position;
        if ((plan[0x11e+i]&1) || i==w2d_savedWord(plan+0x46) || terrain_at(s,at)!=10) continue;
        int cost=w2d_cityApproachCost(s->map.finder->frame,at);
        if (cost>=100) continue;
        int owner=s->game.cities[i].bytes[21], fallback=0;
        if (owner==side) cost+=plan[0x56+i]==7 ? 10 : 30;
        else {
            int odds=w2d_predictCityVictory(&p->orders,&s->game,at,w2d_savedWord(plan+0x20),w2d_savedWord(p->state+0x126),NULL,&seed);
            if (odds<0) return 0;
            if (odds<=74) continue;
            fallback=owner!=15 && (p->orders.relations[8*side+owner]&3)!=2;
        }
        if (cost<best[fallback]) { best[fallback]=cost; city[fallback]=i; }
    }
    int dest=city[0]>=0 ? city[0] : city[1];
    if (dest<0) return 0;
    p->seed=seed;
    int first_group=1;
    for (int i=0; i<count; ++i)
        if (troops[i]->type==28) first_group=2;
    return w2d_orderGarrisonAssault(s,troops,count,dest,first_group);
}

int w2d_recoverIdleArmyGroups(W2DSavedCitySession *s)
{
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *army=s->map.armies+i;
        if (army->owner!=s->world.side || army->position.x<0 ||
            army->movement<(int8_t)army->byte6+2 || terrain_at(s,army->position)==10) continue;
        army->flags&=0xff5f;
        army->bytes14to17[0]&=0xf0;
        army->order.x=army->order.y=-1;
        if (!rescue_field_army(s,i)) return 0;
    }
    return 1;
}

static int has_late_hero_site(const W2DSavedCitySession *s, const W2DArmy *hero)
{
    const W2DSavedPlayer *p=s->player;
    for (int site=s->map.ruin_count; site-- > 0;) {
        W2DPoint at=s->map.ruins[site].position;
        unsigned tile=2u*(112u*at.y+at.x)+1;
        if (terrain_at(s,at)!=11 || p->state[0x829+31*site]==1 || (s->map.tiles[tile]&64) ||
            w2d_lordsDistance(hero->position.x,hero->position.y,at.x,at.y)>=40)
            continue;
        int guarded=0, nearby=0;
        for (int i=s->map.army_count; i-- > 0;) {
            const W2DArmy *other=s->map.armies+i;
            if (other!=hero && other->type==28 && other->owner==s->world.side &&
                (other->bytes14to17[0]&15)==3 && (other->bytes14to17[1]>>1)==site)
                guarded=1;
        }
        if (guarded) continue;
        for (int y=at.y-1; y<=at.y+1; ++y)
            for (int x=at.x-1; x<=at.x+1; ++x)
                if (x>=0 && x<112 && y>=0 && y<156 && (p->roads[112u*y+x]&32)) nearby=1;
        if (nearby) return 1;
    }
    return 0;
}

int w2d_redeployCityHeroes(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    uint8_t *plan=p->plans[side].bytes;
    for (int city=s->game.city_count; city-- > 0;) {
        if (s->game.cities[city].bytes[21]!=side || !(plan[0x11e+city]&0x20) || plan[0x56+city]==7)
            continue;
        W2DPoint at=s->game.movement_cities[city].position;
        W2DArmy *party[8]={0};
        for (int i=s->map.army_count; i-- > 0;) {
            W2DArmy *army=s->map.armies+i;
            if (army->owner!=side || (army->bytes14to17[0]&0x7f) ||
                army->position.x!=at.x+1 || army->position.y!=at.y)
                continue;
            if (army->type==28 && !party[0]) party[0]=army;
            if (army->type>=0 && army->type<28 && p->attributes[army->type][0] && !party[1]) party[1]=army;
        }
        if (!party[0]) continue;
        if (!party[1]) {
            if (!w2d_cityProductionUnderway(s->game.cities+city)) plan[0x56+city]=13;
            continue;
        }
        if (has_late_hero_site(s,party[0])) return 0;
        int destination=-1, best=-1;
        for (int i=s->game.city_count; i-- > 0;) {
            if (s->game.cities[i].bytes[21]!=side) continue;
            W2DPoint goal=s->game.movement_cities[i].position;
            int range=w2d_lordsDistance(at.x+1,at.y,goal.x,goal.y);
            if (plan[0x56+i]==7) range-=80;
            int score=range<15 ? 115-range : range<40 ? 40-range : -1;
            if (score>best) {
                best=score;
                destination=i;
            }
        }
        if (destination>=0) {
            W2DPoint goal=s->game.movement_cities[destination].position;
            if (w2d_lordsDistance(at.x+1,at.y,goal.x,goal.y)>2 &&
                !w2d_orderGarrisonAssault(s,party,2,destination,2)) return 0;
        }
    }
    return 1;
}

static int16_t retarget_friendly_standing_order(W2DSavedCitySession *s, W2DArmy *army, int16_t city)
{
    W2DPoint from=army->position;
    int16_t origin=w2d_getCityAt(s->game.movement_cities,s->game.city_count,from.x,from.y);
    uint8_t nearby[6];
    if (origin<0 || !w2d_findNearbyNeutralCities(s,origin,nearby,NULL))
        w2d_findNearbyNeutralCities(s,city,nearby,NULL);
    const uint8_t *plan=s->player->plans[s->world.side].bytes;
    int16_t target=-1;
    int best_distance=1000;
    for (int i=6; i-- > 0;) {
        int16_t candidate=nearby[i];
        if (candidate==255 || (plan[0x11e+candidate]&1)) continue;
        W2DPoint at=s->game.movement_cities[candidate].position;
        int distance=w2d_lordsDistance(from.x,from.y,at.x,at.y);
        if (distance<best_distance) {
            best_distance=distance;
            target=candidate;
        }
    }
    if (target>=0) {
        army->bytes14to17[1]=(army->bytes14to17[1]&1)|(uint8_t)(target<<1);
        army->order=w2d_nearestCityCorner(from,s->game.movement_cities[target].position);
        return target;
    }
    army->order=s->game.movement_cities[city].position;
    ++army->order.x;
    ++army->order.y;
    return city;
}

int w2d_processStandingArmyOrders(W2DSavedCitySession *s)
{
    W2DSavedPlayer *player=s->player;
    if (!player || player->turn_dialog!=W2D_COMPUTER_HERO_ORDERED) return 0;
    int16_t side=s->world.side;
    W2DComputerPlan *plan=player->plans+side;
    /* Other standing missions, grouped field rescues and formation attacks
       need their own planner paths. */
    if (w2d_savedWord(player->state+0x124)) return 0;
    for (int i=0; i<s->map.army_count; ++i) {
        const W2DArmy *army=s->map.armies+i;
        if (army->owner!=side || army->position.x==-1) continue;
        if (army->flags&0x100) return 0;
        if (army->position.x>=0 && (army->flags&1) && !(army->flags&0x40) &&
            army->order.x>=0 && army->movement>=2) {
            int city=army->bytes14to17[1]>>1;
            if ((army->bytes14to17[0]&15)==3 && army->type<28 && city<s->map.ruin_count &&
                army->order.x==s->map.ruins[city].position.x && army->order.y==s->map.ruins[city].position.y)
                continue;
            if ((army->bytes14to17[0]&15)!=1 || city>=s->game.city_count ||
                city==w2d_savedWord(plan->bytes+0x46) ||
                terrain_at(s,s->game.movement_cities[city].position)!=10 ||
                w2d_savedWord(player->state+0x11e)) return 0;
            int owner=s->game.cities[city].bytes[21];
            if ((army->flags&0x80) && !army->bytes14to17[3]) {
                if (owner!=15 && (owner!=side || w2d_savedWord(player->state+0x11a))) return 0;
            } else if ((army->flags&0x80) || !army->bytes14to17[3] || owner>=8 ||
                       (owner!=side && (player->orders.relations[8*side+owner]&3)!=2)) return 0;
            continue;
        }
    }
    if (w2d_savedWord(plan->bytes)) {
        int groups=w2d_savedWord(plan->bytes+0x24a);
        if (groups<0 || groups>4) return 0;
        if (!w2d_advanceExistingAssault(s)) return 0;
    }
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *army=s->map.armies+i;
        if (army->owner!=side || army->position.x==-1) continue;
        army->flags&=0xfdff;
        if (army->movement<2) army->flags|=0x200;
    }
    int16_t army;
    while ((army=w2d_findNextStandingArmy(&s->map,side,&player->standing_cursor))>=0) {
        W2DArmy *unit=s->map.armies+army;
        unit->flags|=0x200;
        if (unit->order.x<0 || unit->movement<2) continue;
        if (!w2d_selectArmyGroup(s,army)) return 0;
        if ((unit->bytes14to17[0]&15)==3) {
            W2DPoint goal=unit->order;
            int result=w2d_orderSelectedArmy(&player->orders,goal.x,goal.y,1);
            W2DArmy *leader=s->map.selected;
            if (leader && leader->position.x==goal.x && leader->position.y==goal.y &&
                (result==0 || result==4)) leader->order.x=leader->order.y=-1;
            else if (result!=2) return 0;
            w2d_finishLocalArmyOrder(&s->map);
            continue;
        }
        int16_t target=unit->bytes14to17[1]>>1;
        if (s->game.cities[target].bytes[21]==side) {
            if (unit->flags&0x80) target=retarget_friendly_standing_order(s,unit,target);
            else {
                unit->order=s->game.movement_cities[target].position;
                ++unit->order.x;
                ++unit->order.y;
            }
        }
        W2DPoint goal=unit->order;
        int result=w2d_orderSelectedArmy(&player->orders,goal.x,goal.y,1);
        if (result==5 && !s->map.water_change) {
            if (w2d_resolveComputerCityEncounter(s,target,goal)<0) return 0;
        } else if ((result==0 || result==2 || result==4) && s->game.cities[target].bytes[21]==side &&
                   unit->position.x==unit->order.x && unit->position.y==unit->order.y) {
            s->map.selected->order.x=s->map.selected->order.y=-1;
        } else if (result!=2) {
            player->turn_dialog=W2D_COMPUTER_MOVE_RESULT;
            return 0;
        }
        w2d_finishLocalArmyOrder(&s->map);
    }
    for (int i=s->map.army_count; i-- > 0;) {
        const W2DArmy *unit=s->map.armies+i;
        if (unit->owner!=side || unit->position.x<0 || unit->movement<(int8_t)unit->byte6 ||
            terrain_at(s,unit->position)==10 || (unit->flags&0x20) || (unit->bytes14to17[0]&15))
            continue;
        if (!rescue_field_army(s,i)) return 0;
    }
    player->turn_dialog=W2D_COMPUTER_STANDING_ORDERS;
    return 1;
}

/* Cities can distribute part of their garrison to the assault corner. */
typedef struct {
    int count, pending, heroes;
    int16_t units[W2D_GARRISON_LIMIT];
} W2DCityGarrison;

static int collect_city_garrison(const W2DSavedCitySession *s, int city, W2DCityGarrison *garrison)
{
    W2DPoint at=s->game.movement_cities[city].position;
    garrison->count=garrison->pending=garrison->heroes=0;
    for (int i=s->map.army_count; i-- > 0;) {
        const W2DArmy *army=s->map.armies+i;
        if (army->position.x<at.x || army->position.x>at.x+1 ||
            army->position.y<at.y || army->position.y>at.y+1) continue;
        int task=army->bytes14to17[0]&15;
        if (garrison->count==W2D_GARRISON_LIMIT || army->owner!=s->world.side || army->type<0 || army->type>=29) return 0;
        if (army->type==28) ++garrison->heroes;
        if (task && (task!=1 || (army->bytes14to17[1]>>1)!=city)) ++garrison->pending;
        garrison->units[garrison->count++]=(int16_t)i;
    }
    return garrison->heroes<=1;
}

static int desired_garrison_size(const W2DSavedCitySession *s, int city)
{
    const W2DSavedPlayer *p=s->player;
    const uint8_t *plan=p->plans[s->world.side].bytes;
    const uint8_t *routes=p->city_routes+6*city;
    int nearby_rivals=0;
    for (int i=0; i<6; ++i) {
        int target=routes[i];
        if (target>=s->game.city_count) continue;
        int owner=s->game.cities[target].bytes[21];
        if (owner>=8 || owner==s->world.side ||
            terrain_at(s,s->game.movement_cities[target].position)!=10) continue;
        int relation=p->orders.relations[8*s->world.side+owner]&3;
        if (relation==2) return 8;
        if (!w2d_savedWord(p->state+0xd0+2*owner) || relation) ++nearby_rivals;
    }
    if (nearby_rivals) return nearby_rivals==1 ? 3 : 4;
    W2DPoint at=s->game.movement_cities[city].position;
    if (w2d_savedWord(plan+2)>20 && w2d_nearestPlayerArmyDistance(s,at,-1)>=20) return 1;
    return 2;
}

static unsigned formation_traits(const W2DSavedPlayer *player, const W2DArmy *army)
{
    if (army->type==28) return 1;
    const uint8_t *unit=player->attributes[army->type];
    unsigned hull=unit[5]==1 ? 8 : unit[5]==2 ? 2 : unit[5]==3 ? 4 : 0;
    return hull|(unit[0] ? 0x10 : 0)|(unit[1] ? 0x20 : 0)|(unit[2] ? 0x40 : 0)|(unit[4] ? 0x80 : 0);
}

static int find_assault_corner(const W2DSavedCitySession *s, int city, const W2DCityGarrison *garrison,
                               int16_t ranked[W2D_GARRISON_LIMIT])
{
    static const uint8_t first_limit[]={0,0,0,0,3,3,4,5,5,6,7,7,7};
    const W2DSavedPlayer *player=s->player;
    const uint8_t *plan=player->plans[s->world.side].bytes;
    int posture=plan[0x56+city], count=garrison->count;
    int limit=count<13 ? first_limit[count] : 8;
    int reserve=3-plan[0xba+city]/3;
    if (reserve>0 && reserve<count && count-limit<reserve) limit=count-reserve;
    int speed=0, flyers=0, flyer_only=0;
    if (posture==7) {
        for (int i=count; i-- > 0;) {
            const W2DArmy *army=s->map.armies+garrison->units[i];
            if (army->type!=28 && player->attributes[army->type][0] && (army->bytes8to11[0]>3 || !flyers)) ++flyers;
        }
        int flying_group=flyers ? flyers+garrison->heroes : 0;
        flyer_only=(flying_group>3 && count<17) || (flying_group>2 && count<9);
        for (int i=4; i-- > 0;) {
            const uint8_t *record=plan+0x24c+0x5c*i;
            if (!w2d_savedWord(record) || w2d_savedWord(record+4)!=city) continue;
            int flags=w2d_savedWord(record+0x5a);
            speed=flags&0x10 ? 12 : flags&8 ? 16 : w2d_savedWord(record+0x58);
            if (flags&0x20) flyer_only=1;
        }
    }
    uint32_t chosen=0;
    unsigned present_traits=0;
    int eligible_count=0;
    for (int n=0; n<count; ++n) {
        int best[2]={-1,-1}, highest[2]={-32767,-32767};
        if (n>=limit) present_traits=0xfff;
        for (int i=count; i-- > 0;) {
            if (chosen&(UINT32_C(1)<<i)) continue;
            const W2DArmy *army=s->map.armies+garrison->units[i];
            unsigned traits=formation_traits(player,army);
            int fast=(int8_t)army->byte6>=speed;
            int eligible=fast && (!flyer_only || (traits&0x11));
            unsigned new_traits=traits&~present_traits;
            int value=(int8_t)army->bytes8to11[0];
            if (new_traits&1) value+=1000;
            else if (fast) {
                if (new_traits&0x10) value+=900;
                else if (!flyer_only) {
                    if (new_traits&2) value+=800;
                    else if (new_traits&4) value+=700;
                    else if (new_traits&0x80) value+=600;
                    else if (new_traits&8) value+=500;
                    else if (new_traits&0x20) value+=400;
                    else if (new_traits&0x40) value+=300;
                }
            }
            if (present_traits&traits&1) value=1;
            if (present_traits&traits&0x80) value=2;
            if (value>highest[eligible]) {
                best[eligible]=i;
                highest[eligible]=value;
            }
        }
        int eligible=best[1]>=0;
        int selected=best[eligible];
        eligible_count+=eligible;
        chosen|=UINT32_C(1)<<selected;
        ranked[n]=garrison->units[selected];
        present_traits|=formation_traits(player,s->map.armies+ranked[n]);
    }
    if (posture==2 || posture==3) return 0;
    return eligible_count<limit ? eligible_count : limit;
}

static int rank_garrison_disband(const W2DSavedPlayer *p, const W2DArmy *army)
{
    int type=army->type;
    int upkeep=p->unit_production_upkeep[type], movement=p->unit_movement[type], price=p->production_costs[type];
    const W2DUnitBonuses *bonuses=p->battle_units+type;
    const uint8_t *attributes=p->attributes[type];
    return (int8_t)army->bytes8to11[0]+(price>399)+(price>799)+(movement>11)+(movement>15)+
           (attributes[0]!=0)+(attributes[1]!=0 || attributes[2]!=0)+
           (bonuses->army[1] || bonuses->army[2] || bonuses->army[3])+(bonuses->army[0]!=0)+
           (bonuses->personal[0]!=0)+2*(bonuses->enemy_penalty!=0)-
           (upkeep>5)-(upkeep>10)-(upkeep>15);
}

static void disband_surplus_garrison(W2DSavedCitySession *s, int city, const W2DCityGarrison *garrison,
                                     int16_t ranked[W2D_GARRISON_LIMIT])
{
    if (garrison->heroes) return;
    W2DSavedPlayer *p=s->player;
    W2DPoint at=s->game.movement_cities[city].position;
    int distance=w2d_nearestPlayerArmyDistance(s,at,-1);
    int reserve=desired_garrison_size(s,city)+4*(distance<10);
    if (reserve>2 && p->income_balance<-50) reserve=reserve>6 ? reserve-4 : 2;
    if (reserve<4) {
        for (int i=0; i<garrison->count; ++i)
            if (p->attributes[s->map.armies[garrison->units[i]].type][4]) reserve=4;
    }
    if (garrison->count<=reserve) return;
    int remaining=garrison->count;
    for (;;) {
        int weakest=-1, score=32767;
        for (int i=garrison->count; i-- > 0;) {
            if (ranked[i]<0) continue;
            W2DArmy *army=s->map.armies+ranked[i];
            if (p->attributes[army->type][4] ||
                (p->income_balance>=0 && army->bytes8to11[0]>=4 && distance<=19)) continue;
            int value=rank_garrison_disband(p,army)+w2d_xDice(&p->seed,1,2,0);
            if (value<score) {
                weakest=i;
                score=value;
            }
        }
        if (remaining<=reserve || weakest<0) break;
        int16_t id=ranked[weakest];
        if (s->production.send) s->production.send(s->production.context,0x12,id);
        w2d_clearArmyRecord(s->map.armies+id);
        ranked[weakest]=-1;
        --remaining;
    }
}

static void arrange_city_garrison(W2DSavedCitySession *s, int city,
                                   const W2DCityGarrison *garrison, int force)
{
    uint8_t *p=s->player->plans[s->world.side].bytes;
    W2DPoint at=s->game.movement_cities[city].position;
    int count=garrison->count;
    int old_count=p[0x182+city];
    p[0x182+city]=(uint8_t)count;
    p[0x11e+city]=(p[0x11e+city]&0xcf)|4;
    for (int i=0; i<count; ++i) {
        W2DArmy *army=&s->map.armies[garrison->units[i]];
        if (s->player->attributes[army->type][4]) p[0x11e+city]|=0x10;
        if ((army->bytes14to17[0]&15)==1 && (army->bytes14to17[1]>>1)==city) {
            army->bytes14to17[0]&=0xf0;
            army->bytes14to17[1]&=1;
        }
    }
    if (garrison->heroes) p[0x11e+city]|=0x20;
    if (garrison->pending>=3 && p[0x56+city]!=7) return;
    unsigned last_tile=2u*((at.y+1)*112u+at.x+1)+1;
    if (!force && !garrison->heroes && count==old_count && s->player->income_exceeds_upkeep &&
        w2d_xDice(&s->player->seed,1,6,-1) && !(s->map.tiles[last_tile]&0x10)) return;
    p[0x1e6+city]=0;
    if (count<2) p[0x56+city]=4;
    else if (p[0x56+city]==4 || p[0x56+city]==5 || p[0x56+city]==8)
        p[0x56+city]=count<desired_garrison_size(s,city) ? 5 : 8;
    int16_t ranked[W2D_GARRISON_LIMIT];
    int first_corner=find_assault_corner(s,city,garrison,ranked);
    int posture=p[0x56+city];
    if (!force && p[0xba+city]>8 && (posture==4 || posture==5 || posture==6 || posture==8))
        disband_surplus_garrison(s,city,garrison,ranked);
    for (int y=at.y; y<=at.y+1; ++y)
        for (int x=at.x; x<=at.x+1; ++x) s->map.tiles[2u*(112u*y+x)+1]&=0xef;
    static const uint8_t dx[]={1,0,0,1}, dy[]={0,0,1,1};
    int corner=first_corner ? 0 : 1, room=first_corner ? first_corner : 8;
    for (int i=0; i<count; ++i) {
        if (ranked[i]<0) continue;
        W2DArmy *army=s->map.armies+ranked[i];
        army->position.x=at.x+dx[corner];
        army->position.y=at.y+dy[corner];
        if (!corner) ++p[0x1e6+city];
        if (!--room) { ++corner; room=8; }
        army->order.x=army->order.y=-1;
        army->bytes14to17[0]&=0x8f;
        army->bytes14to17[2]=(uint8_t)city;
        army->bytes14to17[3]=0;
        army->flags&=0xffbf;
        s->map.tiles[2u*(112u*army->position.y+army->position.x)+1]|=0x10;
    }
}

int w2d_arrangeNewComputerGarrison(W2DSavedCitySession *s, int16_t city)
{
    W2DCityGarrison garrison;
    if (!collect_city_garrison(s,city,&garrison)) return 0;
    arrange_city_garrison(s,city,&garrison,1);
    return 1;
}

int w2d_evaluateComputerCities(W2DSavedCitySession *s)
{
    W2DSavedPlayer *player=s->player;
    if (!player || player->turn_dialog!=W2D_COMPUTER_STANDING_ORDERS || w2d_savedWord(player->state+0x124)) return 0;
    int side=s->world.side;
    W2DComputerPlan *plan=player->plans+side;
    uint8_t *p=plan->bytes;
    W2DCityGarrison garrisons[100];
    for (int i=0; i<s->game.city_count; ++i) {
        if (s->game.cities[i].bytes[21]==side && !(p[0x11e+i]&4)) {
            if (p[0x56+i]>8 || w2d_savedWord(player->state+0x128) ||
                !collect_city_garrison(s,i,&garrisons[i])) return 0;
        }
        for (int j=0; j<4; ++j) {
            int type=(int8_t)s->game.cities[i].bytes[22+j];
            if (type < -1 || type>=29) return 0;
        }
        for (int j=0; j<6; ++j) {
            unsigned index=player->city_routes[6*i+j];
            if (index!=255 && index>=(unsigned)s->game.city_count) return 0;
        }
    }
    w2d_markFlyerProduction(s,plan);
    int counts[4]={0,0,0,0};
    for (int i=s->game.city_count; i-- > 0;) {
        int owner=s->game.cities[i].bytes[21];
        if (terrain_at(s,s->game.movement_cities[i].position)==10) {
            if (owner==side) {
                ++counts[0];
                ++p[0xba+i];
                if (!p[0x56+i]) p[0x56+i]=1;
                continue;
            }
            ++counts[owner==15 ? 2 : 1];
            if (p[0x11e+i]&1) ++counts[3];
        }
        p[0x56+i]=p[0xba+i]=0;
    }
    for (int i=0; i<4; ++i) write_word(p+2*(i+1),(unsigned)counts[i]);
    if (counts[0]) {
        for (int i=s->game.city_count; i-- > 0;) {
            uint8_t *posture=p+0x56+i;
            if (*posture==8 && counts[3] && w2d_savedWord(p+0x24)<5 && (p[0x11e+i]&2)) *posture=11;
            if (*posture==1) *posture=w2d_findNearbyNeutralCities(s,(int16_t)i,NULL,NULL) ? 3 : 5;
        }
        write_word(p,(unsigned)w2d_savedWord(p)+1u);
    }
    for (int i=s->game.city_count; i-- > 0;)
        if (s->game.cities[i].bytes[21]==side && !(p[0x11e+i]&4))
            arrange_city_garrison(s,i,&garrisons[i],0);
    player->turn_dialog=W2D_COMPUTER_NEUTRAL_ORDERS;
    return 1;
}
