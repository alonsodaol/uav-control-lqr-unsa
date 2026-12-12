#include "control_actitud.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    control_actitud_t s = {0};
    float x[6] = {0}, referencia[3] = {0}, u[3], escala;
    int pwm[4];
    // Corrección fuerte de yaw no debe restar margen necesario al roll.
    x[0] = 0.174532925f;
    x[2] = 1.0f;
    assert(control_actitud_paso(&s, true, .02f, x, referencia, 1960, 2000, pwm, u, &escala));
    assert(pwm[0] == 2000 && pwm[1] == 2000);
    assert(pwm[2] == 1920 && pwm[3] == 1920);
    for (int i = 0; i < 4; ++i) assert(pwm[i] >= 1000 && pwm[i] <= 2000);
    assert(escala < 1 && s.integral[0] == 0);
    control_actitud_reiniciar(&s);
    x[0] = 0;
    assert(control_actitud_paso(&s, true, .02f, x, referencia, 1500, 2000, pwm, u, &escala));
    assert(pwm[0] == 1550 && pwm[1] == 1450 && pwm[2] == 1550 && pwm[3] == 1450);
    assert(escala < 1 && s.integral[2] == 0);
    assert(control_actitud_paso(&s, true, .02f, x, referencia, 1000, 2000, pwm, u, &escala));
    for (int i = 0; i < 4; ++i) assert(pwm[i] == 1000);
    puts("OK: prioridad roll, limite yaw, antiacumulacion y gas minimo");
    return 0;
}
