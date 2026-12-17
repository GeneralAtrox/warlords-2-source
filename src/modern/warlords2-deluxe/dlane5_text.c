#include "dlane5_ui.h"

typedef struct {
    uint32_t pixels, font;
    int16_t pitch, x, y;
    const uint8_t *text;
    int screen;
} TextTarget;

static void glyphs(const TextTarget *dst, int dx, int dy, int16_t body)
{
    int16_t x = (int16_t)(dst->x + dx), y = (int16_t)(dst->y + dy);
    if (dst->screen)
        W2D_CALL(w2d_l5_drawScreen)(x, y, dst->text, dst->font, body);
    else
        W2D_CALL(w2d_l5_drawBuffer)(dst->pixels, dst->pitch, x, y, dst->text, dst->font, body);
}

/* Both DOS targets emit the same shadow, raised edge and bold passes. */
static void drawStyled(const TextTarget *dst, int16_t face, int16_t edge, int16_t shade, int16_t flags)
{
    if (flags & 1) {
        W2D_CALL(w2d_l5_color)(edge);
        glyphs(dst, 1, 1, 0);
    }
    if (flags & 2) {
        W2D_CALL(w2d_l5_color)(edge);
        glyphs(dst, -1, -1, 0);
    }
    if (flags & 32) {
        W2D_CALL(w2d_l5_color)(edge);
        glyphs(dst, -1, -1, 0);
        glyphs(dst, 0, -1, 0);
        W2D_CALL(w2d_l5_color)(shade);
        glyphs(dst, 0, 1, 0);
        glyphs(dst, 1, 1, 0);
    }
    W2D_CALL(w2d_l5_color)(face);
    glyphs(dst, 0, 0, 1);
    if (flags & 4) {
        W2D_CALL(w2d_l5_color)(face);
        glyphs(dst, 1, 0, 1);
    }
}

static int16_t alignedX(int16_t x, int16_t width, int16_t align)
{
    if (align == 1)
        return (int16_t)(x - width / 2);
    return align == 2 ? (int16_t)(x - width) : x;
}

int16_t w2d_drawBitmapText(int16_t bitmap, int16_t font, int16_t x, int16_t y, const uint8_t *text, int16_t face, int16_t edge, int16_t shade, int16_t flags, int16_t align, uint32_t *pixels, int16_t *pitch)
{
    if (W2D_CALL(w2d_l5_loadPic)(bitmap))
        return 13;
    return W2D_CALL(w2d_l5_render)(*pixels, *pitch, font, x, y, text, face, edge, shade, flags, align);
}

int16_t w2d_drawBufferText(uint32_t pixels, int16_t pitch, int16_t font, int16_t x, int16_t y, const uint8_t *text, int16_t face, int16_t edge, int16_t shade, int16_t flags, int16_t align, uint32_t *address)
{
    TextTarget dst;
    int16_t saved;
    if (!text || !*text)
        return 0;
    saved = W2D_CALL(w2d_l5_getColor)();
    if (!W2D_CALL(w2d_l5_fontData)(7, font, 0))
        return 18;
    dst.pixels = pixels;
    dst.pitch = pitch;
    dst.font = *address;
    dst.x = alignedX(x, W2D_CALL(w2d_l5_textWidth)(text, dst.font), align);
    dst.y = y;
    dst.text = text;
    dst.screen = 0;
    drawStyled(&dst, face, edge, shade, flags);
    W2D_CALL(w2d_l5_color)(saved);
    return 0;
}

int16_t w2d_drawScreenText(int16_t font, int16_t x, int16_t y, const uint8_t *text, int16_t face, int16_t edge, int16_t shade, int16_t flags, int16_t align, uint32_t *address, int16_t *origin, uint8_t *mode, int16_t *fallback, int16_t *handle)
{
    int16_t width, height, hidden, saved;
    TextTarget dst;
    if (!text || !*text)
        return 0;
    if (!W2D_CALL(w2d_l5_fontData)(7, font, 0))
        return 18;
    dst.font = *address;
    width = W2D_CALL(w2d_l5_textWidth)(text, dst.font);
    height = W2D_CALL(w2d_l5_textHeight)(text, dst.font);
    x = alignedX(x, width, align);
    hidden = W2D_CALL(w2d_l5_intersects)((int16_t)(x - 1), (int16_t)(y - 1),
                         (int16_t)(x + width + 1), (int16_t)(y + height + 1));
    x = (int16_t)(x + origin[0]);
    y = (int16_t)(y + origin[1]);
    saved = W2D_CALL(w2d_l5_getColor)();
    if (hidden)
        W2D_CALL(w2d_l5_hide)();
    if (*mode == 0) {
        dst.x = x;
        dst.y = y;
        dst.text = text;
        dst.screen = 1;
        dst.pixels = 0;
        dst.pitch = 0;
        drawStyled(&dst, face, edge, shade, flags);
    } else if (*mode == 1) {
        int16_t skip = 0;
        uint32_t pixels = W2D_CALL(w2d_l5_lock)(*handle);
        uint16_t off = (uint16_t)pixels;
        width = (int16_t)(width + 2);
        height = (int16_t)(height + 2);
        W2D_CALL(w2d_l5_clear)(pixels, 0, (int16_t)(width * height));
        W2D_CALL(w2d_l5_render)(pixels, width, font, 1, 1, text, face ? face : *fallback,
                edge ? edge : *fallback, shade ? shade : *fallback, flags, 0);
        --x;
        --y;
        if (y < 0) {
            y = 0;
            off = (uint16_t)(off + width);
            --height;
        }
        if (x < 0) {
            x = 0;
            ++off;
            --width;
            skip = 1;
        }
        W2D_CALL(w2d_l5_move)((int16_t)(x - origin[0]), (int16_t)(y - origin[1]));
        W2D_CALL(w2d_l5_put)((pixels & 0xffff0000UL) | off, width, height, skip);
        W2D_CALL(w2d_l5_unlock)(*handle);
    }
    if (hidden)
        W2D_CALL(w2d_l5_show)();
    W2D_CALL(w2d_l5_color)(saved);
    return 0;
}
