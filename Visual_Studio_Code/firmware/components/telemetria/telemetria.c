#include "telemetria.h"
#include <string.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "esp_timer.h"
#include "heartbeat_guard.h"

static EventGroupHandle_t estado;
static int fd;
static int comandos_fd;
static bool parada_enclavada;
static char parada_id[17];
static bool liberar_pendiente;
static struct sockaddr_in destino;
static heartbeat_guard_t vigilancia;
static uint32_t udp_enviados;
static uint32_t udp_errores;
static uint32_t udp_sin_wifi;
static int64_t udp_diag_ultimo_us;

static void red_evento(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *evento = data;
        ESP_LOGI("telemetria", "IP " IPSTR ", destino 192.0.2.1 UDP 4213",
                 IP2STR(&evento->ip_info.ip));
        xEventGroupSetBits(estado, BIT0);
    } else if (base == WIFI_EVENT &&
               (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        xEventGroupClearBits(estado, BIT0);
        if (id == WIFI_EVENT_STA_DISCONNECTED) xEventGroupSetBits(estado, BIT1);
        esp_wifi_connect();
    }
}

void telemetria_init(void)
{
    esp_err_t nvs = nvs_flash_init();
    if (nvs == ESP_ERR_NVS_NO_FREE_PAGES || nvs == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    estado = xEventGroupCreate();
    assert(estado);
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, red_evento, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, red_evento, NULL));
    wifi_config_t config = {.sta = {.ssid = "TU_RED_WIFI", .password = "CAMBIAR_CLAVE_WIFI"}};
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    destino.sin_family = AF_INET;
    destino.sin_port = htons(4213);
    destino.sin_addr.s_addr = inet_addr("192.0.2.1");
    fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ESP_ERROR_CHECK(fd < 0 ? ESP_FAIL : ESP_OK);
    comandos_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ESP_ERROR_CHECK(comandos_fd < 0 ? ESP_FAIL : ESP_OK);
    struct sockaddr_in local = {
        .sin_family = AF_INET,
        .sin_port = htons(4214),
        .sin_addr.s_addr = htonl(INADDR_ANY)
    };
    ESP_ERROR_CHECK(bind(comandos_fd, (struct sockaddr *)&local, sizeof local) < 0 ? ESP_FAIL : ESP_OK);
    ESP_ERROR_CHECK(esp_wifi_start());
}

bool telemetria_emergencia(void)
{
    // Evaluar primero: un latido tardio no puede borrar una perdida previa.
    (void)telemetria_red_segura();
    // La tarea de control no espera datos de red. Limitar trabajo por iteración.
    for (int i = 0; i < 8; ++i) {
        char mensaje[32];
        struct sockaddr_in origen;
        socklen_t longitud = sizeof origen;
        int n = recvfrom(comandos_fd, mensaje, sizeof mensaje, MSG_DONTWAIT,
                         (struct sockaddr *)&origen, &longitud);
        if (n < 0) break;
        if (origen.sin_addr.s_addr == destino.sin_addr.s_addr &&
            origen.sin_port == htons(4213) && n == 9 &&
            memcmp(mensaje, "UAV_HB_V1", 9) == 0) {
            EventBits_t bits = xEventGroupGetBits(estado);
            heartbeat_guard_paso(&vigilancia, esp_timer_get_time(),
                                  (bits & BIT0) != 0, (bits & BIT1) != 0, true);
        }
        if (origen.sin_addr.s_addr == destino.sin_addr.s_addr &&
            origen.sin_port == htons(4213) && n == 29 &&
            memcmp(mensaje, "UAV_CLEAR_V1:", 13) == 0 && parada_enclavada &&
            memcmp(mensaje + 13, parada_id, 16) == 0) liberar_pendiente = true;
        if (origen.sin_addr.s_addr == destino.sin_addr.s_addr &&
            origen.sin_port == htons(4213) && n == 28 &&
            memcmp(mensaje, "UAV_STOP_V1:", 12) == 0) {
            bool valido = true;
            for (int j = 12; j < 28; ++j) {
                char c = mensaje[j];
                valido = valido && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
            }
            if (valido) {
                parada_enclavada = true;
                memcpy(parada_id, mensaje + 12, 16);
                parada_id[16] = '\0';
            }
        }
    }
    return parada_enclavada;
}

void telemetria_liberar_si_seguro(bool seguro)
{
    if (liberar_pendiente && seguro && telemetria_red_segura()) {
        parada_enclavada = false;
    }
    liberar_pendiente = false;
}

bool telemetria_red_segura(void)
{
    // Descarta eventos de conexion anteriores al primer latido, nunca despues.
    if (!vigilancia.observado) xEventGroupClearBits(estado, BIT1);
    EventBits_t bits = xEventGroupGetBits(estado);
    return heartbeat_guard_paso(&vigilancia, esp_timer_get_time(),
                                 (bits & BIT0) != 0, (bits & BIT1) != 0, false);
}

bool telemetria_red_enclavada(void) { return vigilancia.enclavado; }

const char *telemetria_parada_id(void)
{
    return parada_id;
}

void telemetria_send(const char *json)
{
    if (xEventGroupGetBits(estado) & BIT0) {
        int enviados = sendto(fd, json, strlen(json), MSG_DONTWAIT,
                              (struct sockaddr *)&destino, sizeof destino);
        if (enviados == (int)strlen(json)) udp_enviados++;
        else udp_errores++;
        int64_t ahora = esp_timer_get_time();
        if (ahora - udp_diag_ultimo_us >= 2000000) {
            udp_diag_ultimo_us = ahora;
            ESP_LOGI("telemetria", "UDP 4213 destino 192.0.2.1: enviados=%lu errores=%lu sin_wifi=%lu ultimo=%d",
                     (unsigned long)udp_enviados, (unsigned long)udp_errores,
                     (unsigned long)udp_sin_wifi, enviados);
        }
    } else {
        udp_sin_wifi++;
    }
}

