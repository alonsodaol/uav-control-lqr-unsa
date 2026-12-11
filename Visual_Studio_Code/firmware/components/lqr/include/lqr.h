#pragma once
#include <stdbool.h>

// Estado [phi,theta,psi,p,q,r] en rad y rad/s; torque en N*m.
void lqr_torque(const float estado[6], const float referencia[3], float torque[3]);
bool lqr_actuadores_validos(void);
// Conserva el colectivo y reduce TODOS los torques por un mismo factor si satura.
bool lqr_mezclar(float colectivo_us, const float torque[3], int pwm[4], float *escala);
