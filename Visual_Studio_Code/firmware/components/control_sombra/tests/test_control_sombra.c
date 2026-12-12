#include "control_sombra.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void cercano(float a, float b, float tolerancia) { assert(fabsf(a-b)<tolerancia); }

int main(void)
{
    control_sombra_t s={0}; control_sombra_salida_t out;
    const float ang[2]={0.174532925f,-0.087266463f};
    const float rate[3]={0.1f,-0.2f,0.03f};
    const float ref[2]={0,0};
    assert(control_sombra_paso(&s,true,0.02f,1300,ang,rate,ref,&out));
    cercano(out.roll_us,-88.9944f,0.02f); cercano(out.pitch_us,77.5625f,0.02f);
    cercano(out.yaw_us,-72.3400f,0.02f); assert(!out.saturado);
    control_sombra_reiniciar(&s);
    assert(control_sombra_paso(&s,true,0.02f,1500,ang,rate,ref,&out));
    cercano(out.roll_us,-57.4329f,0.02f); cercano(out.pitch_us,46.4920f,0.02f);
    cercano(out.yaw_us,-68.1080f,0.02f); assert(!out.saturado);
    control_sombra_reiniciar(&s);
    const float inclinado[2]={1.0f,-1.0f},quieto[3]={0,0,0};
    for(int i=0;i<2500;i++) assert(control_sombra_paso(&s,true,0.05f,1500,inclinado,quieto,ref,&out));
    cercano(s.integral_roll,-100,0.001f); cercano(s.integral_pitch,100,0.001f);
    assert(out.saturado); cercano(out.roll_us,-150,0.001f); cercano(out.pitch_us,150,0.001f);
    assert(!control_sombra_paso(&s,false,0.02f,1500,ang,rate,ref,&out));
    cercano(s.integral_roll,0,0.0001f); cercano(s.integral_pitch,0,0.0001f);
    cercano(out.roll_us,0,0.0001f);
    assert(!control_sombra_paso(&s,true,NAN,1500,ang,rate,ref,&out));
    assert(!control_sombra_paso(&s,true,0.02f,2200,ang,rate,ref,&out));
    float corrupto[3]={0,NAN,0};
    assert(!control_sombra_paso(&s,true,0.02f,1500,ang,corrupto,ref,&out));
    cercano(out.pitch_us,0,0.0001f);
    puts("Pruebas del controlador de diagnostico completadas.");
    return 0;
}
