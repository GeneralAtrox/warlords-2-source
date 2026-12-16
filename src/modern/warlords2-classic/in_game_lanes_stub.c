#include "in_game_lanes.h"

/* Link-only defaults for absent lanes. The checker uses original callee
 * hooks for comparisons and never treats these as implementations. */
#ifndef W2C_LANE1_IMPL
void w2c_generateRandomWorld(int16_t p1, int16_t p2, int16_t p3, int16_t p4)
{
    (void)p1;
    (void)p2;
    (void)p3;
    (void)p4;
}

void w2c_updateRandomMapProgress(int16_t percent)
{
    (void)percent;
}
#endif

#ifndef W2C_LANE2_IMPL
void w2c_lockArmyTypeTable(void)
{
}

int16_t w2c_getArmyTypeStatsAndPrice(int16_t type_id, int16_t *turns, int16_t *cost,
                                     int16_t *str, int16_t *moves, int16_t *price)
{
    (void)type_id;
    (void)turns;
    (void)cost;
    (void)str;
    (void)moves;
    (void)price;
    return 0;
}

void w2c_getArmyTypeStats(int16_t type_id, int16_t *turns, int16_t *cost,
                          int16_t *str, int16_t *moves)
{
    (void)type_id;
    (void)turns;
    (void)cost;
    (void)str;
    (void)moves;
}

const char *w2c_getArmyTypeName(int16_t type_id)
{
    (void)type_id;
    return "";
}

void w2c_saveSideAiWorkspaces(int fd)
{
    (void)fd;
}

void w2c_loadRandomHeroName(void)
{
}

void w2c_recruitHero(const char *name, int16_t female)
{
    (void)name;
    (void)female;
}

void w2c_drawCityMarker4x4(int16_t city, int16_t color)
{
    (void)city;
    (void)color;
}

void w2c_drawSiteMarker4x4(int16_t site, int16_t color)
{
    (void)site;
    (void)color;
}

void w2c_drawCityHighlightBox8x8(int16_t city, int16_t color)
{
    (void)city;
    (void)color;
}

void w2c_drawSiteHighlightBox8x8(int16_t site, int16_t color)
{
    (void)site;
    (void)color;
}
#endif

#ifndef W2C_LANE3_IMPL
void w2c_openCityCaptureDialog(const char *t1, const char *t2, int16_t side, int16_t city)
{
    (void)t1;
    (void)t2;
    (void)side;
    (void)city;
}

void w2c_redrawGameScreenAfterDialog(int16_t draw_tac, int16_t draw_strat, int16_t center)
{
    (void)draw_tac;
    (void)draw_strat;
    (void)center;
}

void w2c_showOneLineWaitBox(const char *text)
{
    (void)text;
}

void w2c_showTwoLineWaitBox(const char *line1, const char *line2)
{
    (void)line1;
    (void)line2;
}

void w2c_showSevenLineInfoDialog(const char *title, const char *l1, const char *l2,
                                 const char *l3, const char *l4, const char *l5, const char *l6)
{
    (void)title;
    (void)l1;
    (void)l2;
    (void)l3;
    (void)l4;
    (void)l5;
    (void)l6;
}

void w2c_showPagedHelpDocument(const char *path)
{
    (void)path;
}

void w2c_drawArmySpriteWithSideColor(int16_t side, int16_t type, int16_t x, int16_t y, int16_t mask)
{
    (void)side;
    (void)type;
    (void)x;
    (void)y;
    (void)mask;
}
#endif

#ifndef W2C_LANE4_IMPL
void w2c_playMusicCue(int16_t cue)
{
    (void)cue;
}

void w2c_playCasualtySound(int16_t kind)
{
    (void)kind;
}

void w2c_playWarSound(void)
{
}

void w2c_openInGameSidesDialog(int16_t from_game)
{
    (void)from_game;
}
#endif
