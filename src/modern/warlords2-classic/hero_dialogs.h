#ifndef WARLORDS2_CLASSIC_HERO_DIALOGS_H
#define WARLORDS2_CLASSIC_HERO_DIALOGS_H

#include <stdint.h>

/* A hero offers to join, and the heroes' report (7563, WARLORD2.EXE 1.02). offer is ds:0x44d0: woman or man, the
 * name, the city at 0x1c. layout is ds:0x1110: the price, then where pictures and texts go. */

/* 7563:0d5c: Opens the offer, with the help of heroes the first time. */
void w2c_openHeroOfferDialog(uint8_t *menu_locked, const uint8_t *offer, const uint8_t *layout,
    const uint8_t *icons, uint8_t *scenario, uint8_t *work);
/* 7563:120c: The sex buttons; the first hero cannot be refused. */
void w2c_setHeroOfferDialogLooks(const uint8_t *offer);
/* 7563:127e: Takes the hero and goes on to production. */
void w2c_acceptHeroOffer(const uint8_t *offer);
/* 7563:12af: Goes on to production without the hero. */
void w2c_rejectHeroOffer(void);
/* 7563:12ce: Lets the player type another name of at most 15 letters. */
void w2c_editOfferedHeroName(uint8_t *offer, const uint8_t *layout);
/* 7563:12f9: Draws the offer again for a man or a woman. */
void w2c_drawHeroOfferDialog(int16_t kind, uint8_t *offer, const uint8_t *layout, const uint8_t *icons,
    const uint8_t *scenario, uint8_t *work);
/* 7563:1652: Lists the side's heroes, the highest level first: name, title, experience and what the next level takes,
 * moves, strength. */
void w2c_openHeroesReportDialog(uint8_t *menu_locked, const uint8_t *scenario, const uint8_t *armies,
    uint8_t *work);
/* 7563:1a7a: Closes the list. */
void w2c_closeHeroesReportDialog(void);

#endif
