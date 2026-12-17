#include "dlane2.h"
#include <string.h>

#include <stdio.h>

void w2d_findDisc(uint8_t *disc, uint8_t *letters, uint8_t *drive, uint8_t *path)
{
    int16_t count = W2D_CALL(w2d_l2_drives)(8, letters);
    int16_t i;
    count = (int16_t)(count + W2D_CALL(w2d_l2_drives)(1, letters + count));
    disc[1] = 0;
    for (i = 0; i < count; ++i) {
        uint8_t ok = 0;
        int tries;
        if (letters[i] == 'A' || letters[i] == 'B')
            continue;
        drive[0] = letters[i];
        drive[1] = 0;
        for (tries = 0; tries < 2 && !ok; ++tries)
            ok = W2D_CALL(w2d_l2_probeDrive)(drive, 0, 0);
        sprintf((char *)path, "%c:\\w2deluxe\\multip.exe", letters[i]);
        if (ok && W2D_CALL(w2d_l2_multipExists)(path)) {
            disc[1] = 1;
            disc[0] = letters[i];
            return;
        }
    }
}
