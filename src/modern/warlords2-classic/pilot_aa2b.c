#include "pilot_aa2.h"

W2C_CALLEE_HOOK(void, w2c_centerViewOnLeaderBlocksaa2, (void))
W2C_CALLEE_HOOK(void, w2c_stackMovementModeBlocksaa2, (void))
W2C_CALLEE_HOOK(int16_t, w2c_moveHumanSelectionBlocksaa2, (int16_t x, int16_t y))
W2C_CALLEE_HOOK(uint32_t, w2c_nextComputerArmyBlocksaa2, (void))
W2C_CALLEE_HOOK(void, w2c_refreshArmyPanelBlocksaa2, (void))
W2C_CALLEE_HOOK(void, w2c_refreshCommandsBlocksaa2, (void))

/* 1.02 1a8b:0476 (FUN_1a8b_0476): after a field fight at (x,y): centres the view first when the flag at 3c04:0x159
   is set (8611:0565), fights with the on-screen battle (auto_ui_being_attacked, flag 1), then counts the selected
   armies still standing (the eight far pointers at ds:0x5e3e, non-null ones) and returns the count; when any are
   left, goes back to stack movement mode (1c8c:0529). */
int16_t w2c_fightComputerFieldArmyBlock(int16_t x, int16_t y, const uint8_t *flag, const uint8_t *selection)
{
    int16_t left = 0;

    if (aa2_word(flag, 0) != 0)
        W2C_CALL(w2c_centerViewOnLeaderBlocksaa2)();
    (void)W2C_CALL(w2c_autoUiBeingAttackedBlocks)(x, y, 1);
    for (int i = 7; i >= 0; i--)
        if (!aa2_far_null(selection + i * 4))
            left++;
    if (left != 0)
        W2C_CALL(w2c_stackMovementModeBlocksaa2)();
    return left;
}

/* 1.02 1c8c:04c4 (FUN_1c8c_04c4): moves the groups that have destinations. When the leader (far pointer at
   ds:0x5e62) has a destination (+0x12 word, x, not negative) it is walked there first (1c8c:01fd); then each next
   unfinished army of the side (8c07:05c4) is marked visited (+0xc bit 0x200) and, when it has a destination, is
   selected (8c07:06eb) and walked to it by way of the leader (89e0:0356 draws the panel between). Ends by refreshing
   the command buttons (8065:0174). `leader` is the 4-byte pointer cell; the destination is read from the record it
   points to in `armies`. */
void w2c_moveAssignedGroupsBlock(const uint8_t *leader, uint8_t *armies)
{
    int walk = !aa2_far_null(leader) && (int16_t)aa2_word(aa2_army(armies, leader), 0x12) >= 0;

    for (;;) {
        if (walk) {
            const uint8_t *lead = aa2_army(armies, leader);
            W2C_CALL(w2c_moveHumanSelectionBlocksaa2)((int16_t)aa2_word(lead, 0x12), (int16_t)aa2_word(lead, 0x14));
        }
        for (;;) {
            uint32_t far = W2C_CALL(w2c_nextComputerArmyBlocksaa2)();
            if (far == 0) {
                W2C_CALL(w2c_refreshCommandsBlocksaa2)();
                return;
            }
            uint8_t *army = armies + (uint16_t)((uint16_t)far - AA2_ARMY_BASE);
            aa2_put(army, 0xc, (uint16_t)(aa2_word(army, 0xc) | 0x200));
            if ((int16_t)aa2_word(army, 0x12) >= 0) {
                W2C_CALL(w2c_selectArmyGroupBlocks)(army);
                W2C_CALL(w2c_refreshArmyPanelBlocksaa2)();
                break;
            }
        }
        walk = 1;
    }
}
