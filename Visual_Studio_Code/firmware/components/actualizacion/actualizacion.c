#include "actualizacion.h"
#include "imu.h"
#include "cJSON.h"
#include <math.h>
#include "ota_clave.h"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include <string.h>
#define SEGURO BIT0
#define PETICION BIT1
#define PARADO BIT2
static EventGroupHandle_t eventos;
bool actualizacion_bloqueada(void) { return eventos && (xEventGroupGetBits(eventos)&PETICION); }
void actualizacion_estado(bool seguro) {
    if (!eventos) return;
    if (seguro) {
        xEventGroupSetBits(eventos, SEGURO);
        if (actualizacion_bloqueada()) xEventGroupSetBits(eventos, PARADO);
    } else xEventGroupClearBits(eventos, SEGURO | PARADO);
}
static void reiniciar(void *arg) { vTaskDelay(pdMS_TO_TICKS(1500)); esp_restart(); }
static esp_err_t cargar(httpd_req_t *req) {
    char clave[80];
    if (httpd_req_get_hdr_value_str(req,"X-UAV-Key",clave,sizeof clave)!=ESP_OK || strcmp(clave,OTA_CLAVE))
        return httpd_resp_send_err(req,HTTPD_403_FORBIDDEN,"Clave OTA incorrecta");
    const esp_partition_t *p=esp_ota_get_next_update_partition(NULL);
    if (!p || req->content_len<=0 || req->content_len>p->size)
        return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Tamano de imagen invalido");
    if (!(xEventGroupGetBits(eventos)&SEGURO) || actualizacion_bloqueada())
        return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Desarma, baja CH5 y gas; reinicia tras otro intento OTA");
    xEventGroupSetBits(eventos,PETICION);
    if (!(xEventGroupWaitBits(eventos,PARADO,pdFALSE,pdTRUE,pdMS_TO_TICKS(2000))&PARADO))
        return httpd_resp_send_err(req,HTTPD_500_INTERNAL_SERVER_ERROR,"No se confirmaron salidas paradas");
    esp_ota_handle_t h;
    if (esp_ota_begin(p,OTA_WITH_SEQUENTIAL_WRITES,&h)!=ESP_OK)
        return httpd_resp_send_err(req,HTTPD_500_INTERNAL_SERVER_ERROR,"No se pudo iniciar OTA");
    char buffer[1024]; int restante=req->content_len;
    while(restante>0) {
        int n=httpd_req_recv(req,buffer,restante>sizeof buffer?sizeof buffer:restante);
        if(n<=0 || esp_ota_write(h,buffer,n)!=ESP_OK) {
            esp_ota_abort(h);
            return httpd_resp_send_err(req,HTTPD_500_INTERNAL_SERVER_ERROR,"Transferencia fallida; reinicia para reintentar");
        }
        restante-=n;
    }
    if(esp_ota_end(h)!=ESP_OK)
        return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Firmware invalido; arranque anterior conservado");
    if(esp_ota_set_boot_partition(p)!=ESP_OK)
        return httpd_resp_send_err(req,HTTPD_500_INTERNAL_SERVER_ERROR,"Error seleccionando firmware");
    httpd_resp_sendstr(req,"Firmware validado. Reiniciando ESP32.");
    if(xTaskCreate(reiniciar,"ota_reinicio",2048,NULL,3,NULL)!=pdPASS) esp_restart();
    return ESP_OK;
}
static esp_err_t guardar_cal(httpd_req_t *req) {
 char clave[80], body[512];
 if(httpd_req_get_hdr_value_str(req,"X-UAV-Key",clave,sizeof clave)!=ESP_OK || strcmp(clave,OTA_CLAVE))
  return httpd_resp_send_err(req,HTTPD_403_FORBIDDEN,"Clave incorrecta");
 if(req->content_len<=0 || req->content_len>=sizeof body) return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Tamano invalido");
 int pos=0;while(pos<req->content_len) {int n=httpd_req_recv(req,body+pos,req->content_len-pos);if(n<=0)return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Datos incompletos");pos+=n;}body[pos]=0;
 cJSON *doc=cJSON_ParseWithLength(body,pos), *off=doc?cJSON_GetObjectItemCaseSensitive(doc,"offset"):NULL,*esc=doc?cJSON_GetObjectItemCaseSensitive(doc,"escala"):NULL;
 float offset[3], escala[3]; bool valid=cJSON_IsArray(off)&&cJSON_IsArray(esc)&&cJSON_GetArraySize(off)==3&&cJSON_GetArraySize(esc)==3;
 for(int i=0;i<3&&valid;i++){cJSON *a=cJSON_GetArrayItem(off,i), *b=cJSON_GetArrayItem(esc,i);valid=cJSON_IsNumber(a)&&cJSON_IsNumber(b)&&isfinite(a->valuedouble)&&isfinite(b->valuedouble)&&fabs(a->valuedouble)<=8000&&b->valuedouble>=10000&&b->valuedouble<=22000;if(valid){offset[i]=a->valuedouble;escala[i]=b->valuedouble;}}
 cJSON_Delete(doc);
 if(!valid)return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Parametros invalidos");
 if(!(xEventGroupGetBits(eventos)&SEGURO) || actualizacion_bloqueada())return httpd_resp_send_err(req,HTTPD_400_BAD_REQUEST,"Desarmar y bajar CH5");
 xEventGroupSetBits(eventos,PETICION);
 if(!(xEventGroupWaitBits(eventos,PARADO,pdFALSE,pdTRUE,pdMS_TO_TICKS(2000))&PARADO))return httpd_resp_send_err(req,HTTPD_500_INTERNAL_SERVER_ERROR,"Salidas no confirmadas");
 if(!imu_cal_guardar(offset,escala))return httpd_resp_send_err(req,HTTPD_500_INTERNAL_SERVER_ERROR,"No se pudo guardar; reiniciar");
 httpd_resp_sendstr(req,"Calibracion guardada; reiniciando. Validacion independiente pendiente.");
 if(xTaskCreate(reiniciar,"cal_reinicio",2048,NULL,3,NULL)!=pdPASS)esp_restart();
 return ESP_OK;
}
void actualizacion_init(void) {
    eventos=xEventGroupCreate(); configASSERT(eventos);
    httpd_config_t cfg=HTTPD_DEFAULT_CONFIG(); cfg.server_port=8080; cfg.recv_wait_timeout=10; cfg.stack_size=8192;
    httpd_handle_t servidor=NULL;
    ESP_ERROR_CHECK(httpd_start(&servidor,&cfg));
    httpd_uri_t ruta={.uri="/firmware",.method=HTTP_POST,.handler=cargar};
    ESP_ERROR_CHECK(httpd_register_uri_handler(servidor,&ruta));
    httpd_uri_t caluri={.uri="/calibracion",.method=HTTP_POST,.handler=guardar_cal};
    ESP_ERROR_CHECK(httpd_register_uri_handler(servidor,&caluri));
}
