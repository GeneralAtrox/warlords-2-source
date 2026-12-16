#ifndef WARLORDS2_CLASSIC_TACTICAL_SCREEN_OPS_H
#define WARLORDS2_CLASSIC_TACTICAL_SCREEN_OPS_H

#include <stdint.h>

/* Lane 3's game-screen entry points (in_game_lanes.h) as WAR2 sees them before the
 * native screen takes them over: each call records what the original would open or
 * redraw (its globals and its text), and the game screen reads the last request and
 * shows it. Nothing here draws. */
typedef enum {
    W2C_L3_NONE,
    W2C_L3_CITY_CAPTURE,  /* 63fa:0000: the Occupy / Pillage / Sack / Raze choice */
    W2C_L3_SCREEN_REDRAW, /* 8065:011f */
    W2C_L3_WAIT_BOX,      /* 8065:10fb (one line) and 1160 (two) */
    W2C_L3_INFO_DIALOG,   /* 8065:1471: a title and six lines */
    W2C_L3_HELP_DOCUMENT, /* 8065:168d */
    W2C_L3_ARMY_SPRITE    /* 8611:08be */
} W2cLane3RequestKind;

enum { W2C_L3_LINES = 7, W2C_L3_TEXT = 80, W2C_L3_CURRENT_SIDE = 0xf };

typedef struct {
    W2cLane3RequestKind kind;
    uint32_t serial;      /* counts every request since start-up */
    int16_t capture_open; /* DS 0x0a3e */
    int16_t side;         /* DS 0x0a3a; W2C_L3_CURRENT_SIDE means the side playing */
    int16_t city;         /* DS 0x0a3c */
    int16_t draw_tactical, draw_strategic, center;
    int16_t army_type, x, y, mask;
    int lines;
    char text[W2C_L3_LINES][W2C_L3_TEXT];
} W2cLane3Request;

const W2cLane3Request *w2c_lane3LastRequest(void);
/* The game screen has shown the request: the capture choice closes (63fa:03fe and
 * 63fa:0508 clear DS 0x0a3e), others stay as the last one seen. */
void w2c_lane3RequestDone(void);

#endif
