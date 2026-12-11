#pragma once
#include <stdbool.h>
#include <stdint.h>
void imu_init(void);
const char *imu_read(float pose[3]);
// Devuelve la última muestra de giroscopio corregida, rad/s, misma lectura I2C.
void imu_velocidades(float rad_s[3]);
bool imu_orientacion_disponible(void);

void imu_cal_iniciar(void);
bool imu_cal_guardar(const float offset[3], const float escala[3]);
bool imu_crudo(float acc[3], float giro[3]);
