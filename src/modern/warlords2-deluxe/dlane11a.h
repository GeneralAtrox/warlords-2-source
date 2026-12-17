#ifndef W2D_DLANE11A_H
#define W2D_DLANE11A_H

#include "block_hooks.h"
#include "deluxe.h"
#include "first_turn.h"
#include "map_pictures.h"
#include "palette_cycle.h"
#include <stdint.h>

/* Original routines the Lane 11 group A adapters call (W2.EXE 2.2.4). Each pointer argument is
 * a block the checker maps to the same far address on both sides. */
W2D_CALLEE(void, w2d_l11_aGetPal, (int16_t first, int16_t count, uint8_t *rgb));        /* 253f:0358 */
W2D_CALLEE(void, w2d_l11_aFadePal, (int16_t first, int16_t count, uint8_t *rgb));       /* 253f:05de */
W2D_CALLEE(void, w2d_l11_aSetPalPortion, (int16_t first, int16_t count, uint8_t *rgb)); /* 253f:033c */
W2D_CALLEE(void, w2d_l11_aSetRGB, (int16_t index, int16_t red, int16_t green, int16_t blue)); /* 253f:0302 */
W2D_CALLEE(void, w2d_l11_aSetPalette, (uint8_t *rgb));                                   /* 253f:036f */
W2D_CALLEE(uint32_t, w2d_l11_aClock, (void));                                            /* 2d04:000f */
W2D_CALLEE(int16_t, w2d_l11_aFileOpen, (uint8_t *name, uint16_t mode));                  /* 1f05:02e9 */
W2D_CALLEE(int16_t, w2d_l11_aFileRead, (int16_t handle, uint8_t *dest, uint16_t count)); /* 1f05:0310 */
W2D_CALLEE(void, w2d_l11_aFileClose, (int16_t handle));                                  /* 1f05:0300 */
W2D_CALLEE(uint32_t, w2d_l11_aTime, (uint8_t *t));                                       /* 1000:31c6 */
W2D_CALLEE(int16_t, w2d_l11_aFindResource, (int16_t kind, int16_t id, uint8_t *dest));   /* 2719:02b6 */

#endif
