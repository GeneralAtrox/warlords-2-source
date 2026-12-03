#include "computer_neutral.h"
#include "computer_cities.h"
#include "deluxe.h"
#include "scenario_garrison.h"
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
    else if (result==2) {
        w2d_finishLocalArmyOrder(&s->map);
        p->turn_dialog=W2D_COMPUTER_NEUTRAL_MOVED;
    }
    else p->turn_dialog=W2D_COMPUTER_MOVE_RESULT;
    return 1;
}

static int next_neutral_dispatch(W2DSavedCitySession *s, W2DNeutralOrder *order, int start)
{
    int side=s->world.side;
    const W2DComputerPlan *plan=s->player->plans+side;
    int extra=0;
    for (int i=0; i<8; ++i) extra+=w2d_savedWord(plan->bytes+0x40c+2*i);
    for (int i=start; i-- > 0;) {
        if (s->game.cities[i].bytes[21]!=side) continue;
        int posture=plan->bytes[0x56+i];
        if (posture==1) {
            W2DPoint at=s->game.movement_cities[i].position;
            for (int j=0; j<s->map.army_count; ++j) {
                W2DPoint pos=s->map.armies[j].position;
                if (pos.x>=at.x && pos.x<=at.x+1 && pos.y>=at.y && pos.y<=at.y+1) return -1;
            }
            continue;
        }
        if (posture!=3 && posture!=4) return -1;
        if (!w2d_findNearbyNeutralCities(s,(int16_t)i,NULL,NULL)) continue;
        W2DPoint at=s->game.movement_cities[i].position;
        int distance=w2d_nearestPlayerArmyDistance(s,at,-1);
        int reserve=(distance<5 ? 2 : 0)+(distance<15)+(w2d_savedWord(plan->bytes+0x48) ? 2 : 0);
        reserve+=extra<2 ? extra : 2;
        int army=-1;
        for (int j=s->map.army_count; j-- > 0;) {
            W2DArmy *a=s->map.armies+j;
            if (a->owner!=side || (a->bytes14to17[0]&0x7f) || (a->flags&0x40) ||
                a->position.x!=at.x || a->position.y!=at.y) continue;
            if (reserve) { --reserve; continue; }
            if (army>=0 || (int8_t)a->byte6<=0 || a->type<0 || a->type>=28) return -1;
            army=j;
        }
        if (army>=0) {
            order->army=(int16_t)army;
            order->origin=(int16_t)i;
            return move_to_neutral(s,order,(int16_t)i) ? 1 : -1;
        }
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
    return next_neutral_dispatch(s,order,s->game.city_count)>0;
}

int w2d_fightNeutralCity(W2DSavedCitySession *s, const W2DNeutralOrder *order)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=W2D_COMPUTER_NEUTRAL_BATTLE || s->game.cities[order->target].bytes[21]!=15 ||
        w2d_savedWord(p->state+0x11e)) return -1;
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
    if (won) {
        w2d_rebuildOccupancy(&s->production);
        w2d_setTerrain(s->map.finder,s->world.side,1);
        p->plans[s->world.side].bytes[0x56+order->target]=1;
    }
    for (int i=0; i<p->orders.group_count; ++i) {
        W2DArmy *army=s->map.group[i];
        army->bytes14to17[0]&=0xf0;
        army->bytes14to17[1]&=1;
    }
    p->turn_dialog=W2D_COMPUTER_NEUTRAL_RESULT;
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
    for (;;) {
        int next=next_neutral_dispatch(s,&pending,pending.origin);
        if (next<0) return 0;
        if (!next) break;
        while (p->turn_dialog==W2D_COMPUTER_NEUTRAL_BATTLE) {
            if (w2d_fightNeutralCity(s,&pending)<0 || !w2d_continueNeutralOrder(s,&pending)) return 0;
        }
        if (p->turn_dialog!=W2D_COMPUTER_NEUTRAL_MOVED) return 0;
    }
    int16_t side=s->world.side;
    W2DComputerPlan *plan=p->plans+side;
    for (int i=0; i<s->game.city_count; ++i) {
        if (s->game.cities[i].bytes[21]!=side || i==order->origin) continue;
        int posture=plan->bytes[0x56+i];
        if (posture==3 || posture==4) continue;
        if (posture!=1) return 0;
        W2DPoint at=s->game.movement_cities[i].position;
        for (int j=0; j<s->map.army_count; ++j) {
            W2DPoint army=s->map.armies[j].position;
            if (at.x<=army.x && army.x<=at.x+1 && at.y<=army.y && army.y<=at.y+1) return 0;
        }
    }
    for (int i=s->game.city_count; i-- > 0;) {
        if (s->game.cities[i].bytes[21]!=side) continue;
        if (plan->bytes[0x56+i]==1 && i!=order->origin) {
            plan->bytes[0x11e+i]=(plan->bytes[0x11e+i]&0xcf)|4;
            plan->bytes[0x182+i]=plan->bytes[0x1e6+i]=0;
        }
        plan->bytes[0x56+i]=w2d_findUnassignedNeutralCity(s,(int16_t)i,pending.en_route)==255 ? 4 : 3;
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

int w2d_processComputerProduction(W2DSavedCitySession *s)
{
    W2DSavedPlayer *player=s->player;
    if (!player || player->turn_dialog!=W2D_COMPUTER_POST_NEUTRAL) return 0;
    int side=s->world.side;
    const uint8_t *plan=player->plans[side].bytes;
    if (w2d_savedWord(player->state+0x124) || s->game.gold[side]<40 ||
        (w2d_savedWord(plan+0xe) && s->game.gold[side]>=400)) return 0;
    for (int group=0; group<4; ++group)
        if (w2d_savedWord(plan+0x24c+0x5c*group)) return 0;
    for (int i=0; i<s->map.army_count; ++i) {
        const W2DArmy *a=s->map.armies+i;
        if (a->owner==side && a->position.x!=-1 &&
            ((a->movement>=2 && !(a->flags&0x40)) || (int8_t)a->byte6<0)) return 0;
    }
    for (int i=0; i<s->game.city_count; ++i) {
        if (s->game.cities[i].bytes[21]!=side) continue;
        if (plan[0x56+i]!=3 || plan[0x182+i]>=4) return 0;
        if (plan[0x11e+i]&0x20) {
            W2DPoint at=s->game.movement_cities[i].position;
            for (int j=0; j<s->map.army_count; ++j) {
                const W2DArmy *a=s->map.armies+j;
                if (a->owner==side && a->position.x==at.x+1 && a->position.y==at.y) return 0;
            }
        }
    }
    for (int i=s->map.army_count; i-- > 0;) {
        W2DArmy *a=s->map.armies+i;
        if (a->owner==side && a->position.x!=-1 && a->movement<2) a->flags|=0x200;
    }
    int advantage=w2d_savedWord(player->state+0xf0+2*side);
    int mode=w2d_savedWord(player->state+0x11a) ? 2 : 1;
    for (int i=s->game.city_count; i-- > 0;) {
        W2DCityRecord *city=s->game.cities+i;
        if (city->bytes[21]!=side) continue;
        memset(city->bytes+49,0,2);
        memset(city->bytes+51,255,4);
        if (!w2d_cityProductionUnderway(city) &&
            w2d_chooseGarrisonProduction(city,mode,player->attributes,advantage) && s->production.send)
            s->production.send(s->production.context,0x14,(int16_t)i);
        if (s->production.send) s->production.send(s->production.context,0x14,(int16_t)i);
    }
    player->turn_dialog=W2D_COMPUTER_POST_PRODUCTION;
    return 1;
}
