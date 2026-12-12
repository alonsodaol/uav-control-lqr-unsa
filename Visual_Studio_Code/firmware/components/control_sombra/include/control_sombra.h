#pragma once
#include <stdbool.h>

// Diagnostico experimental: no debe conectarse a las salidas de motores.
typedef struct { float integral_roll, integral_pitch; } control_sombra_t;
typedef struct { float roll_us, pitch_us, yaw_us; bool saturado; } control_sombra_salida_t;

void control_sombra_reiniciar(control_sombra_t *s);
// Los angulos y las referencias estan en radianes, las velocidades en rad/s,
// dt en segundos y gas_us es el pulso del receptor, NO empuje ni PWM estimado.
// Cualquier dato invalido o enabled=false devuelve false y reinicia el estado.
bool control_sombra_paso(control_sombra_t *s, bool enabled, float dt, float gas_us,
                       const float angulo[2], const float velocidad[3],
                       const float referencia[2], control_sombra_salida_t *out);
