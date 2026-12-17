#include "dlane10_setup.h"

/* The caller supplies far callbacks for comparing and exchanging rows.
   Keep the pivot's index synchronized with each exchange. */
int32_t w2d_partitionScenarioRows(int32_t low, int32_t high)
{
    if (low >= high) return high;
    int32_t pivot = low;
    int32_t left = low - 1;
    int32_t right = high + 1;
    for (;;) {
        do {
            --right;
        } while (W2D_CALL(w2d_l10_compareKeys)(pivot, right) < 0);
        do {
            ++left;
        } while (W2D_CALL(w2d_l10_compareKeys)(pivot, left) > 0);
        if (left >= right) return right;
        W2D_CALL(w2d_l10_swapKeys)(left, right);
        if (pivot == left) pivot = right;
        else if (pivot == right) pivot = left;
    }
}

void w2d_sortScenarioRows(int32_t low, int32_t high)
{
    if (low < high) {
        int32_t split = w2d_partitionScenarioRows(low, high);
        w2d_sortScenarioRows(low, split);
        w2d_sortScenarioRows(split + 1, high);
    }
}
