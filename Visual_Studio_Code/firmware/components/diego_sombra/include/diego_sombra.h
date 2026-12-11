#pragma once
#include <stdbool.h>

// Diagnostico experimental: no debe conectarse a las salidas de motores.
typedef struct { float integral_roll, integral_pitch; } diego_sombra_t;
typedef struct { float roll_us, pitch_us, yaw_us; bool saturado; } diego_sombra_salida_t;

void diego_sombra_reiniciar(diego_sombra_t *s);
// Los angulos y las referencias estan en radianes, las velocidades en rad/s,
// dt en segundos y gas_us es el pulso del receptor, NO empuje ni PWM estimado.
// Cualquier dato invalido o enabled=false devuelve false y reinicia el estado.
bool diego_sombra_paso(diego_sombra_t *s, bool enabled, float dt, float gas_us,
                       const float angulo[2], const float velocidad[3],
                       const float referencia[2], diego_sombra_salida_t *out);
