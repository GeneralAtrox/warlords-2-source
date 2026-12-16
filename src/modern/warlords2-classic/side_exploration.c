#include "side_exploration.h"
#include "lane7_calls.h"
#include "pilot_y.h"

void w2c_switchActiveSideExploration(int16_t side, uint8_t **handle, uint8_t **buffer, uint8_t *seen, uint8_t *other_side)
{
    uint8_t shown[2] = {(uint8_t)side};
    W2C_CALL(w2c_l7SaveExplored)();
    w2c_loadSideExplorationBlock(handle, buffer, shown, seen);
    l4_put(other_side, 0, 1);
}

void w2c_restoreActiveSideExploration(uint8_t *other_side)
{
    W2C_CALL(w2c_l7LoadExplored)();
    l4_put(other_side, 0, 0);
}
