#include "control_actitud.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    control_actitud_t s = {0};
    float x[6] = {0}, ref[3] = {0}, u[3], escala;
    int pwm[4];
    assert(control_actitud_paso(&s,true,.02f,x,ref,1400,2000,pwm,u,&escala));
    for(int i=0;i<4;i++) assert(pwm[i]==1400);
    // Roll positivo, torque negativo. Derecha M1/M2 sube.
    x[0] = 0.174532925f;
    assert(control_actitud_paso(&s,true,.02f,x,ref,1400,2000,pwm,u,&escala));
    assert(fabsf(u[0]+55.12f)<.001f);
    assert(pwm[0]>1400 && pwm[1]>1400 && pwm[2]<1400 && pwm[3]<1400);
    float previo = s.integral[0];
    assert(control_actitud_paso(&s,true,.02f,x,ref,1400,2000,pwm,u,&escala));
    assert(s.integral[0]<previo);
    control_actitud_reiniciar(&s);
    x[0]=0; x[1]=.1f;
    assert(control_actitud_paso(&s,true,.02f,x,ref,1400,2000,pwm,u,&escala));
    assert(pwm[0]>pwm[1] && pwm[3]>pwm[2]);
    x[1]=0; x[2]=.1f;
    assert(control_actitud_paso(&s,true,.02f,x,ref,1400,2000,pwm,u,&escala));
    assert(pwm[0]>pwm[1] && pwm[2]>pwm[3]);
    x[2]=0; x[3]=.2f;
    control_actitud_reiniciar(&s);
    assert(control_actitud_paso(&s,true,.02f,x,ref,1400,2000,pwm,u,&escala));
    assert(fabsf(u[0]+41.252961f)<.001f);
    // Sin gas, ningún error ni tasa debe arrancar motores.
    assert(control_actitud_paso(&s,true,.02f,x,ref,1000,2000,pwm,u,&escala));
    for(int i=0;i<4;i++) assert(pwm[i]==1000);
    x[0]=.5f; x[3]=0;
    for(int k=0;k<10000;k++) {
        assert(control_actitud_paso(&s,true,.02f,x,ref,1999,2000,pwm,u,&escala));
        for(int i=0;i<4;i++) assert(pwm[i]>=1000 && pwm[i]<=2000);
    }
    assert(escala<1 && s.integral[0]==0);
    assert(!control_actitud_paso(&s,false,.02f,x,ref,1400,2000,pwm,u,&escala));
    for(int i=0;i<4;i++) assert(pwm[i]==1000);
    assert(!control_actitud_paso(&s,true,.05f,x,ref,1400,2000,pwm,u,&escala));
    x[0]=NAN;
    assert(!control_actitud_paso(&s,true,.02f,x,ref,1400,2000,pwm,u,&escala));
    for(int i=0;i<4;i++) assert(pwm[i]==1000);
    puts("OK: conversion, signos, integrales, gas minimo, saturacion, desarme y entradas invalidas");
    return 0;
}
