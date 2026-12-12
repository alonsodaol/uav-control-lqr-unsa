#include "actualizacion.h"
#include "flysky.h"
#include "motores.h"
#include "imu.h"
#include "led_estado.h"
#include "telemetria.h"
#include "lqr.h"
#include "lqr_config.h"
#include "control_sombra.h"
#include "control_actitud.h"
#include "registro_rapido.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Centros provisionales medidos en el transmisor; verificar antes de usar.
static float mando(int valor, int centro)
{
    float normal = (valor - centro) / 500.0f;
    if (fabsf(normal) < 0.06f) return 0;
    return fmaxf(-1, fminf(1, normal));
}

void app_main(void)
{
    motores_init();
    led_init();
    flysky_init();
    imu_init();
    telemetria_init();
    registro_rapido_iniciar();
    imu_cal_iniciar();
    actualizacion_init();
    printf("UAV S3 revision 2026-12-10 | control=%s | actuar=%d | PWM=%d..%d | IMU SDA8 SCL9\n",
           CONTROL_ACTITUD_REFERENCIA ? "Control de referencia PWM" : "LQR fisico", LQR_ACTUAR, LQR_PWM_MIN, LQR_PWM_MAX);
    bool mando_habilitado = false, mando_listo = false;
    bool armado = false, listo_para_armar = false, ch5_previo = true;
    uint32_t ultimo_desarmado = 0;
    bool referencia_yaw_lista = false;
    float referencia[3] = {0}, colectivo = LQR_PWM_MIN;
    control_sombra_t estado_sombra = {0};
    control_actitud_t control_referencia = {0};
    int64_t previo = esp_timer_get_time(), envio = 0;
    int64_t inicio = previo;
    uint32_t secuencia_registro = 0;
    TickType_t despertar = xTaskGetTickCount();
    while (1) {
        bool armado_al_inicio = armado;
        bool error_control = false;
        bool emergencia = telemetria_emergencia();
        bool red_segura = telemetria_red_segura();
        int ch[6], pwm[4] = {1000, 1000, 1000, 1000};
        float angulos[3] = {0}, estado[6] = {0}, torque[3] = {0};
        float escala = 0;
        float correccion_control[3] = {0};
        flysky_read(ch);
        const char *imu_estado = imu_read(angulos);
        bool pose_disponible = imu_orientacion_disponible();
        bool imu_valida = pose_disponible && (strcmp(imu_estado, "Midiendo") == 0 ||
            strcmp(imu_estado, "Calibracion aplicada; validacion independiente pendiente") == 0);
        imu_velocidades(&estado[3]);
        for (int i = 0; i < 3; i++) {
            estado[i] = angulos[i] * 0.01745329252f;
            imu_valida = imu_valida && isfinite(estado[i]) && isfinite(estado[i + 3]);
        }
        int64_t ahora = esp_timer_get_time();
        float dt = (ahora - previo) * 1e-6f;
        previo = ahora;
        bool tiempo_valido = dt >= 0.005f && dt <= 0.04f;
        bool receptor = true;
        for (int i = 0; i < 5; i++) receptor = receptor && ch[i] != 0;
        bool ch5 = receptor && ch[4] > 1500;
        telemetria_liberar_si_seguro(receptor && !ch5 && ch[2] <= 1050 && !armado);
        emergencia = telemetria_emergencia();
        bool ota = actualizacion_bloqueada();
        if (!receptor || !ch5 || emergencia || ota || !red_segura) mando_habilitado = false;
        if (!receptor || emergencia || ota || !red_segura) mando_listo = false;
        if (receptor && !ch5 && ch[2] <= 1050 && !emergencia && !ota && red_segura && ahora-inicio>5000000) mando_listo = true;
        if (mando_listo && ch5 && !ch5_previo && ch[2] <= 1050) {
            mando_habilitado = true; mando_listo = false;
        }
        bool nivel = fabsf(estado[0]) < LQR_ANGULO_MAX_RAD &&
                     fabsf(estado[1]) < LQR_ANGULO_MAX_RAD;
        bool sensores = receptor && imu_valida && nivel && tiempo_valido && !ota && red_segura;
        bool hardware = LQR_ACTUAR && (CONTROL_ACTITUD_REFERENCIA || lqr_actuadores_validos());

        // Tras cualquier fallo hace falta bajar CH5 y repetir el armado con gas bajo.
        if (!sensores || !hardware || emergencia) {
            armado = false;
            listo_para_armar = false;
        }
        if (sensores && hardware && !emergencia && !ch5 && ch[2] <= 1050 &&
            ahora - inicio > 5000000) listo_para_armar = true;
        if (!ch5) armado = false;
        if (sensores && hardware && !emergencia && listo_para_armar && ch5 && !ch5_previo &&
            ch[2] <= 1050) {
            armado = true;
            listo_para_armar = false;
            referencia[2] = estado[2];
        }
        ch5_previo = ch5;

        if (imu_valida) {
            if (!mando_habilitado) referencia[2] = estado[2];
            if (!referencia_yaw_lista) {
                referencia[2] = estado[2];
                referencia_yaw_lista = true;
            }
            referencia[0] = mando_habilitado ? mando(ch[0], 1496) * LQR_REFERENCIA_MAX_RAD : 0;
            referencia[1] = mando_habilitado ? mando(ch[1], 1524) * LQR_REFERENCIA_MAX_RAD : 0;
            if (mando_habilitado && tiempo_valido) {
                referencia[2] = remainderf(referencia[2] + mando(ch[3], 1457) *
                    LQR_YAW_RATE_MAX_RAD_S * dt, 6.283185307f);
            }
            lqr_torque(estado, referencia, torque);
        } else {
            referencia_yaw_lista = false;
        }

        if (!LQR_ACTUAR) armado = mando_habilitado && receptor && !emergencia && !ota && red_segura;
        if (armado) {
            float gas = fmaxf(0, fminf(1, (ch[2] - 1000) / 1000.0f));
            float maximo = LQR_ACTUAR ? LQR_PWM_MAX : fminf(LQR_PWM_MAX, 1150);
            float objetivo = LQR_PWM_MIN + gas * (maximo - LQR_PWM_MIN);
            // Rampa ascendente 100 us/s, bajada inmediata.
            colectivo = fminf(objetivo, colectivo + 100 * fmaxf(0, fminf(dt, 0.04f)));
            if (!LQR_ACTUAR) {
                for (int i = 0; i < 4; i++) pwm[i] = lroundf(colectivo);
            } else if (CONTROL_ACTITUD_REFERENCIA) {
                if (colectivo <= 1010) referencia[2] = estado[2];
                if (!control_actitud_paso(&control_referencia, true, dt, estado, referencia,
                    colectivo, LQR_PWM_MAX, pwm, correccion_control, &escala)) { error_control = true; armado = false; }
            } else if (colectivo > LQR_PWM_MIN + 10 &&
                !lqr_mezclar(colectivo, torque, pwm, &escala)) {
                error_control = true;
                armado = false;
            }
        } else {
            colectivo = LQR_PWM_MIN;
        }
        // Volver a consultar justo antes de escribir las salidas.
        emergencia = telemetria_emergencia();
        red_segura = telemetria_red_segura();
        if (emergencia || actualizacion_bloqueada() || !red_segura) {
            mando_habilitado = false;
            armado = false;
            listo_para_armar = false;
            colectivo = LQR_PWM_MIN;
            escala = 0;
        }
        if (armado_al_inicio && !armado) {
            uint32_t causas = 0;
            if (!receptor) causas |= 1u;
            if (receptor && !ch5) causas |= 2u;
            if (!imu_valida) causas |= 4u;
            if (imu_valida && !nivel) causas |= 8u;
            if (!tiempo_valido) causas |= 16u;
            if (!red_segura) causas |= 32u;
            if (emergencia) causas |= 64u;
            if (ota || actualizacion_bloqueada()) causas |= 128u;
            if (!hardware) causas |= 256u;
            if (error_control) causas |= 512u;
            ultimo_desarmado = causas ? causas : 1024u;
        }
        if (!armado) {
            for (int i = 0; i < 4; i++) pwm[i] = LQR_PWM_MIN;
            control_actitud_reiniciar(&control_referencia);
            colectivo = LQR_PWM_MIN;
        }
        motores_individuales_us(pwm);
        registro_muestra_t muestra = {.secuencia=secuencia_registro++, .tiempo_us=ahora,
            .dt=dt, .escala=escala, .colectivo=colectivo, .imu_valida=imu_valida,
            .armado=armado, .red_segura=red_segura};
        memcpy(muestra.estado, estado, sizeof estado);
        memcpy(muestra.referencia, referencia, sizeof referencia);
        memcpy(muestra.correccion, correccion_control, sizeof correccion_control);
        memcpy(muestra.ch, ch, sizeof ch);
        memcpy(muestra.pwm, pwm, sizeof pwm);
        registro_rapido_encolar(&muestra);
        led_estado(LQR_ACTUAR ? armado : mando_habilitado);
        actualizacion_estado(!armado && !mando_habilitado && (!receptor || (!ch5 && ch[2]<=1050)));

        // SOLO diagnostico posterior a la escritura de motores y con CH5 bajo.
        // No se usa para generar PWM, armar ni validar el LQR de vuelo.
        control_sombra_salida_t salida_sombra = {0};
        const float refs_sombra[2] = {mando(ch[0], 1496)*LQR_REFERENCIA_MAX_RAD,
                                       mando(ch[1], 1524)*LQR_REFERENCIA_MAX_RAD};
        bool imu_sombra = pose_disponible && (strcmp(imu_estado, "Midiendo") == 0 ||
            strcmp(imu_estado, "Calibracion aplicada; validacion independiente pendiente") == 0);
        bool sombra_ok = control_sombra_paso(&estado_sombra,
            imu_sombra && tiempo_valido && receptor && red_segura && !emergencia && !ota &&
            !ch5 && !mando_habilitado && !armado,
            dt, fminf(2000, fmaxf(1000, ch[2])), estado, &estado[3],
            refs_sombra, &salida_sombra);

        if (ahora - envio >= 100000) {
            envio = ahora;
            char pose[96] = "null", torques[96] = "null", sombra[96] = "null";
            char bruto[96]="null", gyrobruto[96]="null", json[1200];
            float ac[3], gy[3];
            if (imu_crudo(ac,gy)) {
                snprintf(bruto,sizeof bruto,"[%.0f,%.0f,%.0f]",ac[0],ac[1],ac[2]);
                snprintf(gyrobruto,sizeof gyrobruto,"[%.3f,%.3f,%.3f]",gy[0],gy[1],gy[2]);
            }
            if (pose_disponible) {
                snprintf(pose, sizeof pose, "[%.3f,%.3f,%.3f]", angulos[0], angulos[1], angulos[2]);
                if (imu_valida) snprintf(torques, sizeof torques, "[%.5f,%.5f,%.5f]", torque[0], torque[1], torque[2]);
            }
            if (sombra_ok) snprintf(sombra, sizeof sombra, "[%.3f,%.3f,%.3f]",
                salida_sombra.roll_us, salida_sombra.pitch_us, salida_sombra.yaw_us);
            const char *modo = actualizacion_bloqueada() ? "Actualizacion OTA bloqueada" : emergencia ? "Parada de emergencia" : !red_segura ? (telemetria_red_enclavada() ? "Red perdida; reinicio requerido" : "Esperando laptop") : !LQR_ACTUAR ? (armado ? "Banco manual sin estabilizacion" : "Banco manual desarmado") :
                !hardware ? "Faltan parametros" : armado ? (CONTROL_ACTITUD_REFERENCIA ? "Control de referencia PWM activo experimental" : "LQR fisico activo") : "Desarmado";
            int media = (pwm[0] + pwm[1] + pwm[2] + pwm[3]) / 4;
            int n = snprintf(json, sizeof json,
                "{\"tipo\":\"uav_lqr\",\"ch\":[%d,%d,%d,%d,%d,%d],"
                "\"esc\":%d,\"pwm\":[%d,%d,%d,%d],\"habilitado\":%s,"
                "\"imu\":\"%s\",\"ang\":%s,\"tau\":%s,\"diego_sombra_us\":%s,\"sombra_saturada\":%s,\"acc_raw\":%s,\"gyro_raw\":%s,\"seq_us\":%lld,\"modo\":\"%s\",\"escala\":%.3f,"
                "\"controlador\":\"%s\",\"correccion_pwm_us\":[%.3f,%.3f,%.3f],\"mando_habilitado\":%s,\"emergencia\":%s,\"receptor_ok\":%s,\"parada_id\":\"%s\",\"causas_desarmado\":%lu}",
                ch[0], ch[1], ch[2], ch[3], ch[4], ch[5], media,
                pwm[0], pwm[1], pwm[2], pwm[3], armado ? "true" : "false",
                imu_estado, pose, torques, sombra, sombra_ok && salida_sombra.saturado ? "true" : "false", bruto, gyrobruto, (long long)ahora, modo, escala,
                CONTROL_ACTITUD_REFERENCIA ? "diego_pwm" : "lqr_fisico",
                correccion_control[0], correccion_control[1], correccion_control[2],
                mando_habilitado ? "true" : "false", emergencia ? "true" : "false", receptor ? "true" : "false", telemetria_parada_id(), (unsigned long)ultimo_desarmado);
            if (n > 0 && n < sizeof json) telemetria_send(json);
        }
        vTaskDelayUntil(&despertar, pdMS_TO_TICKS(LQR_PERIODO_MS));
    }
}
