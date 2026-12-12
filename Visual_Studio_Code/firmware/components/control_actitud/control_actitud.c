#include "control_actitud.h"
#include <math.h>
#include <string.h>

// Referencia Artheris_Drone e00e83ed, src/manual_mode.cpp (08/06/2025).
// Se corrigen error atrasado e integrales locales. Se conserva la escala
// grados -> us de esa revisión, sin multiplicar por 120 de drone_v2.
static const float k_angulo[3] = {5.5f, 5.5f, 5.3f};
static const float k_velocidad[3] = {3.6f, 3.6f, 1.6f};
static const float k_integral[3] = {0.6f, 0.6f, 0.1f};
static const float rad_a_grados = 57.295779513f;

void control_actitud_reiniciar(control_actitud_t *control)
{
    if (control) memset(control, 0, sizeof(*control));
}

static float limitar(float valor, float minimo, float maximo)
{
    return fmaxf(minimo, fminf(maximo, valor));
}

// Ensayo: primero reparte el margen a roll/pitch; yaw usa el margen restante.
// El límite de yaw es una hipótesis sin validar, no una garantía de vuelo.
static float factor_admisible(const float base[4], const float delta[4], int maximo)
{
    float escala = 1.0f;
    for (int i = 0; i < 4; i++) {
        if (delta[i] > 0) escala = fminf(escala, (maximo-base[i])/delta[i]);
        if (delta[i] < 0) escala = fminf(escala, (1000.0f-base[i])/delta[i]);
    }
    return limitar(escala, 0, 1);
}
static float mezclar(float colectivo, int maximo, const float u[3], int pwm[4])
{
    const float rp[4] = {-u[0]-u[1], -u[0]+u[1], u[0]+u[1], u[0]-u[1]};
    const float yaw = limitar(u[2], -50.0f, 50.0f);
    const float dy[4] = {-yaw, yaw, -yaw, yaw};
    float base[4] = {colectivo, colectivo, colectivo, colectivo};
    float alpha = factor_admisible(base, rp, maximo);
    for (int i = 0; i < 4; i++) base[i] += alpha*rp[i];
    float beta = factor_admisible(base, dy, maximo);
    for (int i = 0; i < 4; i++) pwm[i] = lroundf(limitar(base[i]+beta*dy[i], 1000, (float)maximo));
    // Congelar integrales si se limitó cualquier eje, incluido el límite de yaw.
    return fminf(fminf(alpha, beta), fabsf(u[2]) > 50.0f ? 0.999f : 1.0f);
}

bool control_actitud_paso(control_actitud_t *control, bool habilitado, float dt,
                        const float estado[6], const float referencia[3],
                        float colectivo_us, int pwm_max, int pwm[4],
                        float correccion_us[3], float *escala)
{
    if (!pwm || !correccion_us || !escala) {
        control_actitud_reiniciar(control);
        return false;
    }
    for (int i = 0; i < 4; i++) pwm[i] = 1000;
    for (int i = 0; i < 3; i++) correccion_us[i] = 0;
    *escala = 0;
    bool valido = control && estado && referencia && habilitado &&
        isfinite(dt) && dt >= 0.005f && dt <= 0.04f &&
        isfinite(colectivo_us) && pwm_max > 1000 && pwm_max <= 2000 &&
        colectivo_us >= 1000 && colectivo_us <= pwm_max;
    if (!valido) {
        control_actitud_reiniciar(control);
        return false;
    }
    for (int i = 0; i < 3; i++) {
        if (!isfinite(estado[i]) || !isfinite(estado[i+3]) ||
            !isfinite(referencia[i]) || !isfinite(control->integral[i]) ||
            fabsf(estado[i+3]) > 4.36332313f) {
            control_actitud_reiniciar(control);
            return false;
        }
    }
    // Gas abajo nunca produce empuje para intentar corregir una inclinación.
    if (colectivo_us <= 1010.0f) {
        control_actitud_reiniciar(control);
        return true;
    }
    float siguiente[3], proporcional[3];
    for (int i = 0; i < 3; i++) {
        float error = remainderf(referencia[i]-estado[i], 6.283185307f)*rad_a_grados;
        proporcional[i] = k_angulo[i]*error-k_velocidad[i]*estado[i+3]*rad_a_grados;
        // Límite local de la contribución integral a 50 us por eje.
        siguiente[i] = limitar(control->integral[i]+error*dt,
                                -50.0f/k_integral[i], 50.0f/k_integral[i]);
        correccion_us[i] = proporcional[i]+k_integral[i]*siguiente[i];
    }
    *escala = mezclar(colectivo_us, pwm_max, correccion_us, pwm);
    if (*escala < 0.99999f) {
        // Congelar integrales cuando falta margen en algún actuador.
        for (int i = 0; i < 3; i++) {
            correccion_us[i] = proporcional[i]+k_integral[i]*control->integral[i];
        }
        *escala = mezclar(colectivo_us, pwm_max, correccion_us, pwm);
    } else {
        memcpy(control->integral, siguiente, sizeof(siguiente));
    }
    return true;
}
