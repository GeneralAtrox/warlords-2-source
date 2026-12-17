#include "game_dialogs.h"
#include "dialog_kit.h"
#include "dialog_draw.h"
#include "map_picture.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int w2c_dialogNextButton(W2cUi *ui, W2cMenuBar *bar, int esc_button, int enter_button)
{
    W2Event e;
    for (;;) {
        W2EventType type = w2c_uiNextEvent(ui, &e);
        switch (type) {
        case W2_EVENT_CLOSED: return W2C_DIALOG_CLOSED;
        case W2_EVENT_NONE:
            w2c_menuIdle(bar, ui);
            w2c_uiTrackHeld(ui);
            break;
        case W2_EVENT_MOVE: w2c_uiTrackHeld(ui); break;
        case W2_EVENT_LEFT_DOWN:
            if (ui->held < 0) w2c_uiPress(ui, w2c_uiButtonAt(ui, e.x, e.y));
            break;
        case W2_EVENT_LEFT_UP:
            if (ui->held >= 0) {
                int id = w2c_uiRelease(ui);
                if (id >= 0) return id;
            }
            break;
        case W2_EVENT_KEY: {
            /* 17c0:0064: the first button of the Esc list (DS 0x1528) or the
             * Enter list (DS 0x1570) that is normal acts at once, with no
             * pressed look; with a dialog open (DS 167e) the menus take no
             * keys and 17c0:03ef dings for the rest. */
            if (e.key >= 'A' && e.key <= 'Z') break;
            int id = e.key == 27 ? esc_button : e.key == 13 ? enter_button : 0;
            W2cButton *b = id ? w2c_uiButton(ui, id) : NULL;
            if (b && b->active && b->look == 1) return id;
            if (e.key != 0x181) w2c_uiDing(ui);
            break;
        }
        default: break;
        }
    }
}

/* "side N [knight|lord|warlord|unused]" with spaces or ':' between. */
static int parse_side(const char *spec, int *side, int *level)
{
    const char *p = spec + 4;
    while (*p == ' ' || *p == ':') ++p;
    if (!isdigit((unsigned char)*p)) return 0;
    *side = atoi(p);
    while (isdigit((unsigned char)*p)) ++p;
    while (*p == ' ' || *p == ':') ++p;
    static const char *const levels[] = {"knight", "lord", "warlord", "unused"};
    *level = -1;
    for (int i = 0; i < 4; ++i)
        if (!strcmp(p, levels[i])) *level = i;
    return *side >= 0 && *side < W2C_SIDES && (*level >= 0 || !*p);
}

/* What lies under a dialog in the proofs: the palette and the menu bar on
 * black. Only the dialog's own rectangle is compared with the captures. */
static int proof_screen(W2cUi *ui, W2cMenuBar *bar)
{
    char path[600];
    uint8_t rgb[16][3];
    w2c_installPath(path, sizeof(path), ui->install, "STANDARD.PAL");
    if (!w2c_loadPaletteFile(path, rgb)) return 0;
    w2_screenSetPalette(ui->screen, (const uint8_t (*)[3])rgb);
    w2c_uiFill(ui, 0, 0, W2_SCREEN_WIDTH, W2_SCREEN_HEIGHT, 0);
    w2c_menuBuild(bar, ui);
    w2c_menuDrawBar(bar, ui);
    w2c_menuEnable(bar, -1, 0);
    return 1;
}

/* 7721:019d's question (STRING 0x2d), asked before New Game leaves a game. */
static W2cScreenResult new_game_question(W2cUi *ui, W2cMenuBar *bar)
{
    const char *title = w2c_getString(&ui->text, 0x2d, 0);
    const char *lines[4] = {w2c_getString(&ui->text, 0x2d, 1), w2c_getString(&ui->text, 0x2d, 2),
                            w2c_getString(&ui->text, 0x2d, 3), w2c_getString(&ui->text, 0x2d, 4)};
    int answer = w2c_messageBox(ui, bar, title, lines);
    printf("question answered %s\n", answer == W2C_ANSWER_YES ? "OK" : answer == W2C_ANSWER_NO ? "Cancel" : "by none");
    return answer == W2C_ANSWER_CLOSED ? W2C_SCREEN_CLOSED : W2C_SCREEN_DONE;
}

W2cScreenResult w2c_dialogProof(W2cUi *ui, W2cNewGame *game, const char *spec)
{
    int side = 0, level = -1, options = !strcmp(spec, "options"), question = !strcmp(spec, "newgame");
    if (!options && !question && (strncmp(spec, "side", 4) || !parse_side(spec, &side, &level))) {
        fprintf(stderr, "--dialog takes \"options\", \"newgame\" or \"side N [knight|lord|warlord|unused]\"\n");
        return W2C_SCREEN_MISSING;
    }
    if (!w2c_readScenario(ui->install, 3, &game->record) || !w2c_newGameLoad(ui->install, game) ||
        !w2c_readOptions(ui->install, ui->edition, game->options))
        return W2C_SCREEN_MISSING;
    if (level >= 0) {
        /* 7ba0:0a53 cycles a side this way; the scenario's copy follows. */
        game->sides[side].controller = W2C_COMPUTER;
        game->sides[side].level = level;
        game->scenario_data[0xd0 + 2 * side] = W2C_COMPUTER;
        game->scenario_data[0xc0 + 2 * side] = (uint8_t)level;
    }
    W2cMenuBar bar;
    memset(&bar, 0, sizeof(bar));
    W2cScreenResult r = W2C_SCREEN_MISSING;
    if (proof_screen(ui, &bar))
        r = question  ? new_game_question(ui, &bar)
            : options ? w2c_runGameOptions(ui, &bar, game)
                      : w2c_runSetupSide(ui, &bar, game, side);
    printf("--dialog %s: %s\n", spec, r == W2C_SCREEN_DONE ? "closed by its button" : "ended");
    if (r == W2C_SCREEN_DONE) {
        if (options) {
            printf("options");
            for (int i = 0; i < W2C_GAME_OPTIONS; ++i) printf(" %d", game->options[i]);
            printf("\n");
        } else if (!question)
            printf("side %d: \"%s\", leader %d\n", side, game->sides[side].name, game->sides[side].leader);
        /* The headless run goes on to its end so later shots still come. */
        W2Event e;
        while (w2c_uiNextEvent(ui, &e) != W2_EVENT_CLOSED) {}
    }
    w2c_menuFree(&bar);
    return r;
}
