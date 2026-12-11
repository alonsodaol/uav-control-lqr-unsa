#pragma once
#include <stdbool.h>
#include <stdint.h>

// Solo la tarea de control modifica este estado. Un fallo tras el primer latido
// queda enclavado hasta reiniciar; al inicio no se autoriza ningun armado.
typedef struct {
    bool observado;
    bool enclavado;
    int64_t ultimo_us;
} heartbeat_guard_t;

static inline bool heartbeat_guard_paso(heartbeat_guard_t *g, int64_t ahora_us,
                                      bool wifi, bool desconexion, bool latido)
{
    const int64_t plazo_us = 1250000;
    if (g->enclavado) return false;
    if (g->observado && (!wifi || desconexion || ahora_us < g->ultimo_us ||
                         ahora_us - g->ultimo_us >= plazo_us)) {
        g->enclavado = true;
        return false;
    }
    if (latido && wifi && !desconexion) {
        g->observado = true;
        g->ultimo_us = ahora_us;
    }
    return g->observado && wifi && !desconexion;
}
