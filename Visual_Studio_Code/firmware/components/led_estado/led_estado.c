#include "led_estado.h"
#include "driver/rmt_tx.h"
static rmt_channel_handle_t canal;
static rmt_encoder_handle_t encoder;
void led_init(void){
 rmt_tx_channel_config_t cfg={.gpio_num=48,.clk_src=RMT_CLK_SRC_DEFAULT,.resolution_hz=10000000,.mem_block_symbols=64,.trans_queue_depth=1};
 ESP_ERROR_CHECK(rmt_new_tx_channel(&cfg,&canal));rmt_copy_encoder_config_t ec={};ESP_ERROR_CHECK(rmt_new_copy_encoder(&ec,&encoder));ESP_ERROR_CHECK(rmt_enable(canal));
}
void led_estado(bool on){
 rmt_symbol_word_t onda[25]={0};uint32_t grb=on?0x100000:0x001000;
 for(int i=0;i<24;i++){bool b=(grb>>(23-i))&1;onda[i]=(rmt_symbol_word_t){.level0=1,.duration0=b?8:4,.duration1=b?5:9};}
 onda[24].duration0=500;onda[24].duration1=500;
 rmt_transmit_config_t tx={0};ESP_ERROR_CHECK(rmt_transmit(canal,encoder,onda,sizeof onda,&tx));ESP_ERROR_CHECK(rmt_tx_wait_all_done(canal,100));
}

