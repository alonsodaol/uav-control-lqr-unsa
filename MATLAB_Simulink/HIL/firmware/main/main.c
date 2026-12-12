#include <stdio.h>
#include <string.h>
#include "control_actitud.h"
#include "driver/usb_serial_jtag.h"
#include "freertos/FreeRTOS.h"
void app_main(void) {
  usb_serial_jtag_driver_config_t conf={.rx_buffer_size=1024,.tx_buffer_size=1024};
  if(usb_serial_jtag_driver_install(&conf)!=ESP_OK) return;
  control_actitud_t ctrl={0}; char line[256],out[200],c; size_t used=0;
  const char *ready="UAV_HIL_READY_V1\n";usb_serial_jtag_write_bytes(ready,strlen(ready),pdMS_TO_TICKS(100));
  for(;;) {
    int got=usb_serial_jtag_read_bytes(&c,1,pdMS_TO_TICKS(50));if(got!=1)continue;
    if(c!='\n') {if(c!='\r' && used<sizeof(line)-1) line[used++]=c;else if(used>=sizeof(line)-1)used=0;continue;}
    line[used]=0;used=0;unsigned seq;float dt,x[6],ref[3],gas,u[3],scale;int pwm[4];
    int n=sscanf(line,"H %u %f %f %f %f %f %f %f %f %f %f %f",&seq,&dt,&x[0],&x[1],&x[2],&x[3],&x[4],&x[5],&ref[0],&ref[1],&ref[2],&gas);
    if(n!=12)continue;
    int ok=control_actitud_paso(&ctrl,true,dt,x,ref,gas,2000,pwm,u,&scale);
    int len=snprintf(out,sizeof out,"R %u %d %d %d %d %d %.5f %.5f %.5f %.5f\n",seq,ok,pwm[0],pwm[1],pwm[2],pwm[3],u[0],u[1],u[2],scale);
    if(len>0 && len<sizeof out)usb_serial_jtag_write_bytes(out,len,pdMS_TO_TICKS(100));
  }
}
