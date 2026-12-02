#ifndef WARLORDS2_DELUXE_COMBAT_INTERNAL_H
#define WARLORDS2_DELUXE_COMBAT_INTERNAL_H
#include "combat.h"

void w2d_applyOrdinaryBattleResult(W2DArmyOrders *orders, W2DBattle *battle,
                                   W2DFieldRoster *roster, W2DPoint owner_tile, int16_t won, int16_t capture_note);
#endif
