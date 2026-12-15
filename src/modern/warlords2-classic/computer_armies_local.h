#ifndef WARLORDS2_CLASSIC_COMPUTER_ARMIES_LOCAL_H
#define WARLORDS2_CLASSIC_COMPUTER_ARMIES_LOCAL_H

/* Private to the files split from computer_armies.c: small accessors they share. */

#include "computer.h"
#include "combat.h"
#include "city_conquest.h"
#include "groups.h"
#include "sites.h"
#include "startup.h"
#include <stdlib.h>
#include <string.h>

static inline const W2cSearch *rules(const W2cTurn *t) { return t->world->selection->movement->search; }

static inline W2cAIPlayer *player(const W2cTurn *t) { return &t->computer->player[rules(t)->current_side]; }

static inline int map_class(const W2cTurn *t, W2cPoint p)
{
    return t->world->selection->movement->map
        .classes[(uint8_t)t->world->tiles[(unsigned)p.y * W2C_MAP_WIDTH + p.x]];
}
static inline int grade(const W2cTurn *t, const W2cSelectedArmy *a)
{
    return t->world->strength[29 * rules(t)->current_side + a->type];
}

#endif
