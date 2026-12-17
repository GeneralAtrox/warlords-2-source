/* Full interactive 256-color SVGA in-game modals and turn loop for Warlords II Deluxe.
 * Handles army selection, movement, combat resolution, city conquest (occupy/pillage/
 * sack/raze), city production, empire/diplomacy status, next-army cycling, end-turn
 * computer warlord progression, later hero offers, and victory/defeat dialogs. */
#include "dlane_fe.h"
#include "saved_player.h"
#include "first_turn.h"
#include <stdio.h>
#include <string.h>

static void draw_box(int x, int y, int w, int h, const char *title)
{
    fe_rect(x - 2, y - 2, w + 4, h + 4, 95);
    fe_rect(x, y, w, h, 0);
    fe_rect(x, y, w, 24, 1);
    fe_text(x + 8, y + 4, w - 16, title, 255);
}

static int wait_key_or_click(int *mx, int *my)
{
    for (;;) {
        W2Event e;
        W2EventType t = w2_screenNextEvent(fe.screen, &e);
        if (t == W2_EVENT_CLOSED) return -1;
        if (t == W2_EVENT_KEY) return e.key;
        if (t == W2_EVENT_LEFT_DOWN) {
            if (mx) *mx = e.x;
            if (my) *my = e.y;
            return 0x1000;
        }
        if (t == W2_EVENT_NONE)
            w2_screenWaitUntil(fe.screen, w2_screenMillis(fe.screen) + 16);
    }
}

static void show_notice(const W2DFeGameHost *h, const char *title, const char *line1, const char *line2)
{
    h->blit_present(h->ctx);
    draw_box(70, 140, 260, 120, title);
    if (line1) fe_text(80, 176, 240, line1, 255);
    if (line2) fe_text(80, 200, 240, line2, 95);
    fe_text(80, 232, 240, "Enter / Click   Continue", 95);
    w2_screenPresent(fe.screen);
    if (w2_screenHeadless(fe.screen)) return;
    int mx = 0, my = 0;
    for (;;) {
        int k = wait_key_or_click(&mx, &my);
        if (k < 0 || k == 13 || k == 27 || k == ' ' || k == 0x1000) break;
    }
}

static void fe_city_modal(const W2DFeGameHost *h, int city_idx)
{
    W2DSavedCitySession *s = h->session;
    if (city_idx < 0 || city_idx >= s->game.city_count) return;
    if (!w2d_selectSavedCity(s, (int16_t)city_idx)) return;
    for (;;) {
        const uint8_t *c = s->game.cities[city_idx].bytes;
        char header[64], row[80];
        snprintf(header, sizeof(header), "City: %.16s (Def %d)", (const char *)c + 4, (int)c[20]);
        h->blit_present(h->ctx);
        draw_box(50, 90, 300, 220, header);
        for (int slot = 0; slot < 4; ++slot) {
            int unit = (int8_t)c[22 + slot];
            int turns = (int8_t)c[26 + slot];
            int active = unit >= 0 && (int8_t)c[44] == unit && (int8_t)c[45] > 0;
            if (unit >= 0) {
                snprintf(row, sizeof(row), "[%d] Unit %2d  (%d turn%s)%s",
                         slot + 1, unit, turns, turns == 1 ? "" : "s",
                         active ? "  <PRODUCING>" : "");
                fe_text(62, 126 + slot * 26, 276, row, active ? 255 : 95);
            } else {
                snprintf(row, sizeof(row), "[%d] -- empty slot --", slot + 1);
                fe_text(62, 126 + slot * 26, 276, row, 7);
            }
        }
        fe_text(62, 240, 276, "[1-4] Produce   [S] Stop   [Enter/Esc] Done", 255);
        w2_screenPresent(fe.screen);
        if (w2_screenHeadless(fe.screen)) return;
        int mx = 0, my = 0;
        int k = wait_key_or_click(&mx, &my);
        if (k < 0 || k == 13 || k == 27) break;
        if (k >= '1' && k <= '4') {
            int slot = k - '1';
            if ((int8_t)c[22 + slot] >= 0)
                w2d_chooseCityProduction(&s->production, (int16_t)slot);
        } else if (k == 's' || k == 'S' || k == '0') {
            w2d_stopCityProduction(&s->production);
        } else if (k == 0x1000) {
            if (my >= 122 && my < 226 && mx >= 50 && mx < 350) {
                int slot = (my - 122) / 26;
                if (slot >= 0 && slot < 4 && (int8_t)c[22 + slot] >= 0)
                    w2d_chooseCityProduction(&s->production, (int16_t)slot);
            } else break;
        }
    }
}

static void fe_conquest_modal(const W2DFeGameHost *h)
{
    W2DSavedCitySession *s = h->session;
    static const char *const names[4] = {"[O] Occupy", "[P] Pillage", "[S] Sack", "[R] Raze"};
    static const char keys[4] = {'o', 'p', 's', 'r'};
    unsigned mask = w2d_victoryLegal(&s->world);
    for (;;) {
        h->blit_present(h->ctx);
        draw_box(60, 120, 280, 175, "City Captured!");
        for (int i = 0; i < 4; ++i) {
            if (mask & (1u << i))
                fe_text(80, 156 + i * 24, 240, names[i], 255);
        }
        fe_text(80, 264, 240, "Choose action (O / P / S / R)", 95);
        w2_screenPresent(fe.screen);
        if (w2_screenHeadless(fe.screen)) {
            w2d_finishLocalConquest(s, W2D_OCCUPY);
            return;
        }
        int mx = 0, my = 0;
        int k = wait_key_or_click(&mx, &my);
        if (k < 0) return;
        int chosen = -1;
        for (int i = 0; i < 4; ++i) {
            if ((mask & (1u << i)) && (k == keys[i] || k == keys[i] - 32))
                chosen = i;
        }
        if (chosen < 0 && k == 0x1000 && mx >= 60 && mx < 340 && my >= 152 && my < 252) {
            int row = (my - 152) / 24;
            if (row >= 0 && row < 4 && (mask & (1u << row))) chosen = row;
        }
        if (chosen >= 0 && w2d_finishLocalConquest(s, (W2DConquestChoice)(chosen + 1))) {
            if (chosen == 0 && s->world.panel.city >= 0)
                fe_city_modal(h, s->world.panel.city);
            return;
        }
    }
}

static void fe_diplomacy_modal(const W2DFeGameHost *h)
{
    W2DSavedCitySession *s = h->session;
    int16_t cities[8] = {0};
    int armies[8] = {0};
    w2d_countCitiesBySide(s->game.cities, s->game.city_count, cities);
    for (int i = 0; i < s->map.army_count; ++i)
        if (s->map.armies[i].owner >= 0 && s->map.armies[i].owner < 8)
            armies[s->map.armies[i].owner]++;
    h->blit_present(h->ctx);
    draw_box(36, 70, 328, 260, "Empire Status & Diplomacy");
    for (int i = 0; i < 8; ++i) {
        if (!w2d_savedWord(s->player->state + 0x137 + 2 * i)) continue;
        char row[80];
        snprintf(row, sizeof(row), "%-14.14s  C:%2d  A:%3d  G:%5d",
                 (const char *)s->player->state + i * 20, cities[i], armies[i], s->game.gold[i]);
        fe_text(46, 102 + i * 24, 308, row, i == s->world.side ? 255 : 95);
    }
    fe_text(46, 304, 308, "Enter / Esc / Click   Close", 95);
    w2_screenPresent(fe.screen);
    if (w2_screenHeadless(fe.screen)) return;
    int mx = 0, my = 0;
    for (;;) {
        int k = wait_key_or_click(&mx, &my);
        if (k < 0 || k == 13 || k == 27 || k == 'd' || k == 'D' || k == 0x1000) break;
    }
}

static void fe_engage_encounter(const W2DFeGameHost *h)
{
    W2DSavedCitySession *s = h->session;
    W2DPoint pt = s->player->orders.encounter;
    int16_t res = w2d_attackSelectedSquare(s, pt.x, pt.y);
    if (res < 0) return;
    char l1[64], l2[64];
    int atk_left = 0, def_left = 0;
    for (int i = 0; i < s->player->last_battle.attackers.count; ++i)
        atk_left += s->player->last_battle.attackers.alive[i] != 0;
    for (int i = 0; i < s->player->last_battle.defenders.count; ++i)
        def_left += s->player->last_battle.defenders.alive[i] != 0;
    snprintf(l1, sizeof(l1), res ? "Battle won at (%d,%d)!" : "Attack repulsed at (%d,%d).", pt.x, pt.y);
    snprintf(l2, sizeof(l2), "Attackers left: %d   Defenders left: %d", atk_left, def_left);
    h->redraw(h->ctx, *h->center);
    show_notice(h, res ? "Battle Victory" : "Battle Defeat", l1, l2);
    if (s->world.active) fe_conquest_modal(h);
    h->redraw(h->ctx, *h->center);
    h->frame(h->ctx);
}

static void fe_end_turn(const W2DFeGameHost *h)
{
    W2DSavedCitySession *s = h->session;
    if (!w2d_endScenarioTurn(s)) {
        show_notice(h, "Turn Handoff", "End-turn completed current side.", NULL);
        return;
    }
    int guard = 0;
    while (s->player->turn_dialog == W2D_COMPUTER_OPENING && guard++ < 16) {
        char msg[64];
        snprintf(msg, sizeof(msg), "Computer turn: %.20s...", (const char *)s->player->state + s->world.side * 20);
        h->status(h->ctx, msg, NULL);
        w2_screenPresent(fe.screen);
        w2d_stepComputerTurn(s, fe.root);
        if (!w2d_endScenarioTurn(s)) break;
        if (w2d_savedWord(s->player->state + 0x15b)) break;
    }
    if (w2d_savedWord(s->player->state + 0x15b)) {
        char win[64];
        snprintf(win, sizeof(win), "%.20s has conquered the realm!",
                 (const char *)s->player->state + s->world.side * 20);
        show_notice(h, "Total Victory!", win, "Press Enter to continue.");
    } else if (s->turn > 1) {
        int cities = 0;
        uint32_t seed = s->player->seed;
        int price = w2d_laterHeroOfferPrice(s, &seed, &cities);
        if (price > 0 && w2d_prepareInstalledLaterHeroOffer(s, fe.root, price, cities, seed)) {
            char l1[64], l2[64];
            snprintf(l1, sizeof(l1), "%s offers to join for %d gold!", s->player->hero_name, price);
            snprintf(l2, sizeof(l2), "[Y/Enter] Hire   [N/Esc] Decline");
            h->blit_present(h->ctx);
            draw_box(60, 140, 280, 120, "Hero Offer");
            fe_text(70, 176, 260, l1, 255);
            fe_text(70, 208, 260, l2, 95);
            w2_screenPresent(fe.screen);
            int accept = 1;
            if (!w2_screenHeadless(fe.screen)) {
                int mx = 0, my = 0;
                for (;;) {
                    int k = wait_key_or_click(&mx, &my);
                    if (k == 'y' || k == 'Y' || k == 13) { accept = 1; break; }
                    if (k == 'n' || k == 'N' || k == 27 || k < 0) { accept = 0; break; }
                }
            }
            w2d_answerLaterHero(s, accept);
        } else {
            w2d_runLocalCityProduction(&s->production, s->turn);
        }
    }
    h->redraw(h->ctx, *h->center);
    h->frame(h->ctx);
}

static void fe_next_army(const W2DFeGameHost *h)
{
    W2DSavedCitySession *s = h->session;
    int start = s->map.selected ? (int)(s->map.selected - s->map.armies) : -1;
    for (int step = 1; step <= s->map.army_count; ++step) {
        int idx = (start + step) % s->map.army_count;
        const W2DArmy *a = &s->map.armies[idx];
        if (a->owner == s->world.side && a->movement > 0 && w2d_selectSavedArmy(s, (int16_t)idx)) {
            h->redraw(h->ctx, a->position);
            h->status(h->ctx, "Selected next army", a);
            return;
        }
    }
    h->status(h->ctx, "No armies with movement left", NULL);
}

int fe_handleGameKey(const W2DFeGameHost *h, int key)
{
    W2DSavedCitySession *s = h->session;
    if (key == 'n' || key == 'N') { fe_next_army(h); return 1; }
    if (key == 'e' || key == 'E') { fe_end_turn(h); return 1; }
    if (key == 'd' || key == 'D' || key == 'r' || key == 'R') { fe_diplomacy_modal(h); return 1; }
    if (key == 'c' || key == 'C') {
        int city = -1;
        if (s->map.selected)
            city = w2d_getCityAt(s->game.movement_cities, s->game.city_count,
                                 s->map.selected->position.x, s->map.selected->position.y);
        if (city < 0) {
            for (int i = 0; i < s->game.city_count; ++i)
                if (s->game.cities[i].bytes[21] == s->world.side) { city = i; break; }
        }
        if (city >= 0) fe_city_modal(h, city);
        h->frame(h->ctx);
        return 1;
    }
    return 0;
}

void fe_handleGameClick(const W2DFeGameHost *h, W2DPoint pos, int right_click)
{
    W2DSavedCitySession *s = h->session;
    if (right_click) {
        const W2DArmy *ordered = s->map.selected;
        int result = w2d_moveSavedArmy(s, pos.x, pos.y);
        const char *st = result < 0 ? "Select an army first" : result == 2 ? "Movement exhausted" :
            (result == 3 || result == 5) ? "Engaging enemy!" : result == 1 ? "No route" : "Order processed";
        h->status(h->ctx, st, ordered);
        h->redraw(h->ctx, *h->center);
        if (result == 3 || result == 5) fe_engage_encounter(h);
        return;
    }
    for (int i = s->map.army_count; i-- > 0;) {
        const W2DArmy *a = &s->map.armies[i];
        if (a->owner == s->world.side && a->position.x == pos.x && a->position.y == pos.y &&
            w2d_selectSavedArmy(s, (int16_t)i)) {
            h->status(h->ctx, "Selected", s->map.selected);
            h->redraw(h->ctx, *h->center);
            return;
        }
    }
    int city = w2d_getCityAt(s->game.movement_cities, s->game.city_count, pos.x, pos.y);
    if (city >= 0 && s->game.cities[city].bytes[21] == s->world.side) {
        fe_city_modal(h, city);
        h->redraw(h->ctx, *h->center);
        h->frame(h->ctx);
    }
}
