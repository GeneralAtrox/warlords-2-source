#include "dlane21_api.h"
#include "block_hooks.h"
#include "dlane21_calls.h"
#include <string.h>

/* DOS records use little-endian, often unaligned fields. */
#define W(p, off) (*(uint16_t *)(void *)(&(p)[off]))
#define S(p, off) ((int16_t)W(p, off))
#define D(p, off) (*(uint32_t *)(void *)(&(p)[off]))
#define LO(x) ((uint16_t)(x))
#define HI(x) ((uint16_t)((uint32_t)(x) >> 16))
#include "dlane7_api.h"

/* 896e:0000  War3/Help.cpp:34. DOS opens dialog 35, parses the topic at (1,2), waits and closes. */
void w2d_openHelpTopic(uint16_t file, uint16_t topic, uint16_t index, uint16_t *calls)
{
    w2d_l21_openDialog(calls, 1, 35, 0x39, 0x43d4, 0x3e, 0x43d4, 0x2a, 0x43d4, 0x2f, 0x43d4, 0x34, 0x43d4);
    w2d_l21_readTopic(calls, 2, file, topic, index, 1, 2);
    w2d_l21_shadow(calls, 3);
    w2d_l21_waitUI(calls, 4);
    w2d_l21_closeDialog(calls, 5);
}

/* 896e:0051  War3/Help.cpp:34 topic family. Parse # markers, fonts, color fields, images and three text alignments. */
void w2d_renderHelpTopic(uint16_t group, uint16_t topic, uint16_t item, uint16_t x, uint16_t y, uint16_t *origin, uint16_t *pageId, uint32_t *workspace, uint32_t *buffer, uint8_t *text, uint8_t *colors, uint16_t *calls)
{
    origin[1] = x;
    origin[0] = y;
    uint16_t file = w2d_l21_openResource(calls, 1, group, topic, item, 0x8001);
    if ((int16_t)file < 0)
        return;
    uint8_t *storage = w2c_blockAlloc(32768);
    *pageId = w2d_l21_getPage(calls, 2);
    *workspace = *buffer;
    if (*workspace) {
        uint16_t size = w2d_l21_fileSize(calls, 3, file);
        w2d_l21_mapPage(calls, 4, *pageId);
        w2d_l21_readData(calls, 5, file, LO(*workspace), HI(*workspace), size);
        uint16_t font = 0, color = 0, pos = 0;
        for (;;) {
            w2d_l21_mapPage(calls, 4, *pageId);
            while (text[pos++] != '#')
                ;
            uint8_t op = text[pos++];
            if (op == 'E')
                break;
            if (op == 'T' || op == 'H') {
                font = op == 'T' ? 3 : 4;
                color = 127;
            } else if (op == 'F') {
                uint16_t n;
                w2d_helpReadNumber(&n, &pos, text);
                color = LO((int8_t)colors[n]);
                font = 3;
            } else if (op == 'G') {
                uint16_t box[4], id, point[2];
                w2d_helpReadBox(box, &pos, text);
                w2d_helpReadNumber(&id, &pos, text);
                w2d_helpReadPoint(point, &pos, text, origin);
                w2d_l21_drawHelp(calls, 6, id, box[0], box[1], box[2], box[3], point[0], point[1]);
            } else if (op == 'C' || op == 'L' || op == 'R') {
                uint16_t point[2];
                uint8_t label[80];
                w2d_helpReadPoint(point, &pos, text, origin);
                w2d_helpReadString(label, &pos, text);
                w2d_l21_helpText(calls, 7, font, point[0], point[1], 0xfd92, 0xb200, color, 35, 40, 32,
                          op == 'C' ? 1 : op == 'L' ? 0 : 2);
            }
        }
        w2d_l21_releasePage(calls, 8, *pageId);
        w2c_blockFree(storage);
        w2d_l21_closeIndex(calls, 9, file);
    }
}

/* 896e:0281  Dispatch codes 4, 8, 16 and 62. The last surrounds image 108 with palette changes. */
void w2d_helpIllustration(int16_t kind, uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t x, uint16_t y, uint16_t *calls)
{
    uint16_t image;
    switch (kind) {
    case 4: image = 108; break;
    case 8: image = 111; break;
    case 16: image = 122; break;
    case 62: image = 108; w2d_l21_helpPalette(calls, 1, 108, 0x1c98, 0x4573); break;
    default: return;
    }
    w2d_l21_helpImage(calls, 2, image, a, b, c, d, x, y);
    if (kind == 62)
        w2d_l21_helpPalette(calls, 1, 108, 0x1ca1, 0x4573);
}

/* 896e:033d  Consume three signed ASCII bytes and advance only the offset of the far cursor. */
void w2d_helpReadNumber(uint16_t *out, uint16_t *pos, uint8_t *text)
{
    int8_t *p = (int8_t *)&text[*pos];
    *out = LO((p[0] - '0') * 100 + (p[1] - '0') * 10 + p[2] - '0');
    *pos += 3;
}

/* 896e:0386  Read four separated three-digit fields, skipping both delimiters. */
void w2d_helpReadBox(uint16_t *out, uint16_t *pos, uint8_t *text)
{
    for (int i = 0; i < 4; ++i) {
        ++*pos;
        w2d_helpReadNumber(&out[i], pos, text);
    }
    ++*pos;
}

/* 896e:0403  Read a pair and add help origin X then Y. */
void w2d_helpReadPoint(uint16_t *out, uint16_t *pos, uint8_t *text, uint16_t *origin)
{
    for (int i = 0; i < 2; ++i) {
        ++*pos;
        w2d_helpReadNumber(&out[i], pos, text);
    }
    ++*pos;
    out[0] += origin[1];
    out[1] += origin[0];
}

/* 896e:0459  Skip the delimiter and copy bytes up to the pipe. Keep the source cursor on the delimiter and append NUL. */
void w2d_helpReadString(uint8_t *out, uint16_t *pos, uint8_t *text)
{
    int i = 0;
    ++*pos;
    while (text[*pos] != '|') {
        out[i++] = text[*pos];
        ++*pos;
    }
    out[i] = 0;
}

/* 896e:0491  War3/Help.cpp:94 refresh. DOS also enables control 1. */
void w2d_helpLegal(uint16_t *calls)
{
    w2d_l21_button(calls, 1, 1, 0);
    w2d_l21_refresh(calls, 2);
}

/* 896e:04a7  War3/Help.cpp:57 event family. DOS handles F1 for type 5 and accepts type 9. */
int16_t w2d_helpEvent(uint16_t *event, uint16_t *calls)
{
    if (event[0] == 5) {
        if (event[1] == 0xf1)
            w2d_l21_helpKey(calls, 1);
        return 0;
    }
    return event[0] == 9;
}

/* 896e:04e2  War3/Help.cpp:105 arrow. Same instructions as 7c1f:0961. */
void w2d_helpCursor(uint16_t *calls)
{
    w2d_optionsCursor(calls);
}

/* 896e:04ef  War3/Help.cpp:117. Only flag 16 calls the shadow routine. */
void w2d_helpPrePost(int16_t flag, uint16_t *calls)
{
    if (flag == 16)
        w2d_l21_shadow(calls, 1);
}

/* 896e:0533  Empty far callback. Prologue and epilogue only. */
void w2d_helpDraw(void)
{
    return;
}
