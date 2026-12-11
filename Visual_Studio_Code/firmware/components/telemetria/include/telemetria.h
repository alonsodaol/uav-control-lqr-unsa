#pragma once
#include <stdbool.h>
#include <stdint.h>
void telemetria_init(void);
void telemetria_send(const char *json);
// La liberacion exige una solicitud y condiciones seguras.
bool telemetria_emergencia(void);
void telemetria_liberar_si_seguro(bool seguro);
const char *telemetria_parada_id(void);
// Requiere latidos recientes de la laptop; un fallo queda enclavado hasta reinicio.
bool telemetria_red_segura(void);
bool telemetria_red_enclavada(void);
