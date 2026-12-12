# Firmware físico LQR y visor ESP32-S3

Proyecto ESP-IDF y visor de telemetría para el prototipo. La ruta seleccionada en la configuración publicada es el controlador LQR de `firmware/components/lqr/`: `lqr_torque()` calcula los torques con realimentación de los seis estados y `lqr_mezclar()` los convierte en órdenes individuales para M1–M4. `firmware/main/main.c` conecta esa ruta al lazo de control cuando los parámetros de los actuadores son válidos.

## Archivos del controlador LQR

- [Ley de control y mezcla LQR](firmware/components/lqr/lqr.c): cálculo de torques y distribución a los motores.
- [Ganancias LQR](firmware/components/lqr/include/lqr_ganancias.h): matriz de realimentación de estados.
- [Configuración LQR](firmware/components/lqr/include/lqr_config.h): selección del controlador y parámetros de actuadores.
- [Integración con el ESP32-S3](firmware/main/main.c): lectura de la IMU, referencias y llamada al controlador.
- [Cálculo de ganancias](visor/configuracion.cjs): diseño discreto y generación de las cabeceras a partir de los parámetros guardados.

**Estado físico:** la implementación LQR está incorporada, pero no se declara aplicada a los motores ni validada en vuelo. La configuración incluida mantiene `LQR_ACTUAR=1` y `LQR_PARAMETROS_MEDIDOS=0`; como el coeficiente de reacción yaw y las cuatro pendientes de empuje por PWM no están disponibles, `lqr_actuadores_validos()` bloquea el armado. Esta protección evita usar el mezclador con parámetros incompletos. La masa, los brazos medidos y las inercias nominales permiten calcular el diseño de realimentación, pero no sustituyen la caracterización de cada actuador. La ruta de controlador experimental de actitud queda como variante seleccionable y no es la configuración física por defecto.

La copia pública sustituye la red, clave y dirección de la laptop por marcadores. Configura SSID y contraseña de forma privada en `firmware/components/telemetria/telemetria.c`; configura la IPv4 de destino tanto allí como en `firmware/main/registro_rapido.c`. Revisa la clave OTA antes de usar actualización inalámbrica. No publiques claves. Los scripts contienen rutas específicas de la computadora original.

El visor se abre con `visor/Abrir-visor.cmd` y escucha telemetría normal por UDP 4213 y registro rápido por UDP 4215. La captura rápida incluye estados, referencias, PWM solicitado, tiempo de placa y contador de descartes. No mide RPM ni empuje, y no reemplaza una prueba física o un failsafe verificado. La calibración del MPU almacenada en NVS no está incluida.

La compilación anterior y las pruebas documentadas corresponden a una revisión experimental anterior; no acreditan esta configuración LQR ni el funcionamiento de la placa. Antes de intentar accionar motores, hay que completar y verificar la caracterización de los actuadores, revisar signos de mezcla con hélices retiradas y realizar pruebas progresivas en banco. La copia pública requiere configurar credenciales y volver a compilar. Se desarrolló con asistencia de IA. El visor utiliza Three.js; se conserva su licencia. Consulta las atribuciones y permisos de componentes de terceros antes de redistribuir.
