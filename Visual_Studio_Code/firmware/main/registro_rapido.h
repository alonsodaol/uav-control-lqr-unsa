#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint32_t secuencia, descartados;
    int64_t tiempo_us;
    float dt, estado[6], referencia[3], correccion[3], escala, colectivo;
    int ch[6], pwm[4];
    bool imu_valida, armado, red_segura;
} registro_muestra_t;
void registro_rapido_iniciar(void);
void registro_rapido_encolar(registro_muestra_t *m);
