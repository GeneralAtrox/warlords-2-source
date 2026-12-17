#include "new_world.h"
#include "computer.h"
#include "quests.h"
#include "turn.h"
#include "search.h"
#include "production.h"
#include "recruitment.h"

void w2c_refreshMapOwners(W2cArmyWorld *world)
{
    W2cSearch *map = world->selection->movement->search;
    for (unsigned i = 0; i < W2C_MAP_WIDTH * W2C_MAP_HEIGHT; ++i)
        world->tiles[i] = (world->tiles[i] & 0xe0ffU) | 0x0f00;
    for (int i = world->army_count; i-- > 0;) {
        W2cSelectedArmy *army = &world->armies[i];
        if (army->position.y < 0)
            continue;
        unsigned tile = (unsigned)army->position.y * W2C_MAP_WIDTH + army->position.x;
        world->tiles[tile] = (world->tiles[tile] & 0xf0ffU) | 0x1000 | ((army->owner & 15U) << 8);
    }
    for (int i = map->city_count; i-- > 0;) {
        const W2cCity *city = &map->cities[i];
        if (city->owner == 15)
            continue;
        for (int y = city->position.y; y <= city->position.y + 1; ++y)
            for (int x = city->position.x; x <= city->position.x + 1; ++x) {
                unsigned tile = (unsigned)y * W2C_MAP_WIDTH + x;
                world->tiles[tile] = (world->tiles[tile] & 0xf0ffU) | ((city->owner & 15U) << 8);
            }
    }
    for (unsigned i = 0; i < W2C_MAP_WIDTH * W2C_MAP_HEIGHT; ++i)
        if (!(world->tiles[i] & 0x1000))
            world->tiles[i] &= (UINT16_MAX ^ 0x2000u);
}

void w2c_flagPendingDiplomacy(W2cTurn *turn)
{
    int side = turn->world->selection->movement->search->current_side;
    uint8_t *own = &turn->diplomacy[side * 9];
    uint8_t flags = 0;
    for (int other = 0; other < 8; ++other) {
        if (other == side)
            continue;
        int entry = turn->diplomacy[other * 8 + side];
        int current = entry & 3, proposed = (entry >> 2) & 3;
        if (proposed > current) {
            flags = 0x10;
            break;
        }
        if (proposed < current)
            flags = 0x30;
    }
    *own = (uint8_t)((*own & ~0x30u) | flags);
}

void w2c_setTurnOrder(W2cTurn *turn)
{
    for (int16_t i = 0; i < 8; ++i)
        turn->order[i] = i;
    if (turn->random_order)
        for (int i = 0; i < 20; ++i) {
            int a = turn->service(turn, W2C_ROLL_SIDE, 8);
            int b = turn->service(turn, W2C_ROLL_SIDE, 8);
            int16_t tmp = turn->order[a];
            turn->order[a] = turn->order[b];
            turn->order[b] = tmp;
        }
    turn->order_index = 0;
}

static void update_active_side(W2cTurn *turn)
{
    W2cSearch *rules = turn->world->selection->movement->search;
    turn->world->player_level = turn->levels[rules->current_side];
    rules->computer_turn = turn->world->player_level == 1 || turn->force_computer;
}

/* 1.02 63f5:0034 (FUN_63f5_0034): does nothing; only the frame is set up and torn down. 8065:17f6 calls it as
   the side changes (8065:182d). */
void w2c_noopNextSideHook(void) {}

void w2c_nextSide(W2cTurn *turn)
{
    w2c_noopNextSideHook();
    W2cSearch *rules = turn->world->selection->movement->search;
    do {
        if (turn->new_round) {
            ++turn->round;
            w2c_setTurnOrder(turn);
            turn->new_round = 0;
            turn->service(turn, W2C_CHECK_ELIMINATIONS, 0);
            turn->service(turn, W2C_CHECK_VICTORY, 0);
            /* The DOS call between victory and production has an empty body. */
            w2c_doNeutralProduction(turn);
            turn->service(turn, W2C_WRITE_HISTORY, 0);
            turn->service(turn, W2C_DRAW_TURN_STRIP, 1);
        }
        rules->current_side = turn->order[turn->order_index++];
        if (turn->order_index > 7)
            turn->new_round = 1;
    } while (!turn->active[rules->current_side]);
    update_active_side(turn);
}

/* 3c04:0x159 as a side's turn starts: 8cc6:0259 sets it for a human side; 8cc6:0000 copies a computer side's
   exposed word (0x147), or 1 when no side in play is human. */
static void set_view_exposed(W2cTurn *turn, int16_t value)
{
    if (!turn->view_exposed)
        return;
    turn->view_exposed[0] = (uint8_t)value;
    turn->view_exposed[1] = (uint8_t)((uint16_t)value >> 8);
}

static int w2c_runSideTurnWorker(W2cTurn *turn, int computer_only)
{
    W2cSearch *rules = turn->world->selection->movement->search;
    turn->service(turn, W2C_PLAY_TURN_MUSIC, 2);
    set_view_exposed(turn, computer_only ? 1 : turn->world_map ? turn->world_map->exposed[rules->current_side] : 0);
    turn->displayed_side = rules->current_side;
    turn->service(turn, W2C_BEGIN_COMPUTER_DISPLAY, 0);
    turn->service(turn, W2C_COMPUTER_PRESENTATION_AND_DIPLOMACY, rules->current_side);
    if (turn->world_map && rules->hidden_map) {
        w2c_loadSideExploration(turn);
        w2c_fillVisibilityGaps(turn->world_map->overlay);
    }
    w2c_countCitiesOwned(turn);
    if (turn->cities_owned[rules->current_side] < 1) {
        turn->service(turn, W2C_COMPUTER_WITHOUT_CITY, rules->current_side);
    } else {
        turn->service(turn, W2C_COMPUTER_HERO_PREPARATION, rules->current_side);
        w2c_applyIncome(turn);
        w2c_doSideProduction(turn);
        turn->service(turn, W2C_COMPUTER_ARMY_PREPARATION, rules->current_side);
        w2c_clearSingleArmyGroups(turn);
        w2c_resetMovement(turn);
        w2c_fortifyStationaryArmies(turn);
        w2c_resetArmyOrderFlags(turn);
        w2c_countCitiesOwned(turn);
        if (turn->computer) {
            turn->diplomacy[rules->current_side * 9] &= 0xf0;
            w2c_prepareComputerCities(turn);
            w2c_claimNearbyRegion(turn);
            w2c_prepareComputerHeroes(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_resumeComputerScouts(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_prepareComputerAssaults(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_marchComputerArmies(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_rescueStrandedArmies(turn);
            if (turn->computer->encounter_result) return 0;
        }
        turn->service(turn, W2C_COMPUTER_TURN, rules->current_side);
        if (turn->computer) {
            w2c_evaluateComputerCities(turn, rules->current_side);
            w2c_reviewGarrisons(turn);
            w2c_neutralCityScan(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_marchComputerArmies(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_quickCityAttacks(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_updateHiddenCityPlans(turn);
            w2c_createAssaultPlan(turn);
            w2c_reviewStrandedArmies(turn);
            if (turn->computer->encounter_result) return 0;
            w2c_computerProduction(turn);
            w2c_vectorPlanProduction(turn);
            w2c_scoreDiplomacy(turn);
        }
    }
    if (turn->world_map && rules->hidden_map)
        w2c_saveSideExploration(turn);
    turn->service(turn, W2C_END_COMPUTER_DISPLAY, 0);
    return 1;
}

void w2c_turnLoop(W2cTurn *turn)
{
    W2cArmyWorld *world = turn->world;
    W2cMovement *movement = world->selection->movement;
    W2cSearch *rules = movement->search;
    while (!turn->game_over || !turn->stop_flag) {
        update_active_side(turn);
        turn->service(turn, W2C_TURN_MEMORY_CHECK, 0);
        int computer_only = 1;
        for (int i = 0; i < 8; ++i)
            if (turn->active[i] && !turn->levels[i]) {
                computer_only = 0;
                break;
            }
        turn->service(turn, W2C_DRAIN_INPUT, 0);
        if (computer_only)
            turn->service(turn, W2C_POLL_COMPUTER_GAME, 0);
        w2c_updateSiteTiles(turn, rules->current_side);
        w2c_refreshMapOwners(world);
        w2c_setTerrain(movement, rules->current_side, 1);
        w2c_flagPendingDiplomacy(turn);
        w2c_disembarkCityArmies(turn);
        w2c_repositionCapitol(turn, rules->current_side);
        if (turn->world_map)
            w2c_revealWorldWhenCitiesSeen(turn);
        turn->service(turn, W2C_CHECK_CITIES_SEEN, 0);
        update_active_side(turn);
        if (world->player_level != 1) {
            if (turn->world_map && turn->world_map->expose_on_human_turn) {
                turn->world_map->expose_on_human_turn = 0;
                for (int i = 0; i < 8; ++i)
                    if (turn->active[i])
                        turn->world_map->exposed[i] = 1;
            }
            set_view_exposed(turn, 1);
            turn->service(turn, W2C_HUMAN_DIPLOMACY_AND_VISIBILITY, rules->current_side);
            if (turn->world_map)
                w2c_loadSideExploration(turn);
            w2c_countCitiesOwned(turn);
            w2c_recalcIncome(turn);
            w2c_computeUpkeep(turn);
            if (turn->world_map && rules->hidden_map)
                w2c_fillVisibilityGaps(turn->world_map->overlay);
            turn->service(turn, W2C_HUMAN_ARMY_PREPARATION, rules->current_side);
            w2c_clearSingleArmyGroups(turn);
            w2c_resetMovement(turn);
            w2c_fortifyStationaryArmies(turn);
            w2c_applyIncome(turn);
            w2c_resetArmyOrderFlags(turn);
            w2c_checkQuest(turn, W2C_QUEST_VALIDATE, 0, 0);
            turn->service(turn, W2C_HUMAN_TURN, rules->current_side);
            W2cPoint whole_map = {-1, -1};
            w2c_sinkUnsupportedArmies(turn, whole_map);
            w2c_humanProductionPhase(turn,0);
            turn->displayed_side = rules->current_side;
            return;
        }
        if (!w2c_runSideTurnWorker(turn, computer_only))
            return;
        w2c_nextSide(turn);
        turn->service(turn, W2C_POLL_SOUND, 0);
        if (turn->stop_after_computer)
            return;
    }
}
