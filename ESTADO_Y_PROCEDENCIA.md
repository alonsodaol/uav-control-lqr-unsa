# Estado de los archivos y procedencia

Este índice distingue los resultados disponibles de lo que aún falta validar. Los integrantes deben confirmar la distribución individual de tareas antes de presentarla como tal.

| Material | Qué contiene y evidencia disponible | Alcance o pendiente |
|---|---|---|
| `Anexos/Informe_final_UAV_IEEE.pdf` | Informe con fotografías, geometría, conexiones y análisis matemático. | El PDF distingue resultados simulados de observaciones físicas. |
| `Anexos/Informe_fuente/` | Fuente LaTeX, figuras y clase IEEEtran para editar el informe. | Algunas imágenes y la clase son de terceros y conservan su atribución. |
| `MATLAB_Simulink/` | Modelo LQR discreto, scripts, gráfica y CSV del escenario ideal. | Inercias y perturbaciones supuestas; el modelo no representa individualmente los cuatro motores ni valida vuelo. |
| `MATLAB_Simulink/HIL/` | Modelo y resultado de un intercambio USB anterior entre ESP32 y una planta simulada. | Usa otro controlador; 361 de 601 muestras excedieron el plazo objetivo acumulado. No valida el LQR actual ni demuestra tiempo real determinista. |
| `Visual_Studio_Code/firmware/` | Firmware ESP32-S3 con la ruta LQR seleccionada: realimentación de estados y mezcla de torque a órdenes individuales de motor. | La actuación queda bloqueada porque la caracterización de empuje/PWM y el coeficiente de reacción yaw están pendientes. La compilación anterior fue de otra revisión y no acredita que este LQR se haya cargado o probado en vuelo. |
| `Visual_Studio_Code/visor/` | Interfaz, servidor, telemetría y pruebas automáticas. | Las pruebas de código no certifican medidas físicas, comunicación real ni failsafe. |
| `Anexos/registro_*` | Registros disponibles de ensayos con y sin hélices. | Las órdenes enviadas no miden RPM ni empuje; no identifican por sí solas la causa de oscilaciones. |
| Videos | Enlace de Drive en el anexo B del informe. | El equipo seleccionará los videos que correspondan antes de añadirlos al repositorio. |

## Procedencia y permisos

El equipo reportó el montaje y las mediciones y desarrolló el material del proyecto con asistencia de IA. El controlador experimental de actitud es una adaptación de [Artheris_Drone, revisión e00e83ed](https://github.com/Diegui3o/Artheris_Drone/blob/e00e83ed29721455e6dea21e861843b219056dfb/src/manual_mode.cpp); el cambio de nombres no altera su procedencia. Al consultar GitHub no se detectó licencia en el repositorio de origen ni un archivo LICENSE en el árbol de esa revisión. **Los permisos de reutilización y publicación de esa adaptación siguen pendientes de confirmación con su titular.** La atribución por sí sola no acredita el permiso. La biblioteca Three.js y su licencia están identificadas en `Visual_Studio_Code/visor/`; el informe atribuye la figura de terceros.

## Comprobaciones documentadas

- La configuración LQR publicada se preparó para dejar `CONTROL_ACTITUD_REFERENCIA=0`, `LQR_ACTUAR=1` y `LQR_PARAMETROS_MEDIDOS=0`. La validación de actuadores impide armar mientras falten sus parámetros.
- La compilación y las pruebas locales de `control_actitud`, prioridad de mezcla y `control_sombra` pertenecen a una revisión anterior; no se flasheó ni se probó en vuelo esta configuración LQR como parte de esta actualización.
- Ocho pruebas del visor superadas con `node --test *.test.cjs`; no prueban la electrónica conectada.
- Los resultados de MATLAB y del HIL se documentan en sus respectivos archivos de instrucciones y registros. No se afirma que se hayan repetido en esta revisión editorial.
- No se dispone de una demostración concluyente de vuelo estabilizado ni de un ensayo real de manguera. Mantener esta distinción al exponer.
