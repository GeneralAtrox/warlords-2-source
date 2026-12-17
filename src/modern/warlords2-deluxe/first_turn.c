#include "first_turn.h"
#include "tutorial.h"
#include "saved_player.h"
#include "combat.h"
#include <stdlib.h>
#include <string.h>

static void put16(uint8_t *p, int n)
{
    p[0] = (uint8_t)n;
    p[1] = (uint8_t)((uint16_t)n >> 8);
}

static void *copy_bank(const void *source, size_t size)
{
    void *copy = malloc(size);
    if (copy) memcpy(copy,source,size);
    return copy;
}

void w2d_xInitDice(uint32_t *state, uint32_t clock_seconds)
{
    w2d_srand(state,(uint16_t)clock_seconds);
}

int w2d_openScenarioSession(const W2DScenario *scenario, const W2DArmy *armies,
                            const W2DScenarioPosition *pos, W2DSavedCitySession *s)
{
    memset(s,0,sizeof(*s));
    s->player = calloc(1,sizeof(*s->player));
    if (!s->player) return 0;
    s->player->state = copy_bank(scenario->state,12003);
    s->player->roads = copy_bank(scenario->roads,17472u);
    s->player->visibility = copy_bank(pos->visibility,17472u);
    s->map.tiles = copy_bank(scenario->tiles,34944u);
    s->map.armies = copy_bank(armies,22000u);
    if (!s->player->state || !s->player->roads || !s->player->visibility || !s->map.tiles ||
        !s->map.armies || !w2d_bindLocalPosition(s,scenario->prefix)) {
        w2d_freeSavedCitySession(s);
        return 0;
    }
    s->player->plans = scenario->plans ? copy_bank(scenario->plans,8*sizeof(*scenario->plans)) : NULL;
    if (!s->player->plans) {
        w2d_freeSavedCitySession(s);
        return 0;
    }
    memcpy(s->player->city_routes,pos->routes,sizeof(s->player->city_routes));
    s->player->seed = scenario->runtime_seed;
    if (!w2d_bindArmySet(s,scenario->units) || !w2d_enterFirstSide(s)) {
        w2d_freeSavedCitySession(s);
        return 0;
    }
    return 1;
}

static int read_hero_name(FILE *names, int count, uint32_t *seed, char name[20], uint8_t *female)
{
    uint32_t next=*seed;
    int n=w2d_xDice(&next,1,(int16_t)count,0), c;
    do {
        c=fgetc(names);
        if (c==EOF) return 0;
        if (c=='#') --n;
    } while (n);
    int sex=fgetc(names);
    if (sex==EOF || fgetc(names)==EOF) return 0;
    int len=0;
    while ((c=fgetc(names))!=EOF && (int8_t)c>=32) {
        if (len==19) return 0;
        name[len++]=(char)c;
    }
    if (!len || c==EOF) return 0;
    name[len]=0;
    *female=sex!='0';
    *seed=next;
    return 1;
}

static int offer_starting_hero(W2DSavedCitySession *s, FILE *names)
{
    W2DSavedPlayer *p = s->player;
    int side = s->world.side;
    if (!p || (p->turn_dialog != 1 && p->turn_dialog != W2D_COMPUTER_OPENING) || s->turn != 1 || !names || w2d_savedWord(p->state + 0x15d)) return 0;
    const uint8_t *home = p->state + 0x189 + 20*side;
    int city = w2d_getCityAt(s->game.movement_cities,s->game.city_count,w2d_savedWord(home),w2d_savedWord(home+2));
    if (city < 0 || s->game.cities[city].bytes[21] != side) return 0;
    char name[sizeof(p->hero_name)];
    if (!read_hero_name(names,8,&p->seed,name,&p->hero_female)) return 0;
    strcpy(p->hero_name,name);
    p->hero_city = (int16_t)city;
    if (p->turn_dialog == 1) {
        p->turn_dialog = 2;
        w2d_tutorialPage(s,W2D_TUTORIAL_HERO,1);
    }
    return 1;
}

int w2d_offerInstalledStartingHero(W2DSavedCitySession *s, const char *install)
{
    FILE *names = w2d_openScenarioHeroNames(install,s->scenario,s->world.side);
    if (!names) return 0;
    int offered = offer_starting_hero(s,names);
    fclose(names);
    return offered;
}

int w2d_setOfferedHeroName(W2DSavedCitySession *s, const char *name)
{
    if (!s->player || s->player->turn_dialog != 2 || strlen(name) >= sizeof(s->player->hero_name)) return 0;
    strcpy(s->player->hero_name,name);
    return 1;
}

void w2d_recordSideNews(uint8_t *state, int16_t side, int8_t priority, int16_t detail,
                        int16_t location, const char *name)
{
    uint8_t *news = state + 0x13e3 + 43*side;
    int item = news[0];
    if (item < 2) ++news[0];
    else {
        item = (int8_t)news[1] <= (int8_t)news[2];
        if ((int8_t)news[1+item] <= priority) return;
    }
    news[1+item] = (uint8_t)priority;
    put16(news + 3 + 2*item,detail);
    put16(news + 7 + 2*item,location);
    if (!name) name="";
    memcpy(news + 11 + 16*item,name,strlen(name)+1);
}

int w2d_chooseHeroArrival(const W2DArmyMap *map, const uint8_t *city, uint32_t *seed, W2DPoint *at)
{
    if (w2d_findOpenCitySquare(map, city, at)) return 1;
    int valid = 0;
    for (int attempt = 0; attempt < 20; ++attempt) {
        at->x = w2d_savedWord(city) + w2d_xDice(seed, 1, 3, -2);
        at->y = w2d_savedWord(city + 2) + w2d_xDice(seed, 1, 3, -2);
        valid = (unsigned)at->x < W2D_MAP_WIDTH && (unsigned)at->y < W2D_MAP_HEIGHT;
        if (valid) {
            unsigned tile = (unsigned)at->y * W2D_MAP_WIDTH + at->x;
            if (!(map->tiles[2u * tile + 1] & 0x10)) return 1;
        }
    }
    /* The DOS recruitment caller uses the last coordinates even if occupied. */
    return valid;
}

static int recruit_hero(W2DSavedCitySession *s, W2DPoint *arrival)
{
    W2DSavedPlayer *p = s->player;
    uint8_t *g = p->state;
    int16_t side = s->world.side, slot = 0, city = p->hero_city;
    while (slot < 40 && w2d_savedWord(g + 0x543 + 2*slot)) ++slot;
    int16_t id = 0;
    while (id < s->production.capacity && s->map.armies[id].owner != -1) ++id;
    W2DPoint at;
    if (slot == 40 || id == s->production.capacity ||
        !w2d_chooseHeroArrival(&s->map,s->game.cities[city].bytes,&p->seed,&at)) return 0;
    W2DArmy *army = s->map.armies + id;
    if (!w2d_prepareNewArmy(&s->production,army,&id)) return 0;
    size_t length = strlen(p->hero_name) + 1;
    memcpy(g + 0x223 + 20*slot,p->hero_name,length);
    put16(g + 0x543 + 2*slot,1);
    put16(g + 0x593 + 2*slot,p->hero_female);
    g[0x5e3 + slot] = 0;
    army->position = at;
    army->type = 28;
    army->byte6 = p->hero_movement;
    army->movement = (int8_t)p->hero_movement;
    army->bytes8to11[0] = p->hero_strength;
    army->bytes8to11[1] = (uint8_t)city;
    army->bytes8to11[2] = (uint8_t)slot;
    army->bytes8to11[3] = 0;
    w2d_installNewArmy(&s->production,id,army);
    put16(g + 0x181,s->map.army_count);
    if (s->turn==1) {
        g[0xcff + 29*side] = 3;
        put16(g + 0xd00 + 29*side,id);
    }
    if (arrival) *arrival=at;
    w2d_recordSideNews(g, side, 0, city, 0, p->hero_name);
    return 1;
}

int w2d_recruitComputerOpeningHero(W2DSavedCitySession *s, const char *install)
{
    W2DSavedPlayer *p = s->player;
    if (!p || p->turn_dialog != W2D_COMPUTER_OPENING || s->turn != 1) return 0;
    if (w2d_savedWord(p->state+0x15d)) return 1;
    uint32_t seed = p->seed;
    char prior_name[sizeof(p->hero_name)];
    memcpy(prior_name,p->hero_name,sizeof(prior_name));
    int16_t prior_city = p->hero_city;
    uint8_t prior_sex = p->hero_female;
    if (!w2d_offerInstalledStartingHero(s,install)) return 0;
    if (recruit_hero(s,NULL)) return 1;
    p->seed = seed;
    memcpy(p->hero_name,prior_name,sizeof(prior_name));
    p->hero_city = prior_city;
    p->hero_female = prior_sex;
    return 0;
}

int w2d_laterHeroOfferPrice(const W2DSavedCitySession *s, uint32_t *seed, int *cities)
{
    int side=s->world.side, holdings=0, heroes=0, owned=0;
    for (int i=0; i<s->game.city_count; ++i) holdings+=s->game.cities[i].bytes[21]==side;
    for (int i=0; i<s->map.army_count; ++i) {
        const W2DArmy *army=s->map.armies+i;
        if (army->type!=28) continue;
        ++heroes;
        owned+=army->owner==side;
    }
    if (cities) *cities=holdings;
    if (heroes>=40 || owned>=(holdings>39 ? 6 : 5)) return 0;
    int fee=w2d_xDice(seed,1,owned ? 600 : 400,owned ? 1000 : 300);
    return fee<=s->game.gold[side] && w2d_xDice(seed,1,30,0)<7 ? fee : 0;
}

static int rank_recruitment_city(const W2DSavedCitySession *s, int fallback, uint32_t *seed)
{
    int side=s->world.side, best=fallback, highest=0;
    const uint8_t *plan=s->player->plans[side].bytes;
    for (int i=s->game.city_count; i-- > 0;) {
        if (s->game.cities[i].bytes[21]!=side) continue;
        int posture=plan[0x56+i], score=0;
        if (posture==7 || posture==2 || posture==3)
            score=w2d_xDice(seed,1,100,posture==7 ? 100 : posture==2 ? 50 : 0);
        if (score>highest) {
            highest=score;
            best=i;
        }
    }
    return best;
}

static int choose_hero_ally_type(const W2DSavedPlayer *p, uint32_t *seed)
{
    int types[28], count=0;
    for (int i=0; i<28; ++i) if (p->attributes[i][4]) types[count++]=i;
    int index=w2d_xDice(seed,1,(int16_t)count,-1);
    return index>=0 && index<count ? types[index] : 25;
}

static void place_recruited_ally(W2DSavedCitySession *s, W2DPoint at, int type)
{
    W2DSavedPlayer *p=s->player;
    for (int attempt=0; attempt<10; ++attempt) {
        if (at.x>=0 && at.y>=0 && at.x<W2D_MAP_WIDTH && at.y<W2D_MAP_HEIGHT) {
            unsigned tile=2u*(112u*at.y+at.x);
            int terrain=p->finder.table.tile_classes[s->map.tiles[tile]];
            int present=0;
            for (int i=0; i<s->map.army_count; ++i)
                if (s->map.armies[i].position.x==at.x && s->map.armies[i].position.y==at.y) ++present;
            if (present<8 && (!present || (s->map.tiles[tile+1]&15)==s->world.side) &&
                p->finder.table.class_costs[terrain]!=7) {
                w2d_installAllyArmy(&s->production,at,type,p->unit_strength[type],p->unit_movement[type]);
                return;
            }
        }
        at.x+=w2d_xDice(&p->seed,1,3,-2);
        at.y+=w2d_xDice(&p->seed,1,3,-2);
    }
}

static int load_later_hero_offer(W2DSavedCitySession *s, const char *install, int cities, int use_plan,
                                 uint32_t *seed, int *city, char name[20], uint8_t *female)
{
    int side=s->world.side, roll=w2d_xDice(seed,1,(int16_t)cities,0), fallback=-1;
    for (int i=0; i<s->game.city_count; ++i)
        if (s->game.cities[i].bytes[21]==side && --roll==0) { fallback=i; break; }
    if (fallback<0) return 0;
    FILE *names=w2d_openScenarioHeroNames(install,s->scenario,side);
    if (!names) return 0;
    int count=0, ch;
    while ((ch=fgetc(names))!=EOF) if (ch=='#') ++count;
    rewind(names);
    int offered=count>0 && count<=32767 && read_hero_name(names,count,seed,name,female);
    *city=use_plan ? rank_recruitment_city(s,fallback,seed) : fallback;
    rewind(names);
    offered=offered && read_hero_name(names,count,seed,name,female);
    fclose(names);
    return offered;
}

static int recruit_later_hero(W2DSavedCitySession *s, int price, uint32_t seed)
{
    W2DSavedPlayer *p=s->player;
    int side=s->world.side;
    int type=choose_hero_ally_type(p,&seed);
    int roll=w2d_xDice(&seed,1,100,0);
    int allies=roll<70 ? 1 : roll<95 ? 2 : 3;
    int free_slots=0;
    for (int i=0; i<s->production.capacity && free_slots<=allies; ++i)
        free_slots+=s->map.armies[i].owner==-1;
    if (free_slots<=allies) return 0;
    W2DPoint arrival;
    if (!recruit_hero(s,&arrival)) return 0;
    s->game.gold[side]-=(int16_t)price;
    put16(p->state+0x185+20*side,s->game.gold[side]);
    p->seed=seed;
    for (int i=0; i<allies; ++i) place_recruited_ally(s,arrival,type);
    put16(p->state+0x181,s->map.army_count);
    return 1;
}

int w2d_recruitLaterComputerHero(W2DSavedCitySession *s, const char *install)
{
    W2DSavedPlayer *p=s->player;
    uint32_t seed=p->seed;
    int cities;
    int price=w2d_laterHeroOfferPrice(s,&seed,&cities);
    if (!price) {
        p->seed=seed;
        return 1;
    }
    int city;
    char name[20];
    uint8_t female;
    if (!load_later_hero_offer(s,install,cities,1,&seed,&city,name,&female)) return 0;
    p->hero_city=(int16_t)city;
    strcpy(p->hero_name,name);
    p->hero_female=female;
    return recruit_later_hero(s,price,seed);
}

int w2d_prepareInstalledLaterHeroOffer(W2DSavedCitySession *s, const char *install, int price,
                                      int cities, uint32_t seed)
{
    W2DSavedPlayer *p=s->player;
    int city;
    char name[20];
    uint8_t female;
    if (!load_later_hero_offer(s,install,cities,0,&seed,&city,name,&female)) return 0;
    p->hero_city=(int16_t)city;
    strcpy(p->hero_name,name);
    p->hero_female=female;
    p->hero_offer_price=(int16_t)price;
    p->seed=seed;
    p->turn_dialog=2;
    return 1;
}

int w2d_answerLaterHero(W2DSavedCitySession *s, int accepted)
{
    W2DSavedPlayer *p=s->player;
    if (!p || p->turn_dialog!=2 || s->turn<=1) return 0;
    if (accepted && p->hero_offer_price && !recruit_later_hero(s,p->hero_offer_price,p->seed)) return 0;
    p->hero_offer_price=0;
    if (w2d_runLocalCityProduction(&s->production,s->turn)<0) return 0;
    p->turn_dialog=0;
    return 1;
}

int w2d_answerStartingHero(W2DSavedCitySession *s, int accepted)
{
    W2DSavedPlayer *p = s->player;
    if (!p || p->turn_dialog != 2 || (accepted && !recruit_hero(s,NULL))) return 0;
    if (!w2d_selectSavedCity(s,p->hero_city)) return 0;
    p->turn_dialog = 0;
    return 1;
}
