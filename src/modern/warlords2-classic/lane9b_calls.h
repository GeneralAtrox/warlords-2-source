#ifndef WARLORDS2_CLASSIC_LANE9B_CALLS_H
#define WARLORDS2_CLASSIC_LANE9B_CALLS_H

#include "lane4_calls.h"
#include "lane6_calls.h"
#include "lane8_a_calls.h"

/* The original routines the CURRENT.SGN readers call (WARLORD2.EXE 1.02). Lane 4's file, memory and sprintf
 * hooks, Lane 6's pointer strcpy and Lane 8's L8A_DS far texts are declared again with their own prototypes;
 * only the strcmp against a DS text is new. */

W2C_CALLEE(int16_t, w2c_l9bStrcmpText, (const uint8_t *a, uint32_t b));  /* 1000:4a40 strcmp with a DS text */

#endif