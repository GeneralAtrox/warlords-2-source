#include "computer_neutral.h"
#include "computer_assault.h"
#include "computer_cities.h"
#include "computer_site.h"
#include "deluxe.h"
#include "scenario_garrison.h"
#include <stdlib.h>
#include <string.h>

int16_t w2d_nearestPlayerArmyDistance(const W2DSavedCitySession *s, W2DPoint from, int16_t owner)
{
    int16_t nearest=1000;
    int hidden=w2d_savedWord(s->player->state+0x124);
    for (int i=s->map.army_count; i-- > 0;) {
        const W2DArmy *a=s->map.armies+i;
        if (a->owner==15 || (owner==-1 ? a->owner==s->world.side : a->owner!=owner)) continue;
        if (hidden && !w2d_isNearVisibleTile(s->player->roads,a->position.x,a->position.y)) continue;
        int16_t distance=w2d_lordsDistance(from.x,from.y,a->position.x,a->position.y);
        if (distance<nearest) nearest=distance;
    }
    return nearest;
}

W2DPoint w2d_nearestCityCorner(W2DPoint army, W2DPoint city)
{
    if (city.x<army.x) ++city.x;
    if (city.y<army.y) ++city.y;
    return city;
}

int16_t w2d_findUnassignedNeutralCity(const W2DSavedCitySession *s, int16_t city, const uint8_t en_route[100])
{
    uint8_t nearby[6];
    w2d_findNearbyNeutralCities(s,city,nearby,NULL);
    for (int i=6; i-- > 0;) {
        if (nearby[i]!=255 && (int8_t)en_route[nearby[i]]<3) return nearby[i];
    }
    return 255;
}

static int16_t choose_destination(W2DSavedCitySession *s, W2DNeutralOrder *order, int16_t from)
{
    uint8_t nearby[6], distance[6];
    int best=1000, target=-1;
    const W2DComputerPlan *plan=s->player->plans+s->world.side;
    w2d_findNearbyNeutralCities(s,from,nearby,distance);
    for (int i=6; i-- > 0;) {
        int city=nearby[i];
        if (city==255 || (plan->bytes[0x11e+city]&1) || (int8_t)order->en_route[city]>=3) continue;
        int score=distance[i]+10*(int8_t)order->en_route[city]+w2d_xDice(&s->player->seed,1,10,0);
        if (distance[i]>=41) score+=10;
        if (distance[i]>=51) score+=30;
        if (score<best) { best=score; target=city; }
    }
    return (int16_t)target;
}

static int move_to_neutral(W2DSavedCitySession *s, W2DNeutralOrder *order, int16_t city)
{
    W2DSavedPlayer *p=s->player;
    int target=choose_destination(s,order,city);
    if (target<0) return 0;
    order->target=(int16_t)target;
    ++order->en_route[target];
    W2DArmy *a=s->map.armies+order->army;
    memset(s->map.group,0,sizeof(s->map.group));
    s->map.group[0]=s->map.selected=a;
    a->bytes14to17[0]=(a->bytes14to17[0]&0xf0)|1;
    a->bytes14to17[1]=(a->bytes14to17[1]&1)|(uint8_t)(target<<1);
    a->bytes14to17[3]=0;
    a->flags=(a->flags&0xff5f)|0x80;
    a->order=w2d_nearestCityCorner(a->position,s->game.movement_cities[target].position);
    w2d_prepareGroupMovement(s,1);
    int result=w2d_orderSelectedArmy(&p->orders,a->order.x,a->order.y,1);
    if (result==5 && !s->map.water_change) p->turn_dialog=W2D_COMPUTER_NEUTRAL_BATTLE;
    else if (result==2 || (result==0 && a->movement<2)) {
        if (result==0) a->order.x=a->order.y=-1;
        w2d_finishLocalArmyOrder(&s->map);
        p->turn_dialog=W2D_COMPUTER_NEUTRAL_MOVED;
    }
    else p->turn_dialog=W2D_COMPUTER_MOVE_RESULT;
    return 1;
}

static void update_neutral_posture(W2DSavedCitySession *s, const W2DNeutralOrder *order, int city)
{
    uint8_t *plan=s->player->plans[s->world.side].bytes;
    plan[0x56+city]=w2d_findUnassignedNeutralCity(s,(int16_t)city,order->en_route)==255 ? 4 : 3;
}

static int dispatch_neutral_candidate(W2DSavedCitySession *s, W2DNeutralOrder *order)
{
    while (order->candidate_count) {
        int best=-1, speed=0;
        for (int i=order->candidate_count; i-- > 0;) {
            int next_speed=(int8_t)s->map.armies[order->candidates[i]].byte6;
            if (next_speed>speed) {
                best=i;
                speed=next_speed;
            }
        }
        if (best<0) break;
        order->army=order->candidates[best];
        --order->candidate_count;
        for (int i=best; i<order->candidate_count; ++i)
            order->candidates[i]=order->candidates[i+1];
        if (move_to_neutral(s,order,order->origin)) return 1;
    }
    return 0;
}

static int next_neutral_dispatch(W2DSavedCitySession *s, W2DNeutralOrder *order, int start, int new_cities)
{
    int side=s->world.side;
    W2DComputerPlan *plan=s->player->plans+side;
    int extra=0;
    for (int i=0; i<8; ++i) extra+=w2d_savedWord(plan->bytes+0x40c+2*i);
    for (int i=start; i-- > 0;) {
        if (s->game.cities[i].bytes[21]!=side) continue;
        int posture=plan->bytes[0x56+i];
        if (new_cities && posture!=1) continue;
        if (posture==1) {
            if (!w2d_arrangeNewComputerGarrison(s,(int16_t)i)) return -1;
            plan->bytes[0x56+i]=3;
        } else if (posture<3 || posture>8) return -1;
        if (!w2d_findNearbyNeutralCities(s,(int16_t)i,NULL,NULL)) {
            if (posture==3 || posture==1) plan->bytes[0x56+i]=4;
            if (posture==5 && s->turn<6) return -1;
            continue;
        }
        W2DPoint at=s->game.movement_cities[i].position;
        int distance=w2d_nearestPlayerArmyDistance(s,at,-1);
        int reserve=(distance<5 ? 2 : 0)+(distance<15)+(w2d_savedWord(plan->bytes+0x48) ? 2 : 0);
        reserve+=extra<2 ? extra : 2;
        order->candidate_count=0;
        order->origin=(int16_t)i;
        for (int j=s->map.army_count; j-- > 0;) {
            W2DArmy *a=s->map.armies+j;
            if (a->owner!=side || (a->bytes14to17[0]&0x7f) || (a->flags&0x40) ||
                a->position.x!=at.x || a->position.y!=at.y) continue;
            if (reserve) { --reserve; continue; }
            if (a->type<0 || a->type>=28) return -1;
            order->candidates[order->candidate_count++]=(int16_t)j;
            if (order->candidate_count==8) break;
        }
        if (dispatch_neutral_candidate(s,order)) return 1;
        update_neutral_posture(s,order,i);
    }
    return 0;
}

int w2d_beginNeutralCityOrder(W2DSavedCitySession *s, W2DNeutralOrder *order)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_NEUTRAL_ORDERS ||
        w2d_savedWord(p->state+0x11a) || w2d_savedWord(p->state+0x124)) return 0;
    int side=s->world.side;
    memset(order,0,sizeof(*order));
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *a=s->map.armies+i;
        int destination=a->bytes14to17[1]>>1;
        if (a->owner==side && (a->bytes14to17[0]&15)==1 && destination<s->game.city_count)
            ++order->en_route[destination];
    }
    int result=next_neutral_dispatch(s,order,s->game.city_count,0);
    if (result<0) return 0;
    if (result>0) return 1;
    p->turn_dialog=W2D_COMPUTER_POST_NEUTRAL;
    return 2;
}

static int resolve_computer_city_battle(W2DSavedCitySession *s, int target)
{
    W2DSavedPlayer *p=s->player;
    int defender=s->game.cities[target].bytes[21];
    W2DBattle *battle=&p->last_battle;
    W2DFieldRoster roster;
    memset(battle,0,sizeof(*battle));
    memset(&roster,0,sizeof(roster));
    battle->seed=p->seed;
    battle->large_dice=w2d_savedWord(p->state+0x126);
    battle->tutorial=w2d_savedWord(p->state+0x12e);
    s->game.game_turn=s->turn;
    s->game.bonus_cap=w2d_savedWord(p->state+0x112);
    int won=w2d_resolveNeutralArmyBattle(&p->orders,battle,&roster,&s->game,p->state,p->plans);
    if (won<0) return -1;
    p->seed=battle->seed;
    w2d_rebuildOccupancy(&s->production);
    if (won) {
        w2d_setTerrain(s->map.finder,s->world.side,1);
        if (defender==15) p->plans[s->world.side].bytes[0x56+target]=1;
        else for (int side=0; side<8; ++side) {
            uint16_t gold=(uint16_t)s->game.gold[side];
            p->state[0x185+20*side]=(uint8_t)gold;
            p->state[0x186+20*side]=(uint8_t)(gold>>8);
        }
    }
    for (int i=0; i<p->orders.group_count; ++i) {
        W2DArmy *army=s->map.group[i];
        army->bytes14to17[0]&=0xf0;
        army->bytes14to17[1]&=1;
    }
    return won;
}

int w2d_fightNeutralCity(W2DSavedCitySession *s, const W2DNeutralOrder *order)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_NEUTRAL_BATTLE || s->game.cities[order->target].bytes[21]!=15 ||
        w2d_savedWord(p->state+0x11e)) return -1;
    int won=resolve_computer_city_battle(s,order->target);
    if (won>=0) p->turn_dialog=W2D_COMPUTER_NEUTRAL_RESULT;
    return won;
}

int w2d_continueNeutralOrder(W2DSavedCitySession *s, W2DNeutralOrder *order)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_NEUTRAL_RESULT) return 0;
    w2d_finishLocalArmyOrder(&s->map);
    int16_t captured=order->target, side=s->world.side;
    if (s->game.cities[captured].bytes[21]==side && !w2d_savedWord(p->plans[side].bytes+0x48) &&
        w2d_nearestPlayerArmyDistance(s,s->game.movement_cities[captured].position,-1)>=10) {
        if (move_to_neutral(s,order,captured)) return 1;
    }
    p->turn_dialog=W2D_COMPUTER_NEUTRAL_MOVED;
    return 1;
}

int w2d_finishNeutralCityOrders(W2DSavedCitySession *s, const W2DNeutralOrder *order)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_NEUTRAL_MOVED) return 0;
    W2DNeutralOrder pending=*order;
    int new_cities=0;
    for (;;) {
        int next=dispatch_neutral_candidate(s,&pending);
        if (!next) {
            update_neutral_posture(s,&pending,pending.origin);
            next=next_neutral_dispatch(s,&pending,pending.origin,new_cities);
            if (!next) {
                new_cities=1;
                next=next_neutral_dispatch(s,&pending,s->game.city_count,1);
            }
        }
        if (next<0) return 0;
        if (!next) break;
        while (p->turn_dialog==W2D_COMPUTER_NEUTRAL_BATTLE) {
            if (w2d_fightNeutralCity(s,&pending)<0 || !w2d_continueNeutralOrder(s,&pending)) return 0;
        }
        if (p->turn_dialog!=W2D_COMPUTER_NEUTRAL_MOVED) return 0;
    }
    p->turn_dialog=W2D_COMPUTER_POST_NEUTRAL;
    return 1;
}

int w2d_cityProductionUnderway(const W2DCityRecord *city)
{
    if (!city->bytes[45]) return 0;
    int slot=w2d_findCityProductionSlot(city,(int8_t)city->bytes[44]);
    return city->bytes[45]!=city->bytes[26+slot];
}

static int choose_production_purchase(W2DSavedPlayer *p)
{
    int expensive=w2d_xDice(&p->seed,1,10,0)>7;
    int budget=expensive ? 1500 : 800;
    int strength=expensive ? 5 : 4;
    int best=-1, best_score=0;
    for (int attempt=0; attempt<5 && best<0; ++attempt) {
        for (int type=0; type<28; ++type) {
            int cost=p->production_costs[type];
            if (type==5 || p->attributes[type][4] || cost<=0 || cost>budget) continue;
            const W2DUnitBonuses *unit=p->battle_units+type;
            const uint8_t *traits=p->attributes[type];
            int score=p->unit_strength[type]-p->unit_training_turns[type];
            if (p->unit_strength[type]>=strength) {
                int move=p->unit_movement[type];
                score+=(cost<=budget-200)+(cost<=budget-400)+(move>11)+(move>15);
                score+=(traits[0]!=0)+(traits[1] || traits[2]);
                score+=(unit->army[1] || unit->army[2] || unit->army[3])+(unit->army[0]!=0);
                score+=(unit->personal[0]!=0)+2*(unit->enemy_penalty!=0);
            }
            if (score>1) score+=w2d_xDice(&p->seed,1,(int16_t)(2*score),0);
            if (score>best_score || (score==best_score && w2d_xDice(&p->seed,1,2,-1))) {
                best_score=score;
                best=type;
            }
        }
        budget+=500;
        if (strength>1) --strength;
    }
    return best;
}

static int choose_production_city(const W2DSavedCitySession *s, int type, int advantage)
{
    const W2DSavedPlayer *p=s->player;
    const uint8_t *plan=p->plans[s->world.side].bytes;
    int best=-1, best_weight=-1;
    for (int i=s->game.city_count; i-- > 0;) {
        const W2DCityRecord *city=s->game.cities+i;
        if (city->bytes[21]!=s->world.side || plan[0x56+i]==2 || plan[0xba+i]<=best_weight) continue;
        if (memchr(city->bytes+22,type,4)) continue;
        int best_type=w2d_bestCityProductionType(city,3,p->attributes,advantage);
        if (best_type>=0) {
            int slot=w2d_findCityProductionSlot(city,(int16_t)best_type);
            int strength=(int8_t)city->bytes[30+slot]+2*(p->attributes[best_type][5]==1);
            int cities=w2d_savedWord(plan+2);
            if ((cities<9 || strength>3) && (cities<5 || strength>2)) continue;
        }
        best=i;
        best_weight=plan[0xba+i];
    }
    return best;
}

static void buy_computer_production(W2DSavedCitySession *s, int advantage)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    uint8_t *plan=p->plans[side].bytes;
    if (!w2d_savedWord(plan+0xe) || s->game.gold[side]<400) return;
    int type=choose_production_purchase(p);
    plan[0x10]=(uint8_t)type;
    plan[0x11]=type<0 ? 255 : 0;
    if (type<0 || p->unit_strength[type]<3 || s->game.gold[side]<p->production_costs[type]+100) return;
    int id=choose_production_city(s,type,advantage);
    if (id<0) return;

    uint8_t *city=s->game.cities[id].bytes;
    int slot=0, worst=-1, worst_strength=10;
    for (; slot<4 && (int8_t)city[22+slot]>=0; ++slot) {
        int current=city[22+slot];
        int strength=(int8_t)city[30+slot]+2*(p->attributes[current][5]==1);
        if (strength<worst_strength) { worst=slot; worst_strength=strength; }
    }
    if (slot==4) slot=worst;
    if (slot<0) return;
    city[22+slot]=(uint8_t)type;
    city[26+slot]=(uint8_t)p->unit_training_turns[type];
    city[30+slot]=p->unit_strength[type];
    city[34+slot]=p->unit_movement[type];
    city[38+slot]=(uint8_t)p->unit_production_upkeep[type];

    int count=0;
    while (count<4 && (int8_t)city[22+count]>=0) ++count;
    for (int i=1; i<count; ++i) {
        for (int j=i; j>0 && abs(p->production_costs[city[22+j]])<abs(p->production_costs[city[21+j]]); --j) {
            for (int field=22; field<=38; field+=4) {
                uint8_t previous=city[field+j-1];
                city[field+j-1]=city[field+j];
                city[field+j]=previous;
            }
        }
    }
    city[20]=count<3 ? 1 : 2;
    s->game.gold[side]-=p->production_costs[type];
    uint8_t *gold=p->state+0x185+20*side;
    gold[0]=(uint8_t)s->game.gold[side];
    gold[1]=(uint8_t)((uint16_t)s->game.gold[side]>>8);
    unsigned purchases=(uint16_t)w2d_savedWord(plan+0x16)+1u;
    plan[0x16]=(uint8_t)purchases;
    plan[0x17]=(uint8_t)(purchases>>8);
    plan[0x56+id]=5;
    city[45]=city[49]=city[50]=0;
    if (s->production.send) s->production.send(s->production.context,0x14,(int16_t)id);
}

static int decide_computer_city_capture(W2DSavedCitySession *s, int target, int defender)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    const uint8_t *plan=p->plans[side].bytes;
    if (defender>=8 || !s->levels[side] || s->levels[defender] ||
        !w2d_savedWord(plan+0x42) || s->turn>9 || target==w2d_savedWord(plan+0x46)) return 1;
    int amount=w2d_findSackAmount(&s->world,(int16_t)target);
    if (amount<200) {
        int nearby=0;
        const uint8_t *routes=p->city_routes+6*target;
        for (int i=0; i<6; ++i)
            if (routes[i]<s->game.city_count && routes[600+i]<45 &&
                s->game.cities[routes[i]].bytes[21]==side) ++nearby;
        if (nearby>2) return 1;
        if (w2d_savedWord(p->state+0x114)) return 0;
    }
    return w2d_sackComputerCity(s,(int16_t)target);
}

int w2d_sackComputerCity(W2DSavedCitySession *s, int16_t target)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    int amount=w2d_findSackAmount(&s->world,target);
    int roll=w2d_xDice(&p->seed,1,2,-1);
    int former=s->game.cities[target].bytes[47];
    if (p->modes[side]==2 && (former>=8 || s->levels[former]) && (!roll || amount<900)) return 1;
    if (!amount) return 0;
    unsigned reputation=0x10e3+2u*side;
    s->world.penalties[side]=w2d_savedWord(p->state+reputation);
    w2d_sendSackOrder(&s->world,(int16_t)side,(int16_t)target);
    p->state[reputation]=(uint8_t)s->world.penalties[side];
    p->state[reputation+1]=(uint8_t)((uint16_t)s->world.penalties[side]>>8);
    uint16_t gold=(uint16_t)s->game.gold[side];
    p->state[0x185+20*side]=(uint8_t)gold;
    p->state[0x186+20*side]=(uint8_t)(gold>>8);
    return 1;
}

static int alternate_garrison_target(W2DSavedCitySession *s, int at_war)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    const uint8_t *plan=p->plans[side].bytes;
    W2DPoint at=s->map.selected->position;
    w2d_scanThisArmyLoc(s->map.finder,15,at.x,at.y,p->orders.status,p->orders.bonus);
    const W2DMovementFrame *frame=s->map.finder->frame;
    if (!frame) return -2;
    int best=-1, best_score=-1;
    for (int city=s->game.city_count; city-- > 0;) {
        int owner=s->game.cities[city].bytes[21];
        W2DPoint pos=s->game.movement_cities[city].position;
        unsigned tile=2u*(112u*pos.y+pos.x);
        if ((at_war && owner==side) || p->finder.table.tile_classes[s->map.tiles[tile]]!=10 ||
            city==w2d_savedWord(plan+0x46) || (plan[0x11e+city]&1) ||
            (owner!=15 && owner!=side && (owner>=8 || (p->orders.relations[8*owner+side]&3)!=2)))
            continue;
        int cost=w2d_cityApproachCost(frame,pos);
        if (cost>=100) continue;
        int odds=15;
        if (owner==side) cost+=20;
        else {
            odds=w2d_predictCityVictory(&p->orders,&s->game,pos,w2d_savedWord(plan+0x20),
                                        w2d_savedWord(p->state+0x126),p->state,&p->seed);
            if (odds<0) return -2;
        }
        int score=odds>=51 && cost<p->orders.group_points ? 400-cost+10*odds :
                  odds>=11 ? 100-cost+5*odds : -2;
        if (score>best_score) {
            best=city;
            best_score=score;
        }
    }
    return best;
}

int w2d_resolveComputerCityEncounter(W2DSavedCitySession *s, int target, W2DPoint goal)
{
    W2DSavedPlayer *p=s->player;
    int owner=s->game.cities[target].bytes[21], side=s->world.side;
    if (owner<8) {
        int odds=w2d_predictCityVictory(&p->orders,&s->game,goal,w2d_savedWord(p->plans[side].bytes+0x20),
                                       w2d_savedWord(p->state+0x126),p->state,&p->seed);
        int at_war=(p->orders.relations[8*owner+side]&3)==2;
        if (!s->levels[owner] && w2d_savedWord(p->state+0x116)) at_war=1;
        if (!s->levels[owner] && !w2d_xDice(&p->seed,1,4,-1)) at_war=1;
        if (odds<0) return -1;
        if (!at_war || odds<51) {
            int alternative=alternate_garrison_target(s,at_war);
            if (alternative!=-1 && alternative!=target) return -1;
        }
    }
    int won=resolve_computer_city_battle(s,target);
    if (won>0) {
        if (!decide_computer_city_capture(s,target,owner)) return -1;
        uint16_t gold=(uint16_t)s->game.gold[side];
        p->state[0x185+20*side]=(uint8_t)gold;
        p->state[0x186+20*side]=(uint8_t)(gold>>8);
    }
    return won;
}

int w2d_orderGarrisonAssault(W2DSavedCitySession *s, W2DArmy *const troops[8], int count, int target, int first_group)
{
    W2DSavedPlayer *p=s->player;
    const int8_t *priority=p->orders.army_priorities+29*s->world.side;
    W2DPoint goal=s->game.movement_cities[target].position;
    if (s->game.cities[target].bytes[21]==s->world.side) { ++goal.x; ++goal.y; }
    else goal=w2d_nearestCityCorner(troops[0]->position,goal);
    memset(s->map.group,0,sizeof(s->map.group));
    memcpy(s->map.group,troops,(size_t)count*sizeof(*troops));
    int group=count>1 ? w2d_nextArmyMissionGroup(s,first_group) : 0, best=-1;
    for (int i=0; i<count; ++i) {
        W2DArmy *a=troops[i];
        if (priority[a->type]>best) {
            best=priority[a->type];
            s->map.selected=a;
        }
        a->bytes14to17[0]=(a->bytes14to17[0]&0xf0)|1;
        a->bytes14to17[1]=(a->bytes14to17[1]&1)|(uint8_t)(target<<1);
        a->bytes14to17[3]=(uint8_t)group;
        a->order=goal;
        a->flags&=0xff5f;
    }
    w2d_prepareGroupMovement(s,count);
    int result=w2d_orderSelectedArmy(&p->orders,goal.x,goal.y,1);
    if (s->map.water_change) return 0;
    if (result==5) {
        if (w2d_resolveComputerCityEncounter(s,target,goal)<0) return 0;
    } else if ((result==0 || result==4) && s->game.cities[target].bytes[21]==s->world.side &&
               s->map.selected->position.x==goal.x && s->map.selected->position.y==goal.y) {
        s->map.selected->order.x=s->map.selected->order.y=-1;
    } else if (result!=2) return 0;
    w2d_finishLocalArmyOrder(&s->map);
    return 1;
}

static int forecast_surplus_garrisons(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    const uint8_t *plan=p->plans[side].bytes;
    if (w2d_savedWord(plan+0x48)) return 1;
    for (int city=s->game.city_count; city-- > 0;) {
        if (s->game.cities[city].bytes[21]!=side || plan[0x182+city]<4) continue;
        int posture=plan[0x56+city];
        if (posture!=4 && posture!=5 && posture!=6 && posture!=8 && posture!=14) continue;
        W2DPoint at=s->game.movement_cities[city].position;
        ++at.x;
        int count=0;
        W2DArmy *troops[8];
        for (int i=s->map.army_count; i-- > 0 && count<8;) {
            W2DArmy *army=s->map.armies+i;
            if (army->owner==side && army->movement>=8 && army->position.x==at.x && army->position.y==at.y)
                troops[count++]=army;
        }
        if (!count || (posture==6 && count<4)) continue;
        memset(s->map.group,0,sizeof(s->map.group));
        memcpy(s->map.group,troops,(size_t)count*sizeof(*troops));
        s->map.selected=troops[0];
        w2d_prepareGroupMovement(s,count);
        int close_threat=0, best_target=-1, best_turns=100, best_odds=0;
        int movement=p->orders.group_points>2 ? p->orders.group_points-2 : 1;
        const uint8_t *neighbors=p->city_routes+6*city;
        for (int n=6; n-- > 0;) {
            int target=neighbors[n];
            if (target>=s->game.city_count || target==w2d_savedWord(plan+0x46) || (plan[0x11e+target]&1)) continue;
            int owner=s->game.cities[target].bytes[21];
            if (owner==side || (owner!=15 && (owner>=8 || (p->orders.relations[side*8+owner]&3)!=2))) continue;
            W2DPoint goal=s->game.movement_cities[target].position;
            unsigned tile=2u*(112u*goal.y+goal.x);
            if (p->finder.table.tile_classes[s->map.tiles[tile]]!=10) continue;
            int odds=w2d_predictCityVictory(&p->orders,&s->game,goal,w2d_savedWord(plan+0x20),
                                           w2d_savedWord(p->state+0x126),p->state,&p->seed);
            if (odds<0) return 0;
            int range=neighbors[600+n];
            if (!odds && ((count<4 && range<25) || (count<6 && range<15))) close_threat=1;
            int turns=range/movement+1;
            if (odds>=85 && (turns<best_turns || (turns==best_turns && odds>best_odds))) {
                best_target=target;
                best_turns=turns;
                best_odds=odds;
            }
        }
        if (!close_threat && best_target>=0 && !w2d_orderGarrisonAssault(s,troops,count,best_target,2)) return 0;
    }
    return 1;
}

static void finish_computer_city_production(W2DSavedCitySession *s, int advantage)
{
    W2DSavedPlayer *player=s->player;
    int side=s->world.side;
    const uint8_t *plan=player->plans[side].bytes;
    int mode=w2d_savedWord(player->state+0x11a) ? 2 : 1;
    w2d_assignAssaultProduction(s);
    for (int i=s->game.city_count; i-- > 0;) {
        W2DCityRecord *city=s->game.cities+i;
        if (city->bytes[21]!=side) continue;
        memset(city->bytes+49,0,2);
        memset(city->bytes+51,255,4);
        if (!w2d_cityProductionUnderway(city)) {
            int posture=plan[0x56+i];
            int city_mode=posture==3 ? mode : posture==4 ? 2 : 3;
            if (posture==8) city->bytes[45]=0;
            else if (w2d_chooseGarrisonProduction(city,city_mode,player->attributes,advantage) && s->production.send)
                s->production.send(s->production.context,0x14,(int16_t)i);
        }
        if (s->production.send) s->production.send(s->production.context,0x14,(int16_t)i);
    }
}

int w2d_processComputerProduction(W2DSavedCitySession *s)
{
    W2DSavedPlayer *player=s->player;
    if (!player || player->turn_dialog!=W2D_COMPUTER_POST_NEUTRAL) return 0;
    int side=s->world.side;
    const uint8_t *plan=player->plans[side].bytes;
    if (w2d_savedWord(player->state+0x124) || s->game.gold[side]<40) return 0;
    int groups=w2d_savedWord(plan+0x24a);
    if (groups<0 || groups>4) return 0;
    for (int i=0; i<s->map.army_count; ++i) {
        const W2DArmy *a=s->map.armies+i;
        if (a->owner!=side || a->position.x<0) continue;
        unsigned cell=112u*a->position.y+a->position.x;
        int city=player->finder.table.tile_classes[s->map.tiles[2u*cell]]==10;
        int finished_site=(a->bytes14to17[0]&15)==3 && a->order.x<0;
        if ((a->movement>=2 && !(a->flags&0x40) && (!city || a->order.x>=0) && !finished_site) ||
            (int8_t)a->byte6<0) return 0;
    }
    for (int i=0; i<s->game.city_count; ++i) {
        if (s->game.cities[i].bytes[21]!=side) continue;
        int posture=plan[0x56+i];
        if (posture<3 || posture>8 || plan[0x182+i]>W2D_GARRISON_LIMIT) return 0;
    }
    /* The original revisits standing orders after city dispatch. On this
       path there are no further moves, but it resets the processed flags. */
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *a=s->map.armies+i;
        if (a->owner!=side || a->position.x<0) continue;
        a->flags&=0xfdff;
        if (a->movement<2 || (a->flags&0x41)==1) a->flags|=0x200;
    }
    if (!forecast_surplus_garrisons(s)) return 0;
    if (!w2d_considerNewAssault(s) || !w2d_redeployCityHeroes(s)) return 0;
    int advantage=w2d_savedWord(player->state+0xf0+2*side);
    buy_computer_production(s,advantage);
    if (!w2d_recoverIdleArmyGroups(s)) return 0;
    finish_computer_city_production(s,advantage);
    player->turn_dialog=W2D_COMPUTER_POST_PRODUCTION;
    return 1;
}
