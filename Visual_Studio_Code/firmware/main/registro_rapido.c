#include "registro_rapido.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include <stdio.h>
#include <string.h>

static QueueHandle_t cola;
static uint32_t descartados;
static void enviar(void *arg) {
    (void)arg;
    int fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (fd < 0) { vTaskDelete(NULL); return; }
    struct sockaddr_in destino = {.sin_family=AF_INET, .sin_port=htons(4215)};
    destino.sin_addr.s_addr = inet_addr("192.0.2.1");
    registro_muestra_t m;
    while (xQueueReceive(cola, &m, portMAX_DELAY) == pdTRUE) {
        char b[700];
        int n = snprintf(b,sizeof b,"{\"seq\":%lu,\"drop\":%lu,\"t_us\":%lld,\"dt\":%.6f,\"x\":[%.5f,%.5f,%.5f,%.5f,%.5f,%.5f],\"ref\":[%.5f,%.5f,%.5f],\"u\":[%.2f,%.2f,%.2f],\"escala\":%.4f,\"colectivo\":%.1f,\"ch\":[%d,%d,%d,%d,%d,%d],\"pwm\":[%d,%d,%d,%d],\"imu\":%d,\"armado\":%d,\"red\":%d}",
            (unsigned long)m.secuencia,(unsigned long)m.descartados,(long long)m.tiempo_us,m.dt,
            m.estado[0],m.estado[1],m.estado[2],m.estado[3],m.estado[4],m.estado[5],
            m.referencia[0],m.referencia[1],m.referencia[2],m.correccion[0],m.correccion[1],m.correccion[2],m.escala,m.colectivo,
            m.ch[0],m.ch[1],m.ch[2],m.ch[3],m.ch[4],m.ch[5],m.pwm[0],m.pwm[1],m.pwm[2],m.pwm[3],m.imu_valida,m.armado,m.red_segura);
        if (n > 0 && n < sizeof b) sendto(fd,b,n,MSG_DONTWAIT,(struct sockaddr *)&destino,sizeof destino);
    }
    close(fd);
    vTaskDelete(NULL);
}
void registro_rapido_iniciar(void) {
    cola=xQueueCreate(8,sizeof(registro_muestra_t));
    if (cola && xTaskCreate(enviar,"registro_udp",4096,NULL,2,NULL) != pdPASS) { vQueueDelete(cola); cola=NULL; }
}
void registro_rapido_encolar(registro_muestra_t *m) {
    if (!cola || !m) return;
    m->descartados=descartados;
    if (xQueueSend(cola,m,0)!=pdTRUE) descartados++;
}
