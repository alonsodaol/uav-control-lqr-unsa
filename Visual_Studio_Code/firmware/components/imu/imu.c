#include "imu.h"
#include "imu_fusion.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "nvs.h"
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static i2c_master_dev_handle_t dev;
static unsigned samples;
static bool orientacion_disponible;
bool imu_orientacion_disponible(void) { return orientacion_disponible; }
static char detalle[96];
static const char *diagnostico = "Sin respuesta I2C en 0x68/0x69";
static float bias[3],angle[3];static int64_t prev;
typedef struct { uint32_t version; float offset[3], escala[3]; } cal_t;
static cal_t cal;
static bool cal_existe, crudo_valido;
static float crudo_acc[3], crudo_giro[3];
static bool cal_valida(const cal_t *c) {
 if(c->version!=1) return false;
 for(int i=0;i<3;i++) if(!isfinite(c->offset[i]) || !isfinite(c->escala[i]) || fabsf(c->offset[i])>8000 || c->escala[i]<10000 || c->escala[i]>22000) return false;
 return true;
}
void imu_cal_iniciar(void) {
 nvs_handle_t h; size_t n=sizeof cal;
 if(nvs_open("imu_cal",NVS_READONLY,&h)!=ESP_OK) return;
 cal_t tmp; esp_err_t e=nvs_get_blob(h,"seis_caras",&tmp,&n); nvs_close(h);
 if(e==ESP_OK && n==sizeof tmp && cal_valida(&tmp)) {cal=tmp;cal_existe=true;}
}
bool imu_cal_guardar(const float offset[3], const float escala[3]) {
 cal_t tmp={.version=1}; memcpy(tmp.offset,offset,sizeof tmp.offset);memcpy(tmp.escala,escala,sizeof tmp.escala);
 if(!cal_valida(&tmp))return false;
 nvs_handle_t h; if(nvs_open("imu_cal",NVS_READWRITE,&h)!=ESP_OK)return false;
 esp_err_t e=nvs_set_blob(h,"seis_caras",&tmp,sizeof tmp); if(e==ESP_OK)e=nvs_commit(h);nvs_close(h);
 return e==ESP_OK;
}
bool imu_crudo(float acc[3],float giro[3]) {if(!crudo_valido)return false;memcpy(acc,crudo_acc,sizeof crudo_acc);memcpy(giro,crudo_giro,sizeof crudo_giro);return true;}

static bool readreg(uint8_t reg,uint8_t *data,int n){return i2c_master_transmit_receive(dev,&reg,1,data,n,10)==ESP_OK;}
static bool writeval(uint8_t reg,uint8_t val){uint8_t b[]={reg,val};return i2c_master_transmit(dev,b,2,10)==ESP_OK;}
void imu_init(void){
 i2c_master_bus_handle_t bus; i2c_master_bus_config_t c={.i2c_port=0,.sda_io_num=8,.scl_io_num=9,.clk_source=I2C_CLK_SRC_DEFAULT,.glitch_ignore_cnt=7,.flags.enable_internal_pullup=1};
 if(i2c_new_master_bus(&c,&bus)!=ESP_OK)return;
 vTaskDelay(pdMS_TO_TICKS(100));
 for(int a=0x68;a<=0x69;a++){
 if(i2c_master_probe(bus,a,20)!=ESP_OK)continue;
 i2c_device_config_t d={.dev_addr_length=I2C_ADDR_BIT_LEN_7,.device_address=a,.scl_speed_hz=100000};
 if(i2c_master_bus_add_device(bus,&d,&dev)!=ESP_OK)continue;
 diagnostico = "IMU responde pero modelo no compatible"; uint8_t id=0;if(readreg(0x75,&id,1)){ESP_LOGI("imu","WHO_AM_I=0x%02x",id);
  if (id == 0x68 && writeval(0x6b, 0x80)) {
   vTaskDelay(pdMS_TO_TICKS(150));
   bool ok = writeval(0x6b, 1) && writeval(0x6c, 0) && writeval(0x1a, 3) &&
             writeval(0x19, 4) && writeval(0x1b, 0) && writeval(0x1c, 0);
   vTaskDelay(pdMS_TO_TICKS(150));
   uint8_t ac=255, gy=255, pw=255;
   ok = ok && readreg(0x1c,&ac,1) && readreg(0x1b,&gy,1) && readreg(0x6b,&pw,1);
   if (ok && ac==0 && gy==0 && pw==1) return;
   diagnostico = "Error verificando configuracion MPU6050";
 }}
 i2c_master_bus_rm_device(dev);dev=NULL;}
}
static int16_t word(const uint8_t*p){return (int16_t)((p[0]<<8)|p[1]);}
static float velocidades[3], suma_cuadrados[3];

// Referencia de montaje provisional medida con el chasis nivelado.
// La gravedad no identifica la desviacion en yaw; se supone X hacia el frente.
// Validar con inclinaciones conocidas antes de usar cualquier control de vuelo.
static void sensor_a_chasis(float v[3])
{
    const float roll = 5.7f * 0.01745329252f;
    const float pitch = 0.5f * 0.01745329252f;
    const float cr = cosf(roll), sr = sinf(roll);
    const float cp = cosf(pitch), sp = sinf(pitch);
    const float x = v[0], y = v[1], z = v[2];
    v[0] = cp*x + sp*sr*y + sp*cr*z;
    v[1] = cr*y - sr*z;
    v[2] = -sp*x + cp*sr*y + cp*cr*z;
}

void imu_velocidades(float rad_s[3])
{
    for (int i = 0; i < 3; i++) rad_s[i] = velocidades[i];
}

const char *imu_read(float out[3])
{
    orientacion_disponible = false;
    crudo_valido = false;
    if (!dev) return diagnostico;
    uint8_t datos[14];
    if (!readreg(0x3b, datos, sizeof datos)) return "Error I2C";
    float ax = word(datos), ay = word(datos + 2), az = word(datos + 4);
    crudo_acc[0]=ax;crudo_acc[1]=ay;crudo_acc[2]=az;
    for(int i=0;i<3;i++) crudo_giro[i]=word(datos+8+2*i)/131.0f;
    crudo_valido=true;
    if(cal_existe) { ax=(ax-cal.offset[0])*16384.0f/cal.escala[0]; ay=(ay-cal.offset[1])*16384.0f/cal.escala[1]; az=(az-cal.offset[2])*16384.0f/cal.escala[2]; }
    float acc_chasis[3] = {ax, ay, az};
    sensor_a_chasis(acc_chasis);
    ax = acc_chasis[0]; ay = acc_chasis[1]; az = acc_chasis[2];

    float roll_acc = atan2f(ay, az) * 57.2957795f;
    float pitch_acc = atan2f(-ax, hypotf(ay, az)) * 57.2957795f;
    float gyro[3];
    for (int i = 0; i < 3; i++) gyro[i] = word(datos + 8 + 2 * i) / 131.0f;
    int64_t ahora = esp_timer_get_time();
    float dt = (ahora - prev) * 1e-6f;
    prev = ahora;
    float gravedad = sqrtf(ax * ax + ay * ay + az * az) / 16384.0f;
    if (samples < 200) {
        if (gravedad < 0.85f || gravedad > 1.15f) {
            samples = 0;
            for (int i = 0; i < 3; i++) { bias[i] = 0; suma_cuadrados[i] = 0; }
            snprintf(detalle,sizeof detalle,"Calibracion: accel %.2fg fuera de rango [%.0f %.0f %.0f]",gravedad,ax,ay,az);
            return detalle;
        }
        for (int i = 0; i < 3; i++) {
            bias[i] += gyro[i] / 200.0f;
            suma_cuadrados[i] += gyro[i] * gyro[i] / 200.0f;
        }
        samples++;
        angle[0] = roll_acc;
        angle[1] = pitch_acc;
        angle[2] = 0;
        if (samples == 200) {
            bool quieto = true;
            for (int i = 0; i < 3; i++) {
                quieto = quieto && suma_cuadrados[i] - bias[i] * bias[i] < 2.25f;
            }
            if (!quieto) {
                samples = 0;
                for (int i = 0; i < 3; i++) { bias[i] = 0; suma_cuadrados[i] = 0; }
                return "Repetir calibracion inmovil";
            }
        }
        snprintf(detalle,sizeof detalle,"Calibrando %u/200: mantener inmovil",samples);
        return detalle;
    }
    for (int i = 0; i < 3; i++) velocidades[i] = (gyro[i] - bias[i]) * 0.01745329252f;
    sensor_a_chasis(velocidades);
    if (dt <= 0 || dt > 0.05f) return "Muestra IMU tardia";
    float phi = angle[0] * 0.01745329252f, theta = angle[1] * 0.01745329252f;
    if (fabsf(cosf(theta)) < 0.2f) {
        angle[0] = roll_acc;
        angle[1] = pitch_acc;
        return "Fuera de rango de actitud";
    }
    // Cinemática Euler ZYX, ejes del montaje X delante, Y izquierda, Z arriba.
    float p = velocidades[0], q = velocidades[1], r = velocidades[2];
    float phi_dot = p + sinf(phi) * tanf(theta) * q + cosf(phi) * tanf(theta) * r;
    float theta_dot = cosf(phi) * q - sinf(phi) * r;
    float psi_dot = (sinf(phi) * q + cosf(phi) * r) / cosf(theta);
    angle[0] += phi_dot * dt * 57.2957795f;
    angle[1] += theta_dot * dt * 57.2957795f;
    angle[2] = remainderf(angle[2] + psi_dot * dt * 57.2957795f, 360);
    float correccion = imu_peso_acelerometro(gravedad) * dt / (0.5f + dt);
    angle[0] = remainderf(angle[0] + correccion * remainderf(roll_acc - angle[0], 360), 360);
    angle[1] += correccion * (pitch_acc - angle[1]);
    for (int i = 0; i < 3; i++) out[i] = angle[i];
    orientacion_disponible = true;
    if (cal_existe) return "Calibracion aplicada; validacion independiente pendiente";
    return "Midiendo";
}
