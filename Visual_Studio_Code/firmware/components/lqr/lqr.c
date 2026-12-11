#include "lqr.h"
#include "lqr_config.h"
#include "lqr_ganancias.h"
#include <math.h>
#include <stdlib.h>

void lqr_torque(const float estado[6], const float referencia[3], float torque[3])
{
    float error[6];
    for (int i = 0; i < 3; ++i) {
        error[i] = remainderf(estado[i] - referencia[i], 6.283185307f);
        error[i + 3] = estado[i + 3];
    }
    for (int eje = 0; eje < 3; ++eje) {
        torque[eje] = 0;
        for (int estado_i = 0; estado_i < 6; ++estado_i) {
            torque[eje] -= LQR_K[eje][estado_i] * error[estado_i];
        }
    }
}

bool lqr_actuadores_validos(void)
{
    if (!LQR_PARAMETROS_MEDIDOS || LQR_BRAZO_X_M <= 0 ||
        LQR_BRAZO_Y_M <= 0 || LQR_KAPPA_M <= 0) return false;
    // Esta inversa corresponde al patrón alternado [+,-,+,-] o su opuesto.
    if (abs(LQR_SIGNO_YAW[0]) != 1 ||
        LQR_SIGNO_YAW[1] != -LQR_SIGNO_YAW[0] ||
        LQR_SIGNO_YAW[2] != LQR_SIGNO_YAW[0] ||
        LQR_SIGNO_YAW[3] != -LQR_SIGNO_YAW[0]) return false;
    for (int i = 0; i < 4; ++i) {
        if (!isfinite(LQR_EMPUJE_N_POR_US[i]) || LQR_EMPUJE_N_POR_US[i] <= 0) return false;
    }
    return true;
}

bool lqr_mezclar(float colectivo_us, const float torque[3], int pwm[4], float *escala)
{
    *escala = 0;
    for (int i = 0; i < 4; ++i) pwm[i] = LQR_PWM_MIN;
    if (!lqr_actuadores_validos() || !isfinite(colectivo_us) ||
        colectivo_us < LQR_PWM_MIN || colectivo_us > LQR_PWM_MAX) return false;
    for (int i = 0; i < 3; ++i) if (!isfinite(torque[i])) return false;
    // X hacia delante, Y izquierda, Z arriba. M1 delante derecha.
    static const float signo_roll[4] = {-1, -1, 1, 1};
    static const float signo_pitch[4] = {-1, 1, 1, -1};
    float delta[4];
    float factor = 1;
    for (int i = 0; i < 4; ++i) {
        float fuerza = signo_roll[i] * torque[0] / (4 * LQR_BRAZO_Y_M)
                     + signo_pitch[i] * torque[1] / (4 * LQR_BRAZO_X_M)
                     + LQR_SIGNO_YAW[i] * torque[2] / (4 * LQR_KAPPA_M);
        delta[i] = fuerza / LQR_EMPUJE_N_POR_US[i];
        if (!isfinite(delta[i])) return false;
        if (delta[i] > 0) factor = fminf(factor, (LQR_PWM_MAX - colectivo_us) / delta[i]);
        if (delta[i] < 0) factor = fminf(factor, (LQR_PWM_MIN - colectivo_us) / delta[i]);
    }
    for (int i = 0; i < 4; ++i) pwm[i] = lroundf(colectivo_us + factor * delta[i]);
    *escala = factor;
    return true;
}
