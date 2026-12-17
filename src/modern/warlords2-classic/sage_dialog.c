#include "sage_dialog.h"
#include "economy.h"
#include "search.h"
#include "lane4_calls.h"
#include <string.h>

enum { CITY_COUNT = 0x157b, CITIES = 0x157d, CITY_BYTES = 65, CITY_OWNER = 21, NEUTRAL = 15, CITY_SEEN = 0x11e,
    GOLD = 0x185, HIDDEN_MAP = 0x124, LAST_X = 0x6f, LAST_Y = 0x9b };
enum { SITE_COUNT = 0x80f, SITES = 0x811, SITE_BYTES = 31, SITE_NAME = 4, SITE_KIND = 24, SITE_ITEM = 25,
    SITE_SHOWN = 27, SITE_KNOWN = 29, RUIN = 4, TEMPLE = 5, HERO_NAMES = 0x223, PICKED = 0x3ce };
enum { TAKE_ITEM = 0x117, TAKE_GOLD, TAKE_MAP, SAGE_DONE };
#define PICK_SAGE_ITEM 0x30140052u /* the picker's callback */
#define ITEMS_TITLE 0x31250c76u    /* "Items" */

static int owned_by(const uint8_t *city, int side)
{
    return (int8_t)city[CITY_OWNER] == side;
}

static int16_t distance(const uint8_t *a, const uint8_t *b)
{
    return W2C_CALL(w2c_l4Distance)(l4_word(a, 0), l4_word(a, 2), l4_word(b, 0), l4_word(b, 2));
}

/* Is one of the six cities next to this one the side's? work gets them, 0xff for none. */
static int beside_own(int city, const uint8_t *scenario, uint8_t *work)
{
    int found = 0;
    W2C_CALL(w2c_l4ScoreCity)((int16_t)city, 0, work, 0);
    for (int i = 0; i < 6; ++i)
        if (work[i] != 0xff) found |= owned_by(scenario + CITIES + CITY_BYTES * work[i], l4_word(scenario, SCN_SIDE));
    memset(work, 0, 6);
    return found;
}

/* The seen neutral city beside an own one with the most such cities within 20, at least four; then the one
 * that is farther from the side's nearest city. */
static const uint8_t *best_neutral(const uint8_t *scenario, const uint8_t *known, uint8_t *work)
{
    const uint8_t *best = 0;
    int most = -1, farthest = 0;
    for (int i = l4_word(scenario, CITY_COUNT) - 1; i >= 0; --i) {
        const uint8_t *city = scenario + CITIES + CITY_BYTES * i;
        if (city[CITY_OWNER] != NEUTRAL || !(known[CITY_SEEN + i] & 1) || !beside_own(i, scenario, work)) continue;
        int near = 0, own = 1000;
        for (int j = l4_word(scenario, CITY_COUNT) - 1; j >= 0; --j) {
            const uint8_t *other = scenario + CITIES + CITY_BYTES * j;
            if (other[CITY_OWNER] == NEUTRAL) near += known[CITY_SEEN + j] & 1 && distance(city, other) < 20;
            else if (owned_by(other, l4_word(scenario, SCN_SIDE))) {
                int far = distance(city, other);
                if (far < own) own = far;
            }
        }
        if (near < 4 || near < most || (near == most && own <= farthest)) continue;
        best = city;
        most = near;
        farthest = own;
    }
    return best;
}

static int16_t limit(int value, int last)
{
    return (int16_t)(value < 0 ? 0 : value > last ? last : value);
}

static void redraw_map(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4DrawMap)(1, 1, 0, 0);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_doComputerSage(int16_t edition, uint8_t *scenario, uint8_t **known, const uint8_t *quiet, uint8_t *work)
{
    int16_t side = l4_word(scenario, SCN_SIDE), gold = W2C_CALL(w2c_l4DiceSmall)(3, 500, 500);
    if (edition == W2C_CLASSIC_111 && W2C_CALL(w2c_l4SageSiteOffer)()) return;
    const uint8_t *city = best_neutral(scenario, *known, work);
    if (!l4_word(scenario, HIDDEN_MAP) || !city || l4_word(city, 0) == -1) {
        int at = GOLD + 20 * side;
        l4_put(scenario, at, w2c_awardGold(edition, l4_word(scenario, at), gold));
        return;
    }
    int x = l4_word(city, 0) + W2C_CALL(w2c_l4DiceSmall)(1, 11, -6);
    int y = l4_word(city, 2) + W2C_CALL(w2c_l4DiceSmall)(1, 11, -6);
    W2C_CALL(w2c_l4RevealSector)(limit(x, LAST_X), limit(y, LAST_Y));
    if (l4_word(scenario, SCN_COMPUTER + 2 * side) && !(l4_word(scenario, SCN_REPORTS_ON) && !l4_word(quiet, 0))) return;
    W2C_CALL(w2c_l4RebuildFog)(side);
    redraw_map();
}

void w2c_openSageDialog(int16_t picture, uint8_t **army, uint8_t *line, const uint8_t *scenario)
{
    (void)scenario;
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4SageOffers)();
    W2C_CALL(w2c_l4PlayCue)(6);
    W2C_CALL(w2c_l4SitePicture)(-1);
    W2C_CALL(w2c_l4FormatOneFar)(line, W2C_CALL(w2c_l4Text)(0x3a, 0),
        L4_SCENARIO + HERO_NAMES + (uint32_t)(20 * (int8_t)(*army)[10]));
    W2C_CALL(w2c_l4SiteLine)(line);
    W2C_CALL(w2c_l4Dramatic)(0);
    W2C_CALL(w2c_l4Wait)(10);
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4RuinDialog)(picture);
    W2C_CALL(w2c_l4MouseShow)();
}

/* Takes the three offers away. */
static void hide_offers(int16_t shift)
{
    W2C_CALL(w2c_l4RestoreArea)(8, 0x116, 0xf0, 0x17);
    W2C_CALL(w2c_l4Hide)((int16_t)(TAKE_GOLD + shift));
    W2C_CALL(w2c_l4Hide)((int16_t)(TAKE_MAP + shift));
    W2C_CALL(w2c_l4Hide)((int16_t)(TAKE_ITEM + shift));
}

void w2c_grantSageGold(int16_t edition, uint8_t *scenario, uint8_t *line)
{
    int at = GOLD + 20 * l4_word(scenario, SCN_SIDE);
    W2C_CALL(w2c_l4MouseHide)();
    int16_t gold = W2C_CALL(w2c_l4Dice)(3, 500, 500);
    int16_t shift = edition == W2C_CLASSIC_111 ? 3 : 0;
    int16_t text = edition == W2C_CLASSIC_111 ? 0x3c : 0x3b;
    l4_put(scenario, at, w2c_awardGold(edition, l4_word(scenario, at), gold));
    W2C_CALL(w2c_l4AddLine)(W2C_CALL(w2c_l4Text)(text, 0));
    W2C_CALL(w2c_l4FormatCount)(line, W2C_CALL(w2c_l4Text)(text, 1), gold);
    W2C_CALL(w2c_l4AddLineOwn)(line);
    hide_offers(shift);
    W2C_CALL(w2c_l4SetLook)((int16_t)(SAGE_DONE + shift), 1);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_closeSageAndRefreshMap(void)
{
    W2C_CALL(w2c_l4DialogClose)();
    W2C_CALL(w2c_l4DrawMap)(1, 1, 0, 0);
    W2C_CALL(w2c_l4RunGame)(0, 0);
}

void w2c_openSageSiteListPicker(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4Hide)(SAGE_DONE);
    W2C_CALL(w2c_l4SetLook)(TAKE_GOLD, 2);
    W2C_CALL(w2c_l4SetLook)(TAKE_MAP, 2);
    W2C_CALL(w2c_l4SetLook)(TAKE_ITEM, 2);
    W2C_CALL(w2c_l4SageOffers)();
    W2C_CALL(w2c_l4ListPicker)(PICK_SAGE_ITEM, ITEMS_TITLE, 0);
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_promptSageMapRevealClick(void)
{
    W2C_CALL(w2c_l4MouseHide)();
    for (int16_t i = TAKE_ITEM; i <= TAKE_MAP; ++i) W2C_CALL(w2c_l4SetLook)(i, 2);
    W2C_CALL(w2c_l4EnableArea)(15);
    for (int16_t i = 0; i < 3; ++i) W2C_CALL(w2c_l4AddLine)(W2C_CALL(w2c_l4Text)(0x3c, i));
    W2C_CALL(w2c_l4MouseShow)();
}

void w2c_revealMapSector(int16_t x, int16_t y, const uint8_t *scenario)
{
    int16_t side = l4_word(scenario, SCN_SIDE);
    int left = x - W2C_CALL(w2c_l4DiceSector)(1, 5, 8), top = y - W2C_CALL(w2c_l4DiceSector)(1, 5, 8);
    int width = W2C_CALL(w2c_l4DiceSector)(1, 10, 15), height = W2C_CALL(w2c_l4DiceSector)(1, 10, 15);
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (left + width > LAST_X) width = LAST_X - left;
    if (top + height > LAST_Y) height = LAST_Y - top;
    W2C_CALL(w2c_l4MouseHide)();
    for (int i = left; i < left + width; ++i)
        for (int j = top; j < top + height; ++j) W2C_CALL(w2c_l4RevealStep)(side, (int16_t)i, (int16_t)j);
    W2C_CALL(w2c_l4MouseShow)();
    if (l4_word(scenario, SCN_COMPUTER + 2 * side)) return;
    uint64_t area = l4_rect(2 * left + 80, 2 * top + 60, 2 * width, 2 * height);
    W2C_CALL(w2c_l4RebuildFog)(side);
    W2C_CALL(w2c_l4MouseHide)();
    W2C_CALL(w2c_l4Pen)(15);
    W2C_CALL(w2c_l4Frame)(&area);
    W2C_CALL(w2c_l4Wait)(10);
    W2C_CALL(w2c_l4DrawMap)(1, 1, 0, 0);
    hide_offers(0);
    W2C_CALL(w2c_l4DisableArea)(15);
    W2C_CALL(w2c_l4SetLook)(SAGE_DONE, 1);
    W2C_CALL(w2c_l4MouseShow)();
}

/* The nearest place of a kind within 35 that the side does not know yet; the first place if there is none. */
static int nearest_site(int kind, const uint8_t *scenario, const uint8_t *at)
{
    int best = 10000, found = 0, side_bit = 1 << scenario[SCN_SIDE];
    for (int i = 0; i < l4_word(scenario, SITE_COUNT); ++i) {
        const uint8_t *site = scenario + SITES + SITE_BYTES * i;
        int16_t x = l4_word(site, 0), y = l4_word(site, 2), hero_x = l4_word(at, 2), hero_y = l4_word(at, 0);
        if (!l4_word(site, SITE_SHOWN) || l4_word(site, SITE_KNOWN) & side_bit) continue;
        if (W2C_CALL(w2c_l4Distance)(x, y, hero_x, hero_y) >= 35 || site[SITE_KIND] != kind) continue;
        int far = W2C_CALL(w2c_l4Distance)(x, y, hero_x, hero_y);
        if (far < best) {
            best = far;
            found = i;
        }
    }
    return found;
}

static void offer_again(const uint8_t *picker, const uint8_t *scenario)
{
    W2C_CALL(w2c_l4Hide)(SAGE_DONE);
    W2C_CALL(w2c_l4SetLook)(TAKE_ITEM, l4_word(picker, 0) > 0 ? 1 : 2);
    W2C_CALL(w2c_l4SetLook)(TAKE_GOLD, 1);
    W2C_CALL(w2c_l4SetLook)(TAKE_MAP, l4_word(scenario, HIDDEN_MAP) ? 1 : 2);
}

/* What the sage says, and the place meant. */
static int tell(int item, const uint8_t *scenario, const uint8_t *at, uint8_t *work)
{
    uint32_t text = W2C_CALL(w2c_l4Text)(0x3e, item == -1 ? 2 : item == -2 ? 3 : 0);
    if (item < 0) W2C_CALL(w2c_l4AddLine)(text);
    else {
        W2C_CALL(w2c_l4FormatOneFar)(work, text, L4_SCENARIO + SCN_ITEMS + (uint32_t)(SCN_ITEM_BYTES * item));
        W2C_CALL(w2c_l4AddLineOwn)(work);
        memset(work, 0, 0x80);
    }
    W2C_CALL(w2c_l4AddLine)(W2C_CALL(w2c_l4Text)(0x3e, 1));
    if (item < 0) return nearest_site(item == -1 ? RUIN : TEMPLE, scenario, at);
    int site = 0;
    while (site < l4_word(scenario, SITE_COUNT) && scenario[SITES + SITE_BYTES * site + SITE_ITEM] != (uint8_t)item) ++site;
    return site;
}

void w2c_showSageKnowledgeResult(int16_t chosen, uint8_t *menu_locked, const uint8_t *picker, const uint8_t *at,
    uint8_t **army, uint8_t *line, uint8_t *scenario, uint8_t *work)
{
    int16_t side = l4_word(scenario, SCN_SIDE);
    W2C_CALL(w2c_l4UseScreen)(10);
    l4_put(menu_locked, 0, 1);
    if (chosen < 0) {
        offer_again(picker, scenario);
        return;
    }
    int16_t index = (int16_t)tell(l4_word(picker, PICKED + 2 * chosen), scenario, at, work);
    uint8_t *site = scenario + SITES + SITE_BYTES * index;
    int16_t x = l4_word(site, 0), y = l4_word(site, 2), hero_x = l4_word(*army, 0), hero_y = l4_word(*army, 2);
    l4_put(site, SITE_KNOWN, l4_word(site, SITE_KNOWN) | 1 << scenario[SCN_SIDE]);
    W2C_CALL(w2c_l4RevealStep)(side, x, y);
    W2C_CALL(w2c_l4RebuildFog)(side);
    W2C_CALL(w2c_l4SiteTiles)(side);
    W2C_CALL(w2c_l4DrawMap)(0, 1, 0, 0);
    W2C_CALL(w2c_l4FormatOneFar)(line, W2C_CALL(w2c_l4Text)(0x3e, 7),
        L4_SCENARIO + SITES + SITE_NAME + (uint32_t)(SITE_BYTES * index));
    W2C_CALL(w2c_l4AddLineOwn)(line);
    W2C_CALL(w2c_l4SiteMarker)(index, 8);
    W2C_CALL(w2c_l4SiteBox)(index, 8);
    W2C_CALL(w2c_l4MapLine)(hero_x, hero_y, x, y, 8);
    W2C_CALL(w2c_l4Figure)(hero_x, hero_y, 1);
    W2C_CALL(w2c_l4ShowMap)(0, 0);
    hide_offers(0);
    W2C_CALL(w2c_l4SetLook)(SAGE_DONE, 1);
}
