#ifndef WARLORDS2_CLASSIC_COMBAT_LOCAL_H
#define WARLORDS2_CLASSIC_COMBAT_LOCAL_H

/* Private to the files split from combat.c: small accessors they share. */

#include "combat.h"
#include "sites.h"
#include "hero_inventory.h"
#include "quests.h"
#include <string.h>

static inline void add_counter(int16_t *counter, int amount)
{
    *counter = (int16_t)((uint16_t)*counter + (uint16_t)amount);
}

#endif
