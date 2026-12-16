#ifndef W2C_LANE5_CALLS_H
#define W2C_LANE5_CALLS_H

#include "lane4_calls.h"

static inline const uint8_t *slot_army(const uint8_t *armies, const uint8_t *slots, int i)
{
    return armies + (uint16_t)(l4_word(slots, 4 * i) - 0x8880);
}

W2C_CALLEE(void, w2c_l5Buttons, (void));  /* 8065:0174 */
W2C_CALLEE(void, w2c_l5PanelDraw, (void));  /* 89e0:0356 */
W2C_CALLEE(void, w2c_l5Progress, (int16_t a));  /* 4bed:01ff */
W2C_CALLEE(void, w2c_l5ProgressFrame, (void));  /* 4bed:01b5 */
W2C_CALLEE(int16_t, w2c_l5Depth, (void));  /* 54f6:08bf */
W2C_CALLEE(void, w2c_l5Origin, (int16_t *a, int16_t *b));  /* 54f6:08f6 */
W2C_CALLEE(int16_t, w2c_l5Style, (void));  /* 54f6:093a */
W2C_CALLEE(void, w2c_l5InputWait, (void));  /* 7ecb:0142 */
W2C_CALLEE(void, w2c_l5Flush, (void));  /* 7ecb:01f1 */
W2C_CALLEE(void, w2c_l5HelpPage, (uint32_t a));  /* 8065:16f5 */
W2C_CALLEE(int16_t, w2c_l5CountPages, (uint32_t a));  /* 7ecb:062a */
W2C_CALLEE(void, w2c_l5DrawHelp, (uint32_t a, int16_t b, int16_t c));  /* 7ecb:06de */
W2C_CALLEE(void, w2c_l5ClearFog, (void));  /* 8611:15da */
W2C_CALLEE(void, w2c_l5Defeat, (void));  /* 8065:1fbd */
W2C_CALLEE(void, w2c_l5OpenGroup, (void));  /* 89e0:0d30 */
W2C_CALLEE(void, w2c_l5Next, (void));  /* 8c07:019b */
W2C_CALLEE(void, w2c_l5Skip, (void));  /* 8c07:0393 */
W2C_CALLEE(void, w2c_l5Defend, (void));  /* 8c07:03a6 */
W2C_CALLEE(void, w2c_l5Deselect, (int16_t a, int16_t b, int16_t c));  /* 1b62:08b3 */
W2C_CALLEE(void, w2c_l5Center, (int16_t a, int16_t b));  /* 8611:0629 */
W2C_CALLEE(void, w2c_l5ArmyPanel, (void));  /* 8065:0aeb */
W2C_CALLEE(void, w2c_l5StartGame, (int16_t a, int16_t b));  /* 8065:0000 */
W2C_CALLEE(void, w2c_l5Apply, (int16_t a));  /* 89e0:000a */
W2C_CALLEE(void, w2c_l5DrawStack, (int16_t a, int16_t b, int16_t c));  /* 89e0:0e85 */
W2C_CALLEE(void, w2c_l5GroupLooks, (void));  /* 89e0:1425 */
W2C_CALLEE(void, w2c_l5Arrange, (int16_t a));  /* 89e0:17e7 */
W2C_CALLEE(void, w2c_l5DrawBonus, (int16_t a));  /* 89e0:1fd2 */
W2C_CALLEE(void, w2c_l5BonusLooks, (void));  /* 89e0:1f51 */
W2C_CALLEE(void, w2c_l5Delta, (int16_t *a, int16_t *b));  /* 22bf:0b0c */
W2C_CALLEE(void, w2c_l5Cursor, (uint8_t *a));  /* 22bf:0af4 */
W2C_CALLEE(void, w2c_l5Move, (int16_t a, int16_t b));  /* 1c8c:01fd */
W2C_CALLEE(void, w2c_l5Destination, (int16_t a, int16_t b));  /* 1c8c:0007 */
W2C_CALLEE(void, w2c_l5WaitText, (const uint8_t *a));  /* 8065:10fb */
W2C_CALLEE(void, w2c_l5EndSession, (void));  /* 1a4c:02b5 */
W2C_CALLEE(void, w2c_l5LivePopup, (int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g, int16_t h));  /* 740d:0626 */
W2C_CALLEE(void, w2c_l5Popup, (int16_t a, int16_t b, int16_t c));  /* 740d:1201 */
W2C_CALLEE(void, w2c_l5PopupLines, (uint32_t a, uint32_t b));  /* 740d:10e1 */
W2C_CALLEE(void, w2c_l5PopupOwn, (uint32_t a, const uint8_t *b));  /* 740d:10e1 */
W2C_CALLEE(void, w2c_l5MinMoves, (uint32_t a, uint32_t b, int16_t c));  /* 1c8c:0912 */
W2C_CALLEE(int16_t, w2c_l5CanFly, (uint32_t a, uint32_t b, int16_t c));  /* 1c8c:07fa */
W2C_CALLEE(int16_t, w2c_l5AllSelected, (void));  /* 89e0:0567 */
W2C_CALLEE(void, w2c_l5Summary, (void));  /* 89e0:070d */
W2C_CALLEE(void, w2c_l5SideInfo, (void));  /* 89e0:05a3 */
W2C_CALLEE(void, w2c_l5FindArmies, (int16_t a, int16_t b, int16_t *c));  /* 1b62:007d */
W2C_CALLEE(int16_t, w2c_l5HeroFlight, (uint32_t a));  /* 66d4:08b4 */
W2C_CALLEE(int16_t, w2c_l5BattleItems, (uint32_t a));  /* 6a89:0d1a */
W2C_CALLEE(int16_t, w2c_l5CommandItems, (uint32_t a));  /* 6a89:0d71 */
W2C_CALLEE(int16_t, w2c_l5Terrain, (int16_t a, int16_t b));  /* 6a89:0000 */
W2C_CALLEE(uint32_t, w2c_l5BonusText, (int16_t a, uint32_t b));  /* 89e0:1a07 */
W2C_CALLEE(void, w2c_l5Breakdown, (uint8_t *a));  /* 89e0:1b9c */
W2C_CALLEE(void, w2c_l5ArmyRow, (int16_t a, uint8_t *b));  /* 7087:14ac */

#endif
