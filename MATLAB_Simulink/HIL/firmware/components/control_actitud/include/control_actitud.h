#pragma once
#include <stdbool.h>

typedef struct {
    float integral[3];
} control_actitud_t;

void control_actitud_reiniciar(control_actitud_t *control);
// Estado [roll,pitch,yaw,p,q,r] en rad y rad/s. Referencia angular en rad.
// Salida de realimentación en us, orden M1,M2,M3,M4. Sin acceso a hardware.
bool control_actitud_paso(control_actitud_t *control, bool habilitado, float dt,
                        const float estado[6], const float referencia[3],
                        float colectivo_us, int pwm_max, int pwm[4],
                        float correccion_us[3], float *escala);
