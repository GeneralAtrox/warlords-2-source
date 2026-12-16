#include <string.h>

#include "in_game_lanes.h"
#include "tactical_screen_ops.h"

/* The Lane 3 exports of in_game_lanes.h (W2C_LANE3_IMPL). See tactical_screen_ops.h. */

static W2cLane3Request request;

const W2cLane3Request *w2c_lane3LastRequest(void)
{
    return &request;
}

void w2c_lane3RequestDone(void)
{
    if (request.kind == W2C_L3_CITY_CAPTURE)
        request.capture_open = 0;
}

static void begin(W2cLane3RequestKind kind)
{
    int16_t open = request.capture_open, side = request.side, city = request.city;
    uint32_t serial = request.serial;
    memset(&request, 0, sizeof(request));
    request.kind = kind;
    request.serial = serial + 1;
    request.capture_open = open; /* only the capture dialog and its handlers change these */
    request.side = side;
    request.city = city;
}

static void line(const char *text)
{
    if (request.lines >= W2C_L3_LINES)
        return;
    if (text) {
        strncpy(request.text[request.lines], text, W2C_L3_TEXT - 1);
        request.text[request.lines][W2C_L3_TEXT - 1] = '\0';
    }
    ++request.lines;
}

void w2c_openCityCaptureDialog(const char *t1, const char *t2, int16_t side, int16_t city)
{
    begin(W2C_L3_CITY_CAPTURE);
    request.capture_open = 1;
    request.side = side;
    request.city = city;
    line(t1);
    line(t2);
}

void w2c_redrawGameScreenAfterDialog(int16_t draw_tac, int16_t draw_strat, int16_t center)
{
    begin(W2C_L3_SCREEN_REDRAW);
    request.draw_tactical = draw_tac;
    request.draw_strategic = draw_strat;
    request.center = center;
}

void w2c_showOneLineWaitBox(const char *text)
{
    begin(W2C_L3_WAIT_BOX);
    line(text);
}

void w2c_showTwoLineWaitBox(const char *line1, const char *line2)
{
    begin(W2C_L3_WAIT_BOX);
    line(line1);
    line(line2);
}

void w2c_showSevenLineInfoDialog(const char *title, const char *l1, const char *l2,
                                 const char *l3, const char *l4, const char *l5, const char *l6)
{
    const char *all[W2C_L3_LINES] = {title, l1, l2, l3, l4, l5, l6};
    begin(W2C_L3_INFO_DIALOG);
    for (int i = 0; i < W2C_L3_LINES; ++i)
        line(all[i]);
}

void w2c_showPagedHelpDocument(const char *path)
{
    begin(W2C_L3_HELP_DOCUMENT);
    line(path);
}

void w2c_drawArmySpriteWithSideColor(int16_t side, int16_t type, int16_t x, int16_t y, int16_t mask)
{
    begin(W2C_L3_ARMY_SPRITE);
    request.side = side;
    request.army_type = type;
    request.x = x;
    request.y = y;
    request.mask = mask;
}
