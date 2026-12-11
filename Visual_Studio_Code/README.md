# Firmware y visor ESP32-S3

Proyecto ESP-IDF y visor de telemetría para el prototipo. El firmware publicado corresponde a la variante experimental cargada el 11/12/2026: prioriza roll y pitch en la mezcla y limita provisionalmente yaw. Mantiene las ganancias de la referencia [Artheris_Drone](https://github.com/Diegui3o/Artheris_Drone/blob/e00e83ed29721455e6dea21e861843b219056dfb/src/manual_mode.cpp). La variante no está validada para vuelo.

La copia pública sustituye la red, clave y dirección de la laptop por marcadores. Configura SSID y contraseña de forma privada en `firmware/components/telemetria/telemetria.c`; configura la IPv4 de destino tanto allí como en `firmware/main/registro_rapido.c`. Revisa la clave OTA antes de usar actualización inalámbrica. No publiques claves. Los scripts contienen rutas específicas de la computadora original.

El visor se abre con `visor/Abrir-visor.cmd` y escucha telemetría normal por UDP 4213 y registro rápido por UDP 4215. La captura rápida incluye estados, referencias, PWM solicitado, tiempo de placa y contador de descartes. No mide RPM ni empuje, y no reemplaza una prueba física o un failsafe verificado. La calibración del MPU almacenada en NVS no está incluida.

Se comprobaron compilación ESP32-S3 y pruebas de código de mezcla y límites antes de retirar credenciales; la copia pública sanitizada requiere configurar y compilar de nuevo. Se desarrolló con asistencia de IA. El visor utiliza Three.js; se conserva su licencia. Consulta las atribuciones y permisos de componentes de terceros antes de redistribuir.
