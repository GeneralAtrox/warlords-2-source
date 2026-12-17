#include <string.h>

#include "dlane25_g.h"
#include "dlane25_g_calls.h"

/* Reading the formatted text box of Deluxe 2.2.4 segment bf0b: the next word, the tag a word names and the
   hot spot under a point. */

enum { SPACE_BIT = 1, FIRST_SHOWN = 0x20, LAST_SHOWN = 0x7e, CTYPE_BIAS = 0x80 };
enum { BEFORE_WORD = 0, IN_WORD = 1, AFTER_WORD = 2 };

static uint16_t rd16(const uint8_t *block, unsigned at)
{
    return (uint16_t)(block[at] | block[at + 1] << 8);
}

static void wr16(uint8_t *block, unsigned at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[at + 1] = (uint8_t)(value >> 8);
}

/* The next character of held (index 0x102) or far (index 0x006) text; the index stops at the NUL. */
static int8_t next_held(uint8_t *box, unsigned index_at, const uint8_t *text)
{
    const uint16_t index = rd16(box, index_at);
    const int8_t c = (int8_t)text[index];
    if (c != 0)
        wr16(box, index_at, (uint16_t)(index + 1));
    return c;
}

/* 2.2.4 bf0b:0c69: reads the next word into word. A word put back (0x119) comes first and is cleared.
   Otherwise characters come from the source, inverted when coded; leading spaces are skipped, the word
   keeps the characters 0x20..0x7e and ends at the next space. At the end of the text the word read so far
   is closed and returned, or 0 when there is none (a file byte 0 is an ordinary character). Sources above 5
   read no character (DOS then tests its uninitialised stack byte); the spec keeps sources 0..5. */
uint8_t w2d_readTextWord(uint8_t *box, uint8_t *word, const uint8_t *text, const uint8_t *ctype)
{
    int16_t state = BEFORE_WORD, length = 0;
    int8_t c = 0;
    if (box[L25G_PENDING] != 0) {
        strcpy((char *)word, (const char *)box + L25G_PENDING);
        box[L25G_PENDING] = 0;
        return 1;
    }
    while (state <= IN_WORD) {
        const int8_t source = (int8_t)box[L25G_SOURCE];
        if (source >= 0 && source <= L25G_SOURCE_FAR) {
            int ended;
            if (source == L25G_SOURCE_HELD) {
                c = next_held(box, L25G_HELD_INDEX, box + L25G_HELD);
                ended = c == 0;
            } else if (source == L25G_SOURCE_FAR) {
                c = next_held(box, L25G_FAR_INDEX, text);
                ended = c == 0;
            } else {
                uint8_t byte = 0;
                ended = W2D_CALL(w2d_l25_g_fileRead)((int16_t)rd16(box, L25G_FILE), &byte, 1) == 0;
                c = (int8_t)byte;
            }
            if (ended) {
                if (length == 0)
                    return 0;
                word[length] = 0;
                return 1;
            }
            if (box[L25G_CODED] != 0)
                c = (int8_t)~c;
        }
        if (state == BEFORE_WORD && !(ctype[c + CTYPE_BIAS] & SPACE_BIT))
            state = IN_WORD;
        if (state == IN_WORD) {
            if (ctype[c + CTYPE_BIAS] & SPACE_BIT)
                state = AFTER_WORD;
            else if (c >= FIRST_SHOWN && c <= LAST_SHOWN) {
                word[length++] = (uint8_t)c;
                word[length] = 0;
            }
        }
    }
    return 1;
}

/* 2.2.4 bf0b:0df6: the code of a tag word: whole tags 1-9, then tags that may carry a value after them. */
int16_t w2d_textTagCode(const uint8_t *word)
{
    static const char *const whole[] = { "~L~", "~R~", "~C~", "~J~", "~Q~", "~H~", "~B~", "~P~", "~E~" };
    static const struct {
        const char *tag;
        int16_t code;
    } leading[] = {
        { "~GL~", 10 }, { "~GR~", 11 }, { "~GC~", 16 }, { "~TL~", 17 }, { "~TR~", 18 }, { "~TC~", 19 },
        { "~F~", 12 }, { "~COL~", 13 }, { "~S~", 14 }, { "~M~", 15 }
    };
    const char *text = (const char *)word;
    for (int16_t i = 0; i < (int16_t)(sizeof whole / sizeof whole[0]); ++i)
        if (strcmp(text, whole[i]) == 0)
            return (int16_t)(i + 1);
    for (int16_t i = 0; i < (int16_t)(sizeof leading / sizeof leading[0]); ++i)
        if (strncmp(text, leading[i].tag, strlen(leading[i].tag)) == 0)
            return leading[i].code;
    return 0;
}

/* 2.2.4 bf0b:1452: whether (x, y) is inside one of the box's hot spots (edges inclusive, 16-bit sums); the
   first one found has its name copied to name when name is not null. No hot spot list (0x145 null): 0. */
uint8_t w2d_textSpotAt(const uint8_t *box, int16_t x, int16_t y, uint8_t *name, const uint8_t *spots)
{
    if (rd16(box, L25G_SPOTS) == 0 && rd16(box, L25G_SPOTS + 2) == 0)
        return 0;
    for (int16_t i = 0; i < (int16_t)rd16(box, L25G_SPOT_COUNT); ++i) {
        const uint8_t *spot = spots + i * L25G_SPOT_SIZE;
        const int16_t left = (int16_t)rd16(spot, 0), top = (int16_t)rd16(spot, 2);
        if (left > x || (int16_t)(left + rd16(spot, 4) - 1) < x)
            continue;
        if (top > y || (int16_t)(top + rd16(spot, 6) - 1) < y)
            continue;
        if (name != 0)
            strcpy((char *)name, (const char *)spot + L25G_SPOT_NAME);
        return 1;
    }
    return 0;
}
