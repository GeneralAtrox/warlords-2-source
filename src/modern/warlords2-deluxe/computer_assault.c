#include "computer_assault.h"
#include "computer_cities.h"
#include "computer_neutral.h"
#include "deluxe.h"
#include "scenario_garrison.h"
#include <stdlib.h>
#include <string.h>

static void store_word(uint8_t *out, int value)
{
    out[0]=(uint8_t)value;
    out[1]=(uint8_t)((uint16_t)value>>8);
}

static int capital_owner(const W2DSavedCitySession *s, int side)
{
    const uint8_t *capital=s->player->state+0x193+20*side;
    int city=w2d_getCityAt(s->game.movement_cities,s->game.city_count,
                         w2d_savedWord(capital),w2d_savedWord(capital+2));
    return city<0 ? 15 : s->game.cities[city].bytes[21];
}

static int rank_assault_rivals(W2DSavedCitySession *s)
{
    W2DSavedPlayer *player=s->player;
    const uint8_t *state=player->state;
    int side=s->world.side;
    const uint8_t *plan=player->plans[side].bytes;
    const uint8_t *relations=player->orders.relations+8*side;
    int cities[8]={0}, visible[8]={0}, former[8]={0}, nearby[8]={0}, assigned[8]={0}, dice[8];
    for (int rival=8; rival-- > 0;) dice[rival]=w2d_xDice(&player->seed,1,10,0);
    for (int i=s->game.city_count; i-- > 0;) {
        const uint8_t *city=s->game.cities[i].bytes;
        int owner=city[21];
        if (owner>=8) continue;
        ++cities[owner];
        if (!(plan[0x11e+i]&1)) ++visible[owner];
        if (owner!=side) continue;
        if (city[47]<8) ++former[city[47]];
        const uint8_t *neighbors=player->city_routes+6*i;
        for (int n=0; n<6; ++n) {
            if (neighbors[n]>=s->game.city_count) continue;
            const uint8_t *neighbor=s->game.cities[neighbors[n]].bytes;
            if (neighbor[21]<8 && neighbor[21]!=side && neighbor[47]==side) ++nearby[neighbor[21]];
        }
    }
    int engaged=0;
    for (int rival=0; rival<8; ++rival)
        if (rival!=side && w2d_savedWord(state+0x137+2*rival) && (relations[rival]&12)==8) engaged=1;
    int early_limit=!w2d_savedWord(state+0x128) && s->game.city_count>39 ? 8 : 4;
    int mode=w2d_savedWord(state+0xc0+2*side);
    int temperament=!w2d_savedWord(state+0xd0+2*side) ? 0x18 : mode==2 ? 0x1e : mode==1 ? 0x1a : 0x1c;
    int rating=w2d_savedWord(state+0x10e3+2*side);
    for (int i=0; i<w2d_savedWord(plan+0x24a); ++i) {
        const uint8_t *record=plan+0x24c+0x5c*i;
        if (w2d_savedWord(record)) ++assigned[w2d_savedWord(record+2)];
    }
    int best=-1, highest=0, capital=capital_owner(s,side);
    int rivals=0;
    for (int i=0; i<8; ++i) if (i!=side && cities[i]) ++rivals;
    for (int rival=8; rival-- > 0;) {
        if (rival==side || !visible[rival] || (engaged && !(relations[rival]&12)) ||
            (rivals>1 && cities[rival]/4<assigned[rival])) continue;
        const uint8_t *record=plan+2*rival;
        int attacks=w2d_savedWord(record+0x3dc)+w2d_savedWord(record+0x3fc);
        if (s->turn<early_limit && !attacks) continue;
        int score=dice[rival]+4*former[rival]+6*nearby[rival];
        if (capital_owner(s,rival)==side) score+=15;
        if (capital==rival) score+=20;
        score+=4*w2d_savedWord(record+0x3bc)+w2d_savedWord(record+0x3cc)+w2d_savedWord(record+0x3dc);
        score+=2*(w2d_savedWord(record+0x3ec)+w2d_savedWord(record+0x3fc)+w2d_savedWord(record+0x40c));
        score+=w2d_savedWord(plan+temperament)+abs(rating-w2d_savedWord(state+0x10e3+2*rival))/8;
        score+=abs(cities[side]-cities[rival])/4;
        if (score>highest) {
            best=rival;
            highest=score;
        }
    }
    if (capital>0 && capital<8 && capital!=side) return visible[capital] ? capital : -1;
    return best;
}

static int count_rival_neighbors(const W2DSavedCitySession *s, int city, int rival)
{
    int count=0;
    const uint8_t *neighbors=s->player->city_routes+6*city;
    for (int n=0; n<6; ++n) {
        int id=neighbors[n];
        if (id<s->game.city_count && s->game.cities[id].bytes[21]==rival) ++count;
    }
    return count;
}

static int find_rival_stronghold(W2DSavedCitySession *s, int rival)
{
    int best=-1, neighbors=0;
    for (int city=s->game.city_count; city-- > 0;) {
        if (s->game.cities[city].bytes[21]!=rival) continue;
        int count=1+count_rival_neighbors(s,city,rival);
        if (count>neighbors || (count==neighbors && w2d_xDice(&s->player->seed,1,2,-1))) {
            best=city;
            neighbors=count;
        }
    }
    return best;
}

static void measure_assault_routes(const W2DSavedCitySession *s, int start, int distance[100])
{
    uint8_t visited[100]={0};
    for (int i=0; i<s->game.city_count; ++i) distance[i]=10000;
    distance[start]=0;
    int found;
    do {
        found=0;
        for (int city=s->game.city_count; city-- > 0;) {
            if (visited[city] || distance[city]==10000) continue;
            visited[city]=1;
            found=1;
            const uint8_t *neighbors=s->player->city_routes+6*city;
            int from=distance[city];
            for (int n=6; n-- > 0;) {
                int id=neighbors[n];
                if (id>=s->game.city_count) continue;
                int cost=from+neighbors[600+n];
                if (cost<distance[id]) distance[id]=cost;
            }
        }
    } while (found);
}

static int rank_assault_targets(const W2DSavedCitySession *s, int rival, int distance[100], uint8_t *record)
{
    const uint8_t *plan=s->player->plans[s->world.side].bytes;
    int goals=0;
    for (; goals<6; ++goals) {
        int next=-1, best=10000;
        for (int i=s->game.city_count; i-- > 0;) {
            if (s->game.cities[i].bytes[21]==rival && !(plan[0x11e+i]&1) && distance[i]<best) {
                next=i;
                best=distance[i];
            }
        }
        if (next<0) break;
        store_word(record+0x0e+2*goals,next);
        store_word(record+0x26+2*goals,best);
        distance[next]=10000;
    }
    return goals;
}

static int choose_assault_rally(W2DSavedCitySession *s, int rival, uint8_t *record)
{
    int stronghold=find_rival_stronghold(s,rival);
    if (stronghold<0) return -1;
    const uint8_t *plan=s->player->plans[s->world.side].bytes;
    int distance[100], rally=-1, best=10000;
    measure_assault_routes(s,stronghold,distance);
    for (int i=s->game.city_count; i-- > 0;) {
        int posture=plan[0x56+i];
        if (s->game.cities[i].bytes[21]!=s->world.side ||
            (posture!=4 && posture!=5 && posture!=6 && posture!=8 && posture!=14)) continue;
        if (distance[i]<best) {
            rally=i;
            best=distance[i];
        }
    }
    if (rally<0) {
        if (plan[0x11e+stronghold]&1) return -1;
        W2DPoint goal=s->game.movement_cities[stronghold].position;
        for (int i=s->game.city_count; i-- > 0;) {
            int posture=plan[0x56+i];
            if (s->game.cities[i].bytes[21]!=s->world.side ||
                (posture!=4 && posture!=5 && posture!=6 && posture!=8 && posture!=14)) continue;
            W2DPoint at=s->game.movement_cities[i].position;
            int cost=w2d_lordsDistance(at.x,at.y,goal.x,goal.y);
            if (cost<best) {
                rally=i;
                best=cost;
            }
        }
        if (rally>=0) {
            store_word(record+0x0e,stronghold);
            store_word(record+0x26,100);
        }
        return rally;
    }
    measure_assault_routes(s,rally,distance);
    return rank_assault_targets(s,rival,distance,record) ? rally : -1;
}

static int roll_assault_policy(W2DSavedCitySession *s, const uint8_t *plan)
{
    int side=s->world.side;
    const uint8_t *state=s->player->state;
    int mode=w2d_savedWord(state+0xc0+2*side);
    int bias=w2d_savedWord(plan+2)*w2d_savedWord(plan+0x2c);
    int setting=!w2d_savedWord(state+0xd0+2*side) ? 0x2e : mode==2 ? 0x30 : mode==1 ? 0x32 : 0x34;
    bias+=w2d_savedWord(plan+setting);
    for (int i=0; i<3; ++i) {
        if (i==1 && s->game.gold[side]<100) bias+=w2d_savedWord(plan+0x36);
        int chance=w2d_savedWord(plan+0x26+2*i);
        if (chance && w2d_xDice(&s->player->seed,1,1000,0)<chance+bias) return 1<<i;
    }
    return 0;
}

static int quiet_assault_rally(const W2DSavedCitySession *s, const uint8_t *record)
{
    const W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    const uint8_t *plan=p->plans[side].bytes;
    int rally=w2d_savedWord(record+4), target=w2d_savedWord(record+0x0e);
    int rival=w2d_savedWord(record+2), capital=capital_owner(s,side);
    if (rival<0 || rival>=8 || (capital!=side && capital!=15) || rally<0 || rally>=s->game.city_count ||
        s->game.cities[rally].bytes[21]!=side || target<0 || target>=s->game.city_count ||
        s->game.cities[target].bytes[21]!=rival || target==w2d_savedWord(plan+0x46)) return -1;
    /* The current rally review supports a single goal. */
    for (int i=1; i<6; ++i)
        if (w2d_savedWord(record+0x0e+2*i)>=0) return -1;
    for (int i=4; i<10; ++i)
        if (w2d_savedWord(record+0x3e+2*i)>=0) return -1;
    int rally_neighbor=0, alternative_rally=-1;
    const uint8_t *routes=p->city_routes+6*target;
    for (int i=0; i<6; ++i) {
        int city=routes[i];
        if (city>=s->game.city_count || (plan[0x11e+city]&1)) continue;
        if (s->game.cities[city].bytes[21]==rival) return -1;
        if (city==rally) rally_neighbor=1;
        else if (alternative_rally<0 && s->game.cities[city].bytes[21]==side) {
            int assigned=0;
            for (int g=0; g<w2d_savedWord(plan+0x24a); ++g) {
                const uint8_t *other=plan+0x24c+0x5c*g;
                if (w2d_savedWord(other) && w2d_savedWord(other+4)==city) assigned=1;
            }
            if (!assigned) alternative_rally=city;
        }
    }
    if (!rally_neighbor && alternative_rally>=0) rally=alternative_rally;
    routes=p->city_routes+6*rally;
    for (int i=0; i<6; ++i) {
        int city=routes[i];
        if (city<s->game.city_count && city!=target && !(plan[0x11e+city]&1) &&
            s->game.cities[city].bytes[21]==rival) return -1;
    }
    W2DPoint at=s->game.movement_cities[rally].position;
    int defenders=0;
    for (int i=0; i<s->map.army_count; ++i) {
        const W2DArmy *army=s->map.armies+i;
        if (army->position.x<at.x || army->position.x>at.x+1 ||
            army->position.y<at.y || army->position.y>at.y+1) continue;
        if (army->owner!=side || army->type<0 || army->type>=28 || ++defenders>W2D_GARRISON_LIMIT) return -1;
    }
    return rally;
}

int w2d_refreshAssaultTargets(W2DSavedCitySession *s, uint8_t *record)
{
    const W2DSavedPlayer *p=s->player;
    const uint8_t *plan=p->plans[s->world.side].bytes;
    int rival=w2d_savedWord(record+2), rally=w2d_savedWord(record+4);
    if (rival<0 || rival>=8 || rally<0 || rally>=s->game.city_count) return -1;
    int count=0;
    for (int i=0; i<6; ++i) {
        uint8_t *target=record+0x0e+2*i;
        int city=w2d_savedWord(target);
        if (city==-1) continue;
        if (city<0 || city>=s->game.city_count) return -1;
        if (city==w2d_savedWord(plan+0x46) || s->game.cities[city].bytes[21]!=rival)
            store_word(target,-1);
        else ++count;
    }
    const uint8_t *neighbors=p->city_routes+6*rally;
    for (int i=6; i-- > 0;) {
        int city=neighbors[i];
        if (city>=s->game.city_count || (plan[0x11e+city]&1) ||
            s->game.cities[city].bytes[21]!=rival) continue;
        int slot=0;
        while (slot<6 && w2d_savedWord(record+0x0e+2*slot)!=city) ++slot;
        if (slot<6) continue;
        ++count;
        slot=-1;
        int longest=0;
        for (int j=6; j-- > 0;) {
            if (w2d_savedWord(record+0x0e+2*j)==-1) {
                slot=j;
                longest=-1;
                break;
            }
            int distance=w2d_savedWord(record+0x26+2*j);
            if (distance>longest) { slot=j; longest=distance; }
        }
        int distance=neighbors[600+i];
        if (slot>=0 && (longest<0 || distance<longest)) {
            store_word(record+0x0e+2*slot,city);
            store_word(record+0x26+2*slot,distance);
        }
    }
    return count;
}

static void cancel_assault_plan(W2DComputerPlan *plan, int slot, int city_count)
{
    uint8_t *record=plan->bytes+0x24c+0x5c*slot;
    for (int i=0; i<5; ++i) {
        int city=w2d_savedWord(record+4+2*i);
        if (city>=0 && city<city_count) plan->bytes[0x56+city]=8;
    }
    w2d_resetAssaultPlanSlot(plan,slot);
}

static int rate_assault_city_neighbors(const W2DSavedCitySession *s, int city, int rival)
{
    const uint8_t *route=s->player->city_routes+6*city;
    int weight=0;
    for (int i=0; i<6; ++i) {
        if (route[i]>=s->game.city_count || s->game.cities[route[i]].bytes[21]!=rival) continue;
        int distance=route[600+i];
        weight+=(distance<10)+(distance<20)+(distance<30)+(distance<50);
    }
    return weight;
}

static int settle_assault_conquest(W2DSavedCitySession *s, int formation, int city)
{
    W2DSavedPlayer *p=s->player;
    W2DComputerPlan *strategy=p->plans+s->world.side;
    uint8_t *record=strategy->bytes+0x24c+0x5c*formation;
    int rival=w2d_savedWord(record+2), rally=w2d_savedWord(record+4);
    const uint8_t *capital=p->state+0x193+20*s->world.side;
    W2DPoint at=s->game.movement_cities[city].position;
    int retaken_capital=at.x==w2d_savedWord(capital) && at.y==w2d_savedWord(capital+2);
    if (!retaken_capital && (w2d_savedWord(record+0x5a)&2) && !w2d_sackComputerCity(s,(int16_t)city))
        return 0;
    if (city==rally) return 1;
    if (!w2d_arrangeNewComputerGarrison(s,(int16_t)city)) return 0;
    for (int i=0; i<6; ++i) {
        uint8_t *target=record+0x0e+2*i;
        if (w2d_savedWord(target)==city) { store_word(target,-1); break; }
    }
    int current_neighbors=rate_assault_city_neighbors(s,rally,rival);
    int conquered_neighbors=rate_assault_city_neighbors(s,city,rival);
    if (!current_neighbors && !conquered_neighbors) cancel_assault_plan(strategy,formation,s->game.city_count);
    else {
        int preferred=conquered_neighbors>current_neighbors ? city : rally;
        store_word(record+4,preferred);
        strategy->bytes[0x56+city]=7;
    }
    return 1;
}

static uint8_t *track_rally_assault_commander(W2DSavedCitySession *s, uint8_t *record, W2DArmy *const troops[8], int count)
{
    int slot;
    for (slot=4; slot-- > 0;)
        if (w2d_savedWord(record+0x3e+2*slot)<0) break;
    if (slot<0) return NULL;

    int commander=-1, highest=-1;
    for (int i=count; i-- > 0;) {
        const W2DArmy *army=troops[i];
        int strength=(int8_t)army->bytes8to11[0];
        if (army->type==28 || strength>highest) {
            commander=(int)(army-s->map.armies);
            highest=strength;
        }
        if (army->type==28) break;
    }
    if (commander<0) return NULL;
    uint8_t *entry=record+0x3e+2*slot;
    store_word(entry,commander);
    return entry;
}

static int launch_rally_assault(W2DSavedCitySession *s, uint8_t *record, int formation, int rally)
{
    W2DSavedPlayer *p=s->player;
    const uint8_t *plan=p->plans[s->world.side].bytes;
    W2DPoint at=s->game.movement_cities[rally].position;
    ++at.x;
    W2DArmy *troops[8];
    int count=0;
    for (int i=s->map.army_count; i-- > 0 && count<8;) {
        W2DArmy *army=s->map.armies+i;
        if (army->owner==s->world.side && army->position.x==at.x && army->position.y==at.y)
            troops[count++]=army;
    }
    if (!count) return 1;
    memset(s->map.group,0,sizeof(s->map.group));
    memcpy(s->map.group,troops,(size_t)count*sizeof(*troops));
    s->map.selected=troops[0];
    w2d_prepareGroupMovement(s,count);
    int movement=p->orders.group_points>2 ? p->orders.group_points-2 : 1;
    int best_target=-1, best_score=-1;
    for (int i=0; i<6; ++i) {
        int target=w2d_savedWord(record+0x0e+2*i);
        if (target<0) continue;
        W2DPoint goal=s->game.movement_cities[target].position;
        int odds=w2d_predictCityVictory(&p->orders,&s->game,goal,w2d_savedWord(plan+0x20),
                                       w2d_savedWord(p->state+0x126),p->state,&p->seed);
        if (odds<0) return 0;
        int turns=w2d_savedWord(record+0x26+2*i)/movement+1;
        int score=odds+w2d_xDice(&p->seed,1,4,0)+w2d_savedWord(record+0x32+2*i);
        if (turns<=10) score+=10-turns;
        if (turns==1) score+=100;
        if ((odds>75 || count>7) && score>best_score) {
            best_score=score;
            best_target=target;
        }
    }
    if (best_target<0) return 1;
    uint8_t *entry=track_rally_assault_commander(s,record,troops,count);
    for (int i=0; i<count; ++i)
        troops[i]->bytes14to17[0]=(troops[i]->bytes14to17[0]&0x8f)|(uint8_t)((formation+1)<<4);
    if (!w2d_orderGarrisonAssault(s,troops,count,best_target,1)) return 0;
    if (entry) {
        const W2DArmy *commander=s->map.armies+w2d_savedWord(entry);
        if (commander->owner!=s->world.side || ((commander->bytes14to17[0]>>4)&7)!=formation+1)
            store_word(entry,-1);
    }
    if (s->game.cities[best_target].bytes[21]==s->world.side &&
        !settle_assault_conquest(s,formation,best_target)) return 0;
    return !w2d_savedWord(record) || w2d_arrangeNewComputerGarrison(s,(int16_t)rally);
}

static int advance_assault_company(W2DSavedCitySession *s, uint8_t *record, int formation)
{
    W2DSavedPlayer *p=s->player;
    const uint8_t *plan=p->plans[s->world.side].bytes;
    int rival=w2d_savedWord(record+2);
    for (int slot=4; slot-- > 0;) {
        uint8_t *entry=record+0x3e+2*slot;
        int id=w2d_savedWord(entry);
        if (id<0) continue;
        if (id>=s->map.army_count) return 0;
        const W2DArmy *commander=s->map.armies+id;
        if (commander->owner!=s->world.side || ((commander->bytes14to17[0]>>4)&7)!=formation+1) {
            store_word(entry,-1);
            continue;
        }
        W2DPoint from=commander->position;
        if (from.x<0) return 0;
        W2DArmy *troops[8];
        int count=0;
        for (int i=s->map.army_count; i-- > 0 && count<8;) {
            W2DArmy *army=s->map.armies+i;
            if (army->owner==s->world.side && army->position.x==from.x && army->position.y==from.y &&
                (army->bytes14to17[0]&0x7f)==((formation+1)<<4|1))
                troops[count++]=army;
        }
        if (!count) continue;
        memset(s->map.group,0,sizeof(s->map.group));
        memcpy(s->map.group,troops,(size_t)count*sizeof(*troops));
        s->map.selected=troops[0];
        w2d_prepareGroupMovement(s,count);
        w2d_scanThisArmyLoc(s->map.finder,15,from.x,from.y,p->orders.status,p->orders.bonus);
        const W2DMovementFrame *frame=s->map.finder->frame;
        if (!frame) return 0;

        int target=-1, best_cost=50;
        for (int city=s->game.city_count; city-- > 0;) {
            if (s->game.cities[city].bytes[21]!=rival) continue;
            W2DPoint at=s->game.movement_cities[city].position;
            int cost=w2d_cityApproachCost(frame,at);
            if (cost>=50 || cost>=p->orders.group_points) continue;
            int odds=w2d_predictCityVictory(&p->orders,&s->game,at,w2d_savedWord(plan+0x20),
                                           w2d_savedWord(p->state+0x126),p->state,&p->seed);
            if (odds<0) return 0;
            if (odds>75 && cost<best_cost) {
                best_cost=cost;
                target=city;
            }
        }
        for (int i=0; i<s->map.army_count; ++i) {
            const W2DArmy *army=s->map.armies+i;
            int x=army->position.x, y=army->position.y;
            if (army->owner!=rival || x<0 || x<from.x-15 || x>=from.x+15 ||
                y<from.y-15 || y>=from.y+15) continue;
            unsigned tile=112u*y+x;
            int terrain=s->map.finder->table.tile_classes[s->map.tiles[2u*tile]];
            if (terrain!=2 && terrain!=3 && terrain!=10 && (p->roads[tile]&32)) return 0;
        }
        if (target<0 && (commander->bytes14to17[0]&15)==1) {
            int assigned=commander->bytes14to17[1]>>1;
            if (assigned<s->game.city_count && s->game.cities[assigned].bytes[21]==rival) target=assigned;
        }
        if (target>=0 && !w2d_orderGarrisonAssault(s,troops,count,target,1)) return 0;
        if (commander->owner!=s->world.side || ((commander->bytes14to17[0]>>4)&7)!=formation+1)
            store_word(entry,-1);
        if (target>=0 && s->game.cities[target].bytes[21]==s->world.side) {
            if (!settle_assault_conquest(s,formation,target)) return 0;
            if (!w2d_savedWord(record)) return 1;
        }
    }
    return 1;
}

int w2d_advanceExistingAssault(W2DSavedCitySession *s)
{
    W2DComputerPlan *strategy=s->player->plans+s->world.side;
    uint8_t *plan=strategy->bytes;
    int groups=w2d_savedWord(plan+0x24a), active=0;
    if (groups<0 || groups>4) return 0;
    for (int i=0; i<groups; ++i)
        active+=w2d_savedWord(plan+0x24c+0x5c*i)!=0;
    w2d_rateComputerProduction(s,active>0);
    for (int i=0; i<s->game.city_count; ++i)
        if (s->game.cities[i].bytes[21]==s->world.side && plan[0x56+i]==7) plan[0x56+i]=8;
    for (int i=0; i<groups; ++i) {
        uint8_t *record=plan+0x24c+0x5c*i;
        if (!w2d_savedWord(record)) continue;
        int rally=w2d_savedWord(record+4);
        if (rally<0 || rally>=s->game.city_count) return 0;
        plan[0x56+rally]=7;
        /* An earlier formation may have captured this one's last target. */
        int has_target=w2d_refreshAssaultTargets(s,record);
        if (has_target<0) return 0;
        if (!has_target) {
            cancel_assault_plan(strategy,i,s->game.city_count);
            continue;
        }
        rally=quiet_assault_rally(s,record);
        if (rally<0) return 0;
        store_word(record+4,rally);
        if (!advance_assault_company(s,record,i)) return 0;
        if (!w2d_savedWord(record)) continue;
        rally=w2d_savedWord(record+4);
        if (!w2d_arrangeNewComputerGarrison(s,(int16_t)rally) || !launch_rally_assault(s,record,i,rally)) return 0;
        if (w2d_savedWord(record)) store_word(record,w2d_savedWord(record)+1);
    }
    return 1;
}

int w2d_considerNewAssault(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    W2DComputerPlan *plan=&p->plans[side];
    int limit=w2d_savedWord(plan->bytes+0x24a);
    if (!w2d_savedWord(plan->bytes) || !limit) return 1;
    if (limit<0 || limit>4 || w2d_savedWord(p->state+0x116) ||
        (w2d_savedWord(p->state+0x11c) && w2d_savedWord(plan->bytes+0x38))) return 0;
    int rallies=0;
    for (int i=0; i<s->game.city_count; ++i) {
        int posture=plan->bytes[0x56+i];
        if (s->game.cities[i].bytes[21]==side && (posture==5 || posture==8)) ++rallies;
    }
    int active=0, slot=-1;
    for (int i=limit; i-- > 0;) {
        if (w2d_savedWord(plan->bytes+0x24c+0x5c*i)) ++active;
        else slot=i;
    }
    if (slot<0 || !rallies || (active && rallies<=2)) return 1;

    w2d_resetAssaultPlanSlot(plan,slot);
    int rival=rank_assault_rivals(s);
    if (rival<0) return 1;
    uint8_t *record=plan->bytes+0x24c+0x5c*slot;
    int rally=choose_assault_rally(s,rival,record);
    if (rally<0) {
        w2d_resetAssaultPlanSlot(plan,slot);
        return 1;
    }
    store_word(record,1);
    store_word(record+2,rival);
    store_word(record+4,rally);
    plan->bytes[0x56+rally]=7;
    store_word(record+0x5a,roll_assault_policy(s,plan->bytes));
    p->orders.relations[8*side+rival]=(p->orders.relations[8*side+rival]&0xf3)|8;
    for (int i=0; i<6; ++i) {
        int target=w2d_savedWord(record+0x0e+2*i);
        if (target>=0) store_word(record+0x32+2*i,count_rival_neighbors(s,target,rival));
    }
    store_word(record+0x58,8);
    w2d_rateComputerProduction(s,1);
    return 1;
}

static void select_assault_sources(W2DSavedCitySession *s, uint8_t *record)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    uint8_t *plan=p->plans[side].bytes;
    int groups=w2d_savedWord(plan+0x24a);
    int flags=w2d_savedWord(record+0x5a);
    int strength[4]={0};
    int advantage=w2d_savedWord(p->state+0xf0+2*side);
    int minimum_speed=w2d_savedWord(record+0x58);
    int cities=w2d_savedWord(plan+2);
    int sources[4]={-1,-1,-1,-1};
    for (int i=s->game.city_count; i-- > 0;) {
        W2DCityRecord *city=s->game.cities+i;
        int posture=plan[0x56+i];
        if (city->bytes[21]!=side || (posture!=5 && posture!=8)) continue;
        int rally=0;
        for (int group=0; group<groups; ++group) {
            const uint8_t *other=plan+0x24c+0x5c*group;
            if (w2d_savedWord(other) && w2d_savedWord(other+4)==i) rally=1;
        }
        int city_flags=plan[0x11e+i];
        if (rally || (flags&0x10 && !(city_flags&8)) || (flags&8 && !(city_flags&0x80)) ||
            (flags&0x20 && !(city_flags&0x40)) || (!(flags&0x38) && (city_flags&0xc8))) continue;
        int type=w2d_bestCityProductionType(city,3,p->attributes,advantage);
        if (type<0) continue;
        int slot=w2d_findCityProductionSlot(city,(int16_t)type);
        int raw=(int8_t)city->bytes[30+slot];
        int value=raw+2*(p->attributes[type][5]==1);
        if ((cities>=9 && value<4) || (cities>=5 && value<3) || (int8_t)city->bytes[34+slot]<minimum_speed) continue;
        int weakest=0;
        for (int n=0; n<4; ++n) {
            if (sources[n]<0) {
                weakest=n;
                break;
            }
            if (strength[n]<strength[weakest]) weakest=n;
        }
        if (sources[weakest]<0 || strength[weakest]<=raw) {
            sources[weakest]=i;
            strength[weakest]=raw;
        }
    }
    for (int n=0; n<4; ++n) {
        store_word(record+6+2*n,sources[n]);
        if (sources[n]>=0) plan[0x56+sources[n]]=6;
    }
}

void w2d_assignAssaultProduction(W2DSavedCitySession *s)
{
    uint8_t *plan=s->player->plans[s->world.side].bytes;
    for (int i=0; i<s->game.city_count; ++i) {
        W2DCityRecord *city=s->game.cities+i;
        if (city->bytes[21]!=s->world.side || plan[0x56+i]!=6) continue;
        plan[0x56+i]=8;
        if (w2d_savedWord(city->bytes+49)) {
            store_word(city->bytes+49,0);
            if (s->production.send) s->production.send(s->production.context,0x14,(int16_t)i);
        }
    }
    for (int i=w2d_savedWord(plan+0x24a); i-- > 0;) {
        uint8_t *record=plan+0x24c+0x5c*i;
        if (w2d_savedWord(record)) select_assault_sources(s,record);
    }
}

static void restore_assault_rally(W2DSavedCitySession *s, uint8_t *plan, const uint8_t *record)
{
    int rally=w2d_savedWord(record+4);
    if (rally<0 || s->game.cities[rally].bytes[21]!=s->world.side) return;
    W2DPoint at=s->game.movement_cities[rally].position;
    plan[0x56+rally]=7;
    for (int n=4; n-- > 0;) {
        int source=w2d_savedWord(record+6+2*n);
        if (source<0 || plan[0x56+source]!=6) continue;
        W2DCityRecord *city=s->game.cities+source;
        int underway=w2d_cityProductionUnderway(city);
        store_word(city->bytes+49,underway);
        store_word(city->bytes+51,underway ? at.x : -1);
        store_word(city->bytes+53,underway ? at.y : -1);
        if (s->production.send) s->production.send(s->production.context,0x14,(int16_t)source);
    }
}

void w2d_restoreAssaultRally(W2DSavedCitySession *s)
{
    uint8_t *plan=s->player->plans[s->world.side].bytes;
    for (int i=w2d_savedWord(plan+0x24a); i-- > 0;) {
        const uint8_t *record=plan+0x24c+0x5c*i;
        if (w2d_savedWord(record)) restore_assault_rally(s,plan,record);
    }
}
