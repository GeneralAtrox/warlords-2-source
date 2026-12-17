#include <stdio.h>
#include <string.h>

#include "dlane25_d.h"

/* Army figures and side shields (Deluxe 2.2.4 bb3d:0bb1 and bb3d:0ed2). Pictures: 0x6f badges and digits,
   0x76 the sides' shields and banners, 0x79 the neutral ones, 0x7a + side the army cells (0x83 another set),
   0xc8 the shields of the negative sides. */

enum { PIC_BADGES = 0x6f, PIC_SHIELDS = 0x76, PIC_NEUTRAL = 0x79, PIC_ARMIES = 0x7a, PIC_ALTERNATE = 0x83,
       PIC_SPECIAL = 0xc8 };
enum { NEUTRAL = 8, NEUTRAL_OLD = 0xf, SHIELD_TYPE = 0x1e, SHIELD_KIND = 9 };

/* One sprite: bitmap 0 is the screen. */
static void blit(int16_t source, int16_t sx, int16_t sy, int16_t w, int16_t h, int16_t bitmap, int16_t x,
    int16_t y)
{
    if (!bitmap)
        W2D_CALL(w2d_l25_d_transScreen)(source, sx, sy, w, h, x, y);
    else
        W2D_CALL(w2d_l25_d_trans)(source, sx, sy, w, h, bitmap, x, y);
}

/* Side 15, 8 or a negative side: the neutral pictures (jump table bb3d:134f). */
static void neutral_shield(int16_t side, int16_t kind, int16_t bitmap, int16_t x, int16_t y)
{
    switch ((uint16_t)kind) {
    case 0:
        blit(PIC_NEUTRAL, 0, 0, 8, 8, bitmap, x, y);
        break;
    case 3:
    case 4:
        if (side < -1)
            blit(PIC_SPECIAL, (int16_t)(-(side + 2) * 0x1a), 0, 0x1a, 0x1b, bitmap, x, y);
        else
            blit(PIC_NEUTRAL, 9, 0, 0x28, 0x28, bitmap, x, y);
        break;
    case 5:
        blit(PIC_NEUTRAL, side == -1 ? 0x50 : 0x31, 0, 0x1f, 0x24, bitmap, x, y);
        break;
    case 7:
        blit(PIC_NEUTRAL, 0, 8, 9, 0xa, bitmap, x, y);
        break;
    default:
        break;
    }
}

/* 2.2.4 bb3d:0ed2: a side's shield or banner of one of ten kinds at x, y (jump table bb3d:133b for the sides). */
void w2d_drawSideShield(int16_t side, int16_t kind, int16_t bitmap, int16_t x, int16_t y)
{
    if (side == NEUTRAL_OLD || side < 0 || side == NEUTRAL) {
        neutral_shield(side, kind, bitmap, x, y);
        return;
    }
    switch ((uint16_t)kind) {
    case 0:
        blit(PIC_SHIELDS, (int16_t)(side * 8 + 0x138), 0, 8, 8, bitmap, x, y);
        break;
    case 1:
        blit(PIC_SHIELDS, (int16_t)(side * 0xb + 0x118), 0x10, 0xb, 0xe, bitmap, x, y);
        break;
    case 6:
        blit(PIC_BADGES, 0x1cf, 0x1e, 0x20, 7, bitmap, x, y);
        x = (int16_t)(x + 9);
        y = (int16_t)(y + 7);
        /* fall through: the banner on its pole */
    case 2:
        blit(PIC_SHIELDS, (int16_t)(side * 0xd + 0xd0), 0, 0xd, 0xf, bitmap, x, y);
        break;
    case 3:
        blit(PIC_NEUTRAL, 0x6f, 0, 0x28, 0x28, bitmap, x, y);
        blit(PIC_SHIELDS, (int16_t)(side * 0x1a), 0, 0x1a, 0x1b, bitmap, (int16_t)(x + 7), (int16_t)(y + 7));
        break;
    case 4:
        blit(PIC_SHIELDS, (int16_t)(side * 0x1a), 0, 0x1a, 0x1b, bitmap, x, y);
        break;
    case 5:
        blit(PIC_SHIELDS, (int16_t)(side * 0x1f), 0x1b, 0x1f, 0x24, bitmap, x, y);
        break;
    case 7:
        blit(PIC_SHIELDS, (int16_t)(side * 9 + 0xd0), 0xf, 9, 0xa, bitmap, x, y);
        break;
    case 8:
        blit(PIC_SHIELDS, (int16_t)(side * 8 + 0x138), 8, 8, 8, bitmap, x, y);
        break;
    case 9:
        blit(PIC_SHIELDS, (int16_t)(side * 16 + 0xf8), 0x22, 0x10, 0x1d, bitmap, x, y);
        break;
    default:
        break;
    }
}

/* Layout 2 draws the fourth number as 7x7 digits from x+8, y+31. */
static void draw_figures(const char *text, int16_t bitmap, int16_t x, int16_t y)
{
    for (int16_t k = 0; (int16_t)strlen(text) > k; ++k) {
        const int16_t column = (int16_t)(((int16_t)(signed char)text[k] - '0') * 8 + 0xf7);
        blit(PIC_BADGES, column, 0x1f, 7, 7, bitmap, x, y);
        x = (int16_t)(x + 8);
    }
}

/* 2.2.4 bb3d:0bb1: an army figure at x, y with its medal badge and, in layout 2, its fourth number. The byte
   arguments medal, layout and flag are tested by their low bytes. */
void w2d_drawArmyIcon(int16_t type, int16_t side, int16_t bitmap, int16_t x, int16_t y, int16_t first,
    int16_t second, int16_t fourth, int16_t third, int16_t medal, int16_t layout, int16_t flag)
{
    const uint8_t badge = (uint8_t)medal, form = (uint8_t)layout;
    const int16_t down = form == 1 ? 0x14 : 0;
    int16_t at_x[4], at_y[4];
    char text[4][10];
    if (side == NEUTRAL_OLD)
        side = NEUTRAL;
    for (int16_t i = 0; i < 4; ++i) {
        at_x[i] = x;
        at_y[i] = (int16_t)(y + i * 10 + (i >= 2 ? 0x24 : 0));
        if (form == 2)
            at_y[i] = (int16_t)(at_y[i] - 0x14);
    }
    if (form) {
        snprintf(text[0], sizeof text[0], "%02d", first);
        snprintf(text[1], sizeof text[1], "%02d", second);
        snprintf(text[2], sizeof text[2], "%02d", third);
        snprintf(text[3], sizeof text[3], "%02d", fourth);
        for (int16_t i = 0; i < 4; ++i) {
            if (form != 2 || i < 3)
                continue;
            draw_figures(text[i], bitmap, (int16_t)(at_x[i] + 8), (int16_t)(at_y[i] - 0xf));
        }
    }
    if (badge) {
        const int16_t column = badge == 1 && type == -1 ? 0x1d7 : (int16_t)((badge - 1) * 32 + 0xb7);
        blit(PIC_BADGES, column, 0, 0x20, 0x1e, bitmap, x, (int16_t)(y + down));
    }
    if (type < 0)
        return;
    if (type == SHIELD_TYPE) {
        W2D_CALL(w2d_l25_d_shield)(side, SHIELD_KIND, bitmap, (int16_t)(x + 8),
            (int16_t)(y + (form == 1 ? 0x15 : 1)));
        return;
    }
    const int16_t source = (uint8_t)flag ? PIC_ALTERNATE : (int16_t)(side + PIC_ARMIES);
    blit(source, (int16_t)(type % 16 * 32), (int16_t)(type / 16 * 0x1e), 0x20, 0x1d, bitmap, x, (int16_t)(y + down));
}
