#ifndef W2D_DLANE9_REPORT_H
#define W2D_DLANE9_REPORT_H

#include "dlane9_local.h"

enum { REPORT_MODE_CITIES, REPORT_MODE_EVENTS, REPORT_MODE_GOLD, REPORT_MODE_WINNING };
/* The original's far addresses of the readers the graph uses */
#define REPORT_CITIES L9_FAR(0x43f8, 0x70)
#define REPORT_WINNING L9_FAR(0x43f8, 0x7a)
#define REPORT_GOLD L9_FAR(0x43f8, 0x7f)

enum { RECT_X, RECT_Y, RECT_W, RECT_H };
enum { CURSOR_X, CURSOR_Y, CURSOR_RIGHT, CURSOR_BOTTOM };
enum { UNDER_CURSOR = 150 };                      /* pixels kept from under the cursor */

#endif
