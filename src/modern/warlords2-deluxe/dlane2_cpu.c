#include "dlane2.h"
#include <string.h>

#include <stdio.h>

int16_t w2d_xDetect386(void)
{
    int16_t cpu;
    W2D_CALL(w2d_l2_probe386)(&cpu, 0UL, 0UL);
    return cpu < 3 ? 0 : cpu;
}

void w2d_formatCpu(uint8_t *out)
{
    static const char *const formats[] = {
        "8086/%u", "186/%u", "286/%u", "386/%u", "486/%u", "Pentium-%u"
    };
    int16_t cpu, speed;
    W2D_CALL(w2d_l2_probeSpeed)(&cpu, 0, &speed);
    if (cpu < 0 || cpu > 5)
        strcpy((char *)out, "Unknown");
    else
        sprintf((char *)out, formats[cpu], (unsigned)(uint16_t)speed);
}

void w2d_measureCpu(int16_t *cpu, int16_t *math, int16_t *mhz)
{
    static const float period[] = {200.f, 125.f, 83.333336f, 62.5f, 30.30303f, 15.151515f};
    static const float cycles[] = {144.f, 22.f, 22.f, 22.f, 24.f, 25.f};
    static const float rate[] = {5.f, 8.f, 12.f, 16.f, 33.f, 66.f};
    static const int16_t common[] = {16,20,25,33,40,50,60,66,75,90,100,110,120};
    uint8_t model = W2D_CALL(w2d_l2_cpu)();
    if (cpu)
        *cpu = model;
    if (math)
        *math = (int16_t)W2D_CALL(w2d_l2_mathChip)();
    if (mhz) {
        float speed = 0.f;
        uint16_t rounded;
        int i;
        if (model < 6) {
            /* Preserve the three REAL4 temporaries before the timer division. */
            float units = period[model] * cycles[model];
            float samples = units * 800.f;
            float base = samples / 838.09649658203125f;
            uint16_t ticks = W2D_CALL(w2d_l2_ticks)();
            if (ticks)
                speed = (float)((double)base / ticks * rate[model]);
        }
        rounded = (uint16_t)((uint32_t)(((double)speed + 0.5) * 100) & 0xffffu) / 100;
        for (i = 0; i < 13; ++i) {
            int diff = common[i] - rounded;
            if (diff >= -2 && diff <= 2) {
                rounded = (uint16_t)common[i];
                break;
            }
        }
        *mhz = (int16_t)rounded;
    }
}
