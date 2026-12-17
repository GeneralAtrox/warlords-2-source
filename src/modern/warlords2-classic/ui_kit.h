#ifndef WARLORDS2_CLASSIC_UI_KIT_H
#define WARLORDS2_CLASSIC_UI_KIT_H

#include "fe_logic.h"
#include "font.h"
#include "text_lookup.h"
#include "ui_data.h"
#include "w2_screen.h"

/* The front end's drawing and widget layer, data driven like WARLORD2.EXE:
 * pictures named in FILE.DAT group 3, button sets from BUTTON.DAT with a
 * look per state taken from their source picture, areas from AREA.DAT, the
 * press-and-release rule of the original's buttons and its arrow cursor.
 * The scene is drawn into its own buffer; presenting copies it to the
 * screen and draws the cursor over it, as the original's mouse driver does. */

enum { W2C_PICTURES = 79, W2C_FONT_TEXT = 0, W2C_FONT_CHANCE36 = 1, W2C_FONT_CHANCE17 = 2 };

typedef struct {
    int width, height;
    uint8_t *pixels;
} W2cImage;

typedef struct W2cUi W2cUi;

struct W2cUi {
    W2Screen *screen;
    const char *install;
    W2cSearchEdition edition;
    const char *saves;          /* where saved games are read: the install, or WAR2 --saves */
    W2cUiData data;
    W2cStrings strings, files, errors;
    W2cText text;               /* lookups over the three tables, as 7ecb:052f */
    W2cFont fonts[3];           /* TEXT, CHANCE36, CHANCE17 as 78a8:0000 loads them */
    W2cImage pictures[W2C_PICTURES];
    W2cImage cursors;           /* STAND.PCK, twelve 16 by 16 cursors */
    char scenario_folder[9];    /* for pictures kept in <scenario>\PICS */
    uint8_t scene[W2_SCREEN_WIDTH * W2_SCREEN_HEIGHT];
    W2cButton *buttons;         /* the current screen's button set, live */
    int button_count;
    W2cArea *areas;             /* the current screen's areas, live (DS 0x168e) */
    int area_count;
    W2cShortcuts shortcuts;     /* the four menu shortcuts (545c:0427) */
    int held;                   /* index of the button held down, or -1 */
    int dirty;
    int shown_x, shown_y;       /* where the cursor was last drawn */
    uint8_t *ding;
    size_t ding_size;
    /* Headless runs end at stop_ms; tick is called after every present
     * (scripted screenshots). */
    double stop_ms;
    void (*tick)(void *context, W2cUi *ui);
    void *tick_context;
};

int w2c_uiOpen(W2cUi *ui, W2Screen *screen, const char *install);
void w2c_uiClose(W2cUi *ui);

/* Unpacked .PCK files. */
int w2c_loadImage(W2cImage *image, const char *install, const char *relative);
void w2c_freeImage(W2cImage *image);
/* A FILE.DAT group 3 picture, loaded on first use (199b:0425 picks
 * PICS\, <scenario>\PICS\ or TERRAINn\ by the picture's table flag). */
const W2cImage *w2c_uiPicture(W2cUi *ui, int id);
/* A full-screen picture kept as four 320 by 240 files (805e:092a). Rows
 * above first_row are left alone. */
int w2c_uiDrawQuarters(W2cUi *ui, int file_group, int first_row);

void w2c_uiBlit(W2cUi *ui, const W2cImage *image, int sx, int sy, int w, int h, int dx, int dy);
void w2c_uiFill(W2cUi *ui, int x, int y, int w, int h, int color);
void w2c_uiXor(W2cUi *ui, int x, int y, int w, int h, int color);
/* Font colours as 78a8:06ae takes them, then text with y the cell top. */
W2cFont *w2c_uiFont(W2cUi *ui, int font, int body, int edge, int key);
int w2c_uiText(W2cUi *ui, W2cFont *font, int x, int y, const char *text);
/* 7ecb:00d6: x is the centre; odd widths round the left edge down. */
int w2c_uiTextCentred(W2cUi *ui, W2cFont *font, int x, int y, const char *text);

/* 79fa:056a: takes a copy of a screen's button set (JOIN.DAT) and its areas;
 * every button starts hidden with look 0 and every area off (18a9:0345),
 * then the areas the set's mask names are turned on. */
int w2c_uiUseScreen(W2cUi *ui, int screen);
/* 18a9:0273 and 07ed: the last area with this id gets a new rectangle
 * (x, y, w, h), or is turned on. */
void w2c_uiAreaRect(W2cUi *ui, int id, const int16_t rect[4]);
void w2c_uiEnableArea(W2cUi *ui, int id);
W2cButton *w2c_uiButton(W2cUi *ui, int id);
/* 18a9:066e: sets the look, makes the button active and draws it. */
void w2c_uiSetLook(W2cUi *ui, int id, int look);
/* 18a9:03b3: hides the button from hit tests without drawing. */
void w2c_uiHide(W2cUi *ui, int id);
/* 18a9:0756: the topmost active button under the point, or -1. */
int w2c_uiButtonAt(const W2cUi *ui, int x, int y);
const W2cArea *w2c_uiAreaAt(const W2cUi *ui, int x, int y);

/* The original's button rule (17be:0e26, 18a9:02f1, 18a9:0189): a press on
 * a normal button shows it pressed; a press on a pressed or disabled one
 * dings. While held the look follows the mouse; a release over it returns
 * its id, anywhere else -1. */
void w2c_uiPress(W2cUi *ui, int index);
void w2c_uiTrackHeld(W2cUi *ui);
int w2c_uiRelease(W2cUi *ui);

/* Presents, then takes the next event. With none waiting it lets time pass
 * (about 5 ms) and returns W2_EVENT_NONE, the original's idle event. */
W2EventType w2c_uiNextEvent(W2cUi *ui, W2Event *event);

/* Copies the scene to the screen with the arrow cursor at the mouse. */
void w2c_uiPresent(W2cUi *ui);
/* sound_ding (7dda:0b79): SOUND\DING.8SN, 8-bit at 11000 Hz. */
void w2c_uiDing(W2cUi *ui);

#endif
