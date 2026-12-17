#ifndef WARLORDS2_DELUXE_DLANE13_TEMPLE_H
#define WARLORDS2_DELUXE_DLANE13_TEMPLE_H

#include "dlane13.h"

/* dlane13_temple.c: armies is the army table 2dc1:8880, grouped the byte ds:0xebe, group the eight far pointers at
   ds:0x8028, selected the far pointer ds:0x804c, replay the word ds:0xb20, strings the string file word ds:0xaf and
   text the message buffer ds:0x999e. */
void w2d_blessArmiesAtTempleBlocks(int16_t site, const uint8_t *state, uint8_t *armies, const uint8_t *grouped,
                                   const uint8_t *group, const uint8_t *selected, const uint8_t *replay,
                                   const uint8_t *strings, const uint8_t *text);

#endif
