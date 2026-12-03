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

static int offer_starting_hero(W2DSavedCitySession *s, FILE *names)
{
    W2DSavedPlayer *p = s->player;
    int side = s->world.side;
    if (!p || (p->turn_dialog != 1 && p->turn_dialog != W2D_COMPUTER_OPENING) || s->turn != 1 || !names || w2d_savedWord(p->state + 0x15d)) return 0;
    const uint8_t *home = p->state + 0x189 + 20*side;
    int city = w2d_getCityAt(s->game.movement_cities,s->game.city_count,w2d_savedWord(home),w2d_savedWord(home+2));
    if (city < 0 || s->game.cities[city].bytes[21] != side) return 0;
    uint32_t seed = p->seed;
    int n = w2d_xDice(&seed,1,8,0), c;
    do {
        c = fgetc(names);
        if (c == EOF) return 0;
        if (c == '#') --n;
    } while (n);
    int sex = fgetc(names);
    if (sex == EOF || fgetc(names) == EOF) return 0;
    int len = 0;
    char name[20];
    while ((c = fgetc(names)) != EOF && (int8_t)c >= 32) {
        if (len == 19) return 0;
        name[len++] = (char)c;
    }
    if (!len || c == EOF) return 0;
    name[len] = 0;
    p->seed = seed;
    memcpy(p->hero_name,name,len+1);
    p->hero_female = sex != '0';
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

static int recruit_starting_hero(W2DSavedCitySession *s)
{
    W2DSavedPlayer *p = s->player;
    uint8_t *g = p->state;
    int side = s->world.side, slot = 0, city = p->hero_city;
    while (slot < 40 && w2d_savedWord(g + 0x543 + 2*slot)) ++slot;
    int16_t id = 0;
    while (id < s->production.capacity && s->map.armies[id].owner != -1) ++id;
    W2DPoint at;
    if (slot == 40 || id == s->production.capacity ||
        !w2d_findOpenCitySquare(&s->map,s->game.cities[city].bytes,&at)) return 0;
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
    g[0xcff + 29*side] = 3;
    put16(g + 0xd00 + 29*side,id);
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
    if (recruit_starting_hero(s)) return 1;
    p->seed = seed;
    memcpy(p->hero_name,prior_name,sizeof(prior_name));
    p->hero_city = prior_city;
    p->hero_female = prior_sex;
    return 0;
}

int w2d_answerStartingHero(W2DSavedCitySession *s, int accepted)
{
    W2DSavedPlayer *p = s->player;
    if (!p || p->turn_dialog != 2 || (accepted && !recruit_starting_hero(s))) return 0;
    if (!w2d_selectSavedCity(s,p->hero_city)) return 0;
    p->turn_dialog = 0;
    return 1;
}
