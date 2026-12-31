/* FSR 1.0 constants (AMD, MIT), kept in C: the headers are written for it. */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#define A_CPU 1
#include "shaders/ffx_a.h"
#include "shaders/ffx_fsr1.h"

void wiiu_fsr1_constants(uint32_t easu[16], uint32_t rcas[4], float in_w, float in_h, float out_w, float out_h)
{
    FsrEasuCon(easu, easu + 4, easu + 8, easu + 12, in_w, in_h, in_w, in_h, out_w, out_h);
    FsrRcasCon(rcas, 0.25f);
}
