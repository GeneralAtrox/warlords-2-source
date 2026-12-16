#include "lane5_calls.h"

/* 8065:1452 */
void w2c_closeGameSetupProgressBox(const uint8_t *depth)
{
    if (!l4_word(depth, 0)) W2C_CALL(w2c_l4DialogClose)();
}

/* 8065:1463 */
void w2c_setGameSetupProgress(int16_t progress)
{
    W2C_CALL(w2c_l5Progress)(progress);
}

/* 8065:137e */
void w2c_openGameSetupProgressBox(uint8_t *depth)
{
    int16_t x, y;
    uint32_t lines[7];
    l4_put(depth, 0, W2C_CALL(w2c_l5Depth)());
    if (l4_word(depth, 0) == 0) {
        W2C_CALL(w2c_l4DialogOpen)(23);
    } else {
        W2C_CALL(w2c_l5Origin)(&x, &y);
        W2C_CALL(w2c_l4RestoreArea)((int16_t)(200 - x), (int16_t)(175 - y), 248, 105);
    }
    for (int16_t i = 6; i >= 0; --i)
        lines[i] = W2C_CALL(w2c_l4Text)(138, i);
    W2C_CALL(w2c_l4SevenTexts)(lines[0], lines[1], lines[2], lines[3], lines[4], lines[5], lines[6]);
    W2C_CALL(w2c_l5ProgressFrame)();
    W2C_CALL(w2c_l5Progress)(0);
}

/* 8065:104e */
void w2c_showMouseAndKeyboardHelp(void)
{
    W2C_CALL(w2c_l5HelpPage)(0x31252ae1u);
    W2C_CALL(w2c_l5HelpPage)(0x31252af1u);
    W2C_CALL(w2c_l5Buttons)();
}

/* 8065:168d */
void w2c_displayHelpDocument(uint32_t path, uint8_t *menu)
{
    int16_t x, y;
    int16_t pages = W2C_CALL(w2c_l5CountPages)(path);
    int16_t saved = l4_word(menu, 0);
    W2C_CALL(w2c_l4DialogOpen)((int16_t)(14 + pages));
    W2C_CALL(w2c_l5Origin)(&x, &y);
    W2C_CALL(w2c_l5DrawHelp)(path, x, y);
    W2C_CALL(w2c_l4WaitBoxOne)(0);
    W2C_CALL(w2c_l4DialogClose)();
    l4_put(menu, 0, saved);
}

/* 8065:16f5 */
void w2c_showSingleHelpGraphicPage(uint32_t path, uint8_t *menu)
{
    int16_t saved = l4_word(menu, 0);
    W2C_CALL(w2c_l4DialogOpen)(4);
    W2C_CALL(w2c_l5DrawHelp)(path, 120, 50);
    W2C_CALL(w2c_l4WaitBoxOne)(0);
    W2C_CALL(w2c_l4DialogClose)();
    l4_put(menu, 0, saved);
}

/* 8065:106f */
void w2c_drawMultiLineBannerText(uint32_t line0, uint32_t line1, uint32_t line2, uint32_t line3,
    uint32_t line4, const uint8_t *box)
{
    const uint32_t lines[] = {line0, line1, line2, line3, line4};
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    int16_t x = (int16_t)(l4_word(box, 0) + l4_word(box, 4) / 2);
    int16_t y = l4_word(box, 2);
    for (int i = 0; i < 5; ++i)
        W2C_CALL(w2c_l4TextCentred)(x, (int16_t)(y + 4 + 20 * i), lines[i]);
}

/* 8065:10fb */
void w2c_waitForMessageInput(uint32_t text, uint8_t *menu, const uint8_t *point)
{
    W2C_CALL(w2c_l4MouseHide)();
    if (text) {
        W2C_CALL(w2c_l4DialogOpen)(5);
        W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
        W2C_CALL(w2c_l4TextCentred)(l4_word(point, 0), l4_word(point, 2), text);
    }
    W2C_CALL(w2c_l4MouseShow)();
    l4_put(menu, 0, 1);
    W2C_CALL(w2c_l5InputWait)();
    l4_put(menu, 0, 0);
    if (text) W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l5Flush)();
}

/* 8065:1160 */
void w2c_waitForTwoLineMessage(uint32_t first, uint32_t second, uint8_t *menu, const uint8_t *points)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DialogOpen)(5);
    W2C_CALL(w2c_l4Font)(2, 15, 0, 3);
    if (first) W2C_CALL(w2c_l4TextCentred)(l4_word(points, 0), l4_word(points, 2), first);
    if (second) W2C_CALL(w2c_l4TextCentred)(l4_word(points, 4), l4_word(points, 6), second);
    W2C_CALL(w2c_l4MouseShow)();
    l4_put(menu, 0, 1);
    W2C_CALL(w2c_l5InputWait)();
    l4_put(menu, 0, 0);
    W2C_CALL(w2c_l4DialogClose)();
}

/* 8065:11d1 */
void w2c_flashPanelStatusBanner(uint32_t text, int16_t ticks, const uint8_t *box, const uint8_t *colors,
    const uint8_t *side)
{
    int16_t y = l4_word(box, 2), ty = l4_word(box, 10);
    int index = 2 * l4_word(side, 0);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4Part)(25, 0, 60, l4_word(box, 4), (int16_t)(ty - y + 20), l4_word(box, 0), y);
    W2C_CALL(w2c_l4Font)(2, l4_word(colors, index), l4_word(colors, index + 16), 3);
    W2C_CALL(w2c_l4TextCentred)(l4_word(box, 8), ty, text);
    if (ticks > 0) W2C_CALL(w2c_l4Wait)(ticks);
    W2C_CALL(w2c_l4MouseShow)();
}

/* 8065:1471 */
void w2c_drawInfoDialogLines(uint32_t line0, uint32_t line1, uint32_t line2, uint32_t line3,
    uint32_t line4, uint32_t line5, uint32_t line6, const uint8_t *strings)
{
    const uint32_t lines[] = {line0, line1, line2, line3, line4, line5, line6};
    W2C_CALL(w2c_l4Font)(2, 0, 7, 1);
    W2C_CALL(w2c_l4MouseHide)();
    int titled = W2C_CALL(w2c_l5Style)() == 13;
    for (int i = titled ? 0 : 1; i <= 6; ++i) {
        if (!lines[i]) continue;
        const uint8_t *text = strings + (uint16_t)(lines[i] - 0x31359000u);
        if (!*text) continue;
        int16_t y = (int16_t)((titled ? 145 : 141) + 20 * i);
        if (i == 0) {
            int16_t width = W2C_CALL(w2c_l4TextWidthOwn)(text);
            W2C_CALL(w2c_l4Pen)(0);
            W2C_CALL(w2c_l4Rule)((int16_t)(327 - width / 2), 157, (int16_t)(width + 2));
            y = 140;
        }
        W2C_CALL(w2c_l4TextCentredOwn)(328, y, text);
    }
    W2C_CALL(w2c_l4MouseShow)();
}
