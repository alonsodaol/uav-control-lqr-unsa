#include "motores.h"
#include "driver/ledc.h"
#include "lqr_config.h"
static const int pins[]={10,11,12,13};
static uint32_t ticks(int us){return (us*16384U+10000)/20000;}
void motores_init(void){
 ledc_timer_config_t t={.speed_mode=LEDC_LOW_SPEED_MODE,.timer_num=LEDC_TIMER_0,.duty_resolution=LEDC_TIMER_14_BIT,.freq_hz=50,.clk_cfg=LEDC_AUTO_CLK};
 ESP_ERROR_CHECK(ledc_timer_config(&t));
 for(int i=0;i<4;i++){ledc_channel_config_t c={.gpio_num=pins[i],.speed_mode=t.speed_mode,.channel=i,.timer_sel=t.timer_num,.duty=ticks(1000)};ESP_ERROR_CHECK(ledc_channel_config(&c));}
}
void motores_us(int us) {
    const int valores[4] = {us, us, us, us};
    motores_individuales_us(valores);
}
void motores_individuales_us(const int us[4]) {
    bool valido = true;
    for (int i = 0; i < 4; i++) {
        if (us[i] < LQR_PWM_MIN || us[i] > LQR_PWM_MAX) valido = false;
    }
    for (int i = 0; i < 4; i++) {
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, i, ticks(valido ? us[i] : LQR_PWM_MIN)));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, i));
    }
}
