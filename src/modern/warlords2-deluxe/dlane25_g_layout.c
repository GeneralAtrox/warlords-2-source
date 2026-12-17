#include <string.h>

#include "dlane25_g.h"
#include "dlane25_g_calls.h"

/* Laying out one line of the formatted text box of Deluxe 2.2.4 segment bf0b. */

enum { WORDS = 20, TAGS = 3, WORD_SIZE = 25 };
enum { TAG_PAGE = 8, TAG_END = 9, TAG_FONT = 12, TAG_COLOUR = 13 };
enum { ALIGN_LEFT = 0, ALIGN_RIGHT = 1, ALIGN_JUSTIFIED = 2, ALIGN_CENTRED = 3 };
enum { PAGE_FULL = 1, TEXT_ENDED = 3, LINE_GAP = 2, DRAWING = 0, ADVANCING = 1 };

static uint16_t rd16(const uint8_t *block, unsigned at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, unsigned at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

static int16_t box_word(const uint8_t *box, unsigned at)
{
    return (int16_t)rd16(box, at);
}

static int16_t text_height(const uint8_t *box)
{
    return W2D_CALL(w2d_l25_g_textHeight)(0, box_word(box, L25G_FONT));
}

static void set_font(const uint8_t *box)
{
    W2D_CALL(w2d_l25_g_setFont)(box_word(box, L25G_FONT), box_word(box, L25G_COLOURS),
        box_word(box, L25G_COLOURS + 2), box_word(box, L25G_COLOURS + 4), box_word(box, L25G_COLOURS + 6));
}

static int16_t line_width(const uint8_t *box)
{
    return (int16_t)(box_word(box, L25G_RIGHT) - box_word(box, L25G_LEFT) + 1);
}

/* The first x of the line by the alignment (other values leave x as it was). */
static int16_t line_start(const uint8_t *box, int16_t used, int16_t x)
{
    const int16_t left = box_word(box, L25G_LEFT), right = box_word(box, L25G_RIGHT);
    switch ((int8_t)box[L25G_ALIGN]) {
    case ALIGN_LEFT:
    case ALIGN_JUSTIFIED:
        return left;
    case ALIGN_RIGHT:
        return (int16_t)(right - used + 1);
    case ALIGN_CENTRED:
        return (int16_t)((int16_t)(left + right) / 2 - used / 2);
    default:
        return x;
    }
}

/* Moves the line y down by the text height plus 2 and the extra spacing (1 a quarter, 2 a half, 3 a whole
   height); edges narrowed until a y the line has passed are restored to the box. */
static void advance_line(uint8_t *box)
{
    int16_t y = (int16_t)(box_word(box, L25G_LINE_Y) + text_height(box) + LINE_GAP);
    wr16(box, L25G_LINE_Y, (uint16_t)y);
    switch ((int8_t)box[L25G_SPACING]) {
    case 1:
        y = (int16_t)(y + text_height(box) / 4);
        break;
    case 2:
        y = (int16_t)(y + text_height(box) / 2);
        break;
    case 3:
        y = (int16_t)(y + text_height(box));
        break;
    default:
        break;
    }
    wr16(box, L25G_LINE_Y, (uint16_t)y);
    if (y > box_word(box, L25G_LEFT_UNTIL)) {
        wr16(box, L25G_LEFT_UNTIL, 0xffff);
        wr16(box, L25G_LEFT, rd16(box, L25G_X));
    }
    if (box_word(box, L25G_LINE_Y) > box_word(box, L25G_RIGHT_UNTIL)) {
        wr16(box, L25G_RIGHT_UNTIL, 0xffff);
        wr16(box, L25G_RIGHT, (uint16_t)(box_word(box, L25G_X) + box_word(box, L25G_WIDTH) - 1));
    }
}

/* Records a drawn word as a hot spot at the end of the list 0x145 points at (spots). */
static void add_spot(uint8_t *box, uint8_t *spots, int16_t x, int16_t y, int16_t width, const uint8_t *word)
{
    uint8_t *spot = spots + box_word(box, L25G_SPOT_COUNT) * L25G_SPOT_SIZE;
    wr16(spot, 0, (uint16_t)x);
    wr16(spot, 2, (uint16_t)y);
    wr16(spot, 4, (uint16_t)width);
    wr16(spot, 6, (uint16_t)text_height(box));
    strcpy((char *)spot + L25G_SPOT_NAME, (const char *)word);
    wr16(box, L25G_SPOT_COUNT, (uint16_t)(box_word(box, L25G_SPOT_COUNT) + 1));
}

/* 2.2.4 bf0b:05b5: lays out (and, with ds:0x6cdc set, draws) the next line. Words are read (bf0b:0c69) until
   the line is full; the word that does not fit is put back (0x119) with its tags (0x149..0x153). Tags
   (bf0b:0df6) before a word are kept for it (up to three, bf0b:1069 gives their codes and a value); ~E~ ends
   the page, ~P~ ends it after a word, ~F~ changes the font measured. Words are placed by the alignment
   (justified lines share the spare pixels between the spaces) and, with ds:0x6cdd set, the line y moves
   down. Returns 1 when the next line would pass the box bottom, else 3 at the end of the text or 0.
   space is ds:0x6d09 (" "); work holds the token (0x00), the tag value (0x20) and the words (0x22). */
uint8_t w2d_layoutTextLine(uint8_t *box, const uint8_t *flags, const uint8_t *space, uint8_t *spots, uint8_t *work)
{
    enum { WORK_VALUE = 0x20, WORK_WORDS = 0x22, WORK_SIZE = 0x218 };
    int16_t code[WORDS][TAGS] = { { 0 } }, value[WORDS][TAGS] = { { 0 } };
    uint8_t *token = work, *words = work + WORK_WORDS;
    int16_t used = 0, width = 0, slack = 0, gap = 0, count = 0, spaces = 0, x = 0, word_width = 0;
    uint8_t read, result = 0;
    int16_t font, space_width, extra, y, height;
    box[L25G_ENDED] = 0;
    space_width = W2D_CALL(w2d_l25_g_textWidth)(space, box_word(box, L25G_FONT));
    if (box[L25G_PENDING] != 0)
        for (int k = 0; k < TAGS; ++k) {
            code[0][k] = box_word(box, L25G_CARRIED + 2 * k);
            value[0][k] = box_word(box, L25G_CARRIED + 6);
        }
    font = box_word(box, L25G_FONT);
    while ((read = (uint8_t)W2D_CALL(w2d_l25_g_readWord)(box, token)) != 0) {
        const int16_t tag = W2D_CALL(w2d_l25_g_tagCode)(token);
        if (tag == TAG_END || (tag == TAG_PAGE && count > 0)) {
            box[L25G_ENDED] = 1;
            break;
        }
        if (tag == TAG_PAGE)
            continue;
        if (tag != 0) {
            const int16_t kind = W2D_CALL(w2d_l25_g_applyTag)(box, token, tag, work + WORK_VALUE);
            const int16_t tag_value = (int16_t)rd16(work, WORK_VALUE);
            for (int k = 0; k < TAGS; ++k)
                if (code[count][k] == 0) {
                    code[count][k] = kind;
                    value[count][k] = tag_value;
                    break;
                }
            if (tag == TAG_FONT) {
                font = tag_value;
                space_width = W2D_CALL(w2d_l25_g_textWidth)(space, font);
            }
            continue;
        }
        strcpy((char *)words + count * WORD_SIZE, (const char *)token);
        if (++count > 1) {
            strcat((char *)token, " ");
            ++spaces;
        }
        {
            const int16_t token_width = W2D_CALL(w2d_l25_g_textWidth)(token, font);
            width = (int16_t)(width + token_width);
            if (line_width(box) >= width) {
                used = (int16_t)(used + token_width);
                continue;
            }
        }
        --count;
        strcpy((char *)box + L25G_PENDING, (const char *)words + count * WORD_SIZE);
        --spaces;
        for (int k = 0; k < TAGS; ++k) {
            wr16(box, L25G_CARRIED + 2 * k, (uint16_t)code[count][k]);
            wr16(box, L25G_CARRIED + 6 + 2 * k, (uint16_t)value[count][k]);
        }
        break;
    }
    if (read == 0) {
        result = TEXT_ENDED;
        box[L25G_ENDED] = 1;
    }
    if (box[L25G_ALIGN] == ALIGN_JUSTIFIED && box[L25G_ENDED] == 0) {
        slack = (int16_t)(line_width(box) - used);
        gap = spaces >= 1 ? (int16_t)(slack / spaces) : 0;
    }
    extra = (int16_t)(slack - (int16_t)(spaces * gap));
    y = box_word(box, L25G_LINE_Y);
    x = line_start(box, used, x);
    set_font(box);
    for (int16_t i = 0; i < count; ++i) {
        const uint8_t *word = words + i * WORD_SIZE;
        for (int k = 0; k < TAGS; ++k) {
            if (code[i][k] == TAG_FONT) {
                wr16(box, L25G_FONT, (uint16_t)value[i][k]);
                set_font(box);
            } else if (code[i][k] == TAG_COLOUR) {
                wr16(box, L25G_COLOURS, (uint16_t)value[i][k]);
                set_font(box);
            }
        }
        if (flags[DRAWING] != 0) {
            W2D_CALL(w2d_l25_g_drawText)(x, y, word);
            word_width = W2D_CALL(w2d_l25_g_textWidth)(word, box_word(box, L25G_FONT));
            if (rd16(box, L25G_SPOTS) != 0 || rd16(box, L25G_SPOTS + 2) != 0)
                add_spot(box, spots, x, y, word_width, word);
        }
        x = (int16_t)(x + word_width + space_width + gap + (extra > 0));
        extra = (int16_t)(extra - 1);
    }
    if (flags[ADVANCING] != 0)
        advance_line(box);
    box[L25G_SPACING] = 0;
    height = text_height(box);
    memset(work, 0, WORK_SIZE);
    if ((int16_t)(box_word(box, L25G_LINE_Y) + height) > (int16_t)(box_word(box, L25G_Y) + box_word(box, L25G_HEIGHT) - 1))
        return PAGE_FULL;
    return result;
}
