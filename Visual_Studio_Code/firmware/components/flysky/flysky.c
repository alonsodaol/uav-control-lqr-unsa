#include "flysky.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
static const int pins[]={4,5,6,7,15,16};
static uint32_t start[6],last[6];
static int width[6];
static bool rising[6],seen[6];
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static void edge(void *arg){
 int i=(intptr_t)arg; uint32_t now=esp_timer_get_time();
 portENTER_CRITICAL_ISR(&mux);
 if(gpio_get_level(pins[i])){start[i]=now;rising[i]=true;}
 else if(rising[i]){rising[i]=false;uint32_t w=now-start[i];if(w>=900&&w<=2100){width[i]=w;last[i]=now;seen[i]=true;}}
 portEXIT_CRITICAL_ISR(&mux);
}
void flysky_init(void){
 ESP_ERROR_CHECK(gpio_install_isr_service(0));
 for(int i=0;i<6;i++){
 gpio_config_t cfg={.pin_bit_mask=1ULL<<pins[i],.mode=GPIO_MODE_INPUT,.pull_up_en=1,.intr_type=GPIO_INTR_ANYEDGE};
 ESP_ERROR_CHECK(gpio_config(&cfg));ESP_ERROR_CHECK(gpio_isr_handler_add(pins[i],edge,(void*)(intptr_t)i));}
}
void flysky_read(int ch[6]){
 portENTER_CRITICAL(&mux);uint32_t now=esp_timer_get_time();
 for(int i=0;i<6;i++)ch[i]=seen[i]&&now-last[i]<=120000?width[i]:0;
 portEXIT_CRITICAL(&mux);
}
