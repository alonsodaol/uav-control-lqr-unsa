#include "control_sombra.h"
#include <math.h>

static float limitar(float x, float min, float max)
{
    return x < min ? min : x > max ? max : x;
}

void control_sombra_reiniciar(control_sombra_t *s)
{
    if (s) { s->integral_roll = 0; s->integral_pitch = 0; }
}

bool control_sombra_paso(control_sombra_t *s, bool enabled, float dt, float gas_us,
                       const float angulo[2], const float velocidad[3],
                       const float referencia[2], control_sombra_salida_t *out)
{
    if (out) { out->roll_us=0; out->pitch_us=0; out->yaw_us=0; out->saturado=false; }
    if (!s || !out || !angulo || !velocidad || !referencia || !enabled ||
        (s && (!isfinite(s->integral_roll) || !isfinite(s->integral_pitch))) ||
        !isfinite(dt) || dt < 0.0002f || dt > 0.05f ||
        !isfinite(gas_us) || gas_us < 1000.0f || gas_us > 2000.0f) {
        control_sombra_reiniciar(s); return false;
    }
    for (int i=0; i<2; ++i) {
        if (!isfinite(angulo[i]) || fabsf(angulo[i]) > 3.1416f ||
            !isfinite(referencia[i]) || fabsf(referencia[i]) > 0.7854f) {
            control_sombra_reiniciar(s); return false;
        }
    }
    for (int i=0; i<3; ++i) {
        if (!isfinite(velocidad[i]) || fabsf(velocidad[i]) > 20.0f) {
            control_sombra_reiniciar(s); return false;
        }
    }
    const float k = 3.27f - 1.2f/(1.0f+expf((gas_us-1429.0f)/-47.0f))
                            - 1.0f/(1.0f+expf((gas_us-1609.0f)/-52.8f));
    const float g = 2.08f + 0.15f/(1.0f+expf((gas_us-1549.0f)/-26.6f))
                            - 1.35f/(1.0f+expf((gas_us-1399.0f)/-65.3f));
    const float g_yaw = 20.3f - 0.3f/(1.0f+expf((gas_us-1539.0f)/-39.0f))
                                - 1.35f/(1.0f+expf((gas_us-1369.0f)/-40.1f));
    const float er=referencia[0]-angulo[0], ep=referencia[1]-angulo[1];
    s->integral_roll=limitar(s->integral_roll+er*dt,-100.0f,100.0f);
    s->integral_pitch=limitar(s->integral_pitch+ep*dt,-100.0f,100.0f);
    const float r=120.0f*(0.1f*s->integral_roll + k*er - g*velocidad[0]);
    const float p=120.0f*(0.1f*s->integral_pitch + k*ep - g*velocidad[1]);
    // Solo diagnostico de amortiguacion yaw. La rama original tambien incluye
    // una referencia de CH4; aqui se omite porque el rumbo no esta validado.
    const float y=120.0f*(-g_yaw*velocidad[2]);
    if (!isfinite(r) || !isfinite(p) || !isfinite(y)) {
        control_sombra_reiniciar(s); return false;
    }
    // Limite diagnostico adicional, no validado para actuadores.
    out->saturado=fabsf(r)>150.0f || fabsf(p)>150.0f || fabsf(y)>150.0f;
    out->roll_us=limitar(r,-150.0f,150.0f);
    out->pitch_us=limitar(p,-150.0f,150.0f);
    out->yaw_us=limitar(y,-150.0f,150.0f);
    return true;
}
