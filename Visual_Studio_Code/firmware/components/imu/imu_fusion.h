#pragma once
#include <math.h>

// La norma de aceleración mide fuerza específica. Durante maniobras se
// reduce su aporte a la vertical y se conserva la propagación giroscópica.
static inline float imu_peso_acelerometro(float norma_g)
{
    if (!isfinite(norma_g)) return 0.0f;
    return fmaxf(0.0f, 1.0f - fabsf(norma_g - 1.0f) / 0.15f);
}
