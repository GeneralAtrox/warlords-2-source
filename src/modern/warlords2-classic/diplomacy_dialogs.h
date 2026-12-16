#ifndef WARLORDS2_CLASSIC_DIPLOMACY_DIALOGS_H
#define WARLORDS2_CLASSIC_DIPLOMACY_DIALOGS_H

#include <stdint.h>

/* The diplomacy report and offers (484e, WARLORD2.EXE 1.02). A relation byte, row side and column other side, holds
 * the state in bits 0-1 and the side's offer in bits 2-3: 0 peace, 1 in between, 2 war. */

/* 484e:0000: Opens the diplomacy report, when diplomacy is on. */
void w2c_openDiplomacyReportDialog(const uint8_t *diplomacy_on, uint8_t *menu_locked);
/* 484e:0039: Draws the table of relations and the sides by rating. */
void w2c_drawDiplomacyReportDialog(const uint8_t *menu_locked, const uint8_t *scenario, uint8_t *work);
/* 484e:02ec: Shows the report's buttons. */
void w2c_setDiplomacyReportLooks(void);
/* 484e:030d: Closes the report. */
void w2c_closeDiplomacyReportDialog(void);
/* 484e:0324: From the report to the offers. */
void w2c_switchReportToDiplomacyOffers(void);
/* 484e:0346: Opens the offers, when diplomacy is on. */
void w2c_openDiplomacyOffersDialog(const uint8_t *diplomacy_on, uint8_t *menu_locked);
/* 484e:0382: Draws the side's relations and offers, one column per other side. */
void w2c_drawDiplomacyOffersDialog(int16_t only_marks, const uint8_t *menu_locked, const uint8_t *scenario);
/* 484e:09d4: Shows the offers' buttons. */
void w2c_setDiplomacyOffersLooks(void);
/* 484e:0a31: Closes the offers. */
void w2c_closeDiplomacyOffersDialog(void);
/* 484e:0a48: From the offers to the report. */
void w2c_switchOffersToDiplomacyReport(void);
/* 484e:0a69: Sets what the side offers another one; a human's columns leave the side itself out. */
void w2c_setSideDiplomacyOffer(int16_t offer, int16_t column, uint8_t *scenario);
/* 484e:0db3: Carries the side's offers out: war at once, peace when the other side offers no less. */
void w2c_applyTurnDiplomacyOffers(uint8_t *scenario, uint8_t *message);

#endif
