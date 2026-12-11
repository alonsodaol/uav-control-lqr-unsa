#include "../imu_fusion.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(fabsf(imu_peso_acelerometro(1.0f)-1.0f)<1e-6f);
    assert(fabsf(imu_peso_acelerometro(1.075f)-0.5f)<1e-5f);
    assert(fabsf(imu_peso_acelerometro(0.925f)-0.5f)<1e-5f);
    assert(imu_peso_acelerometro(1.3f)==0);
    assert(imu_peso_acelerometro(0.7f)==0);
    assert(imu_peso_acelerometro(NAN)==0);
    // Una aceleración de 1.3g anula la corrección gravitatoria, conserva gyro.
    float dt=.02f, angle=5.0f, gyro=10.0f, accel_angle=40.0f;
    angle+=gyro*dt;
    angle+=imu_peso_acelerometro(1.3f)*dt/(.5f+dt)*(accel_angle-angle);
    assert(fabsf(angle-5.2f)<1e-5f);
    puts("OK: fusion a 1g y aceleracion dinamica con propagacion gyro");
    return 0;
}
