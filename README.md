# Proyecto UAV: control y simulación

Trabajo de Sistemas de Control Avanzado, UNSA. Desarrollado con asistencia de IA.

- [MATLAB y Simulink](MATLAB_Simulink/): simulación LQR discreta, parámetros y gráficas.
- [Firmware físico y visor](Visual_Studio_Code/): ESP32-S3, receptor, IMU, código del controlador LQR y visor.
- [Informe y evidencias](Anexos/): informe final, captura de la interfaz y registros rápidos anonimizados.
- [Estado, comprobaciones y procedencia](ESTADO_Y_PROCEDENCIA.md): qué se verificó, límites y permisos pendientes.

El firmware físico incluye la ley de realimentación de estados LQR y su mezclador de torques. La configuración publicada selecciona esa ruta, pero mantiene bloqueada la actuación porque faltan parámetros de actuadores medidos (pendientes de empuje por PWM y coeficiente de reacción yaw). Por ello, el LQR está integrado en el código, pero no se afirma que haya controlado los motores ni que se haya validado en vuelo. La simulación LQR y los registros físicos se presentan como resultados distintos; estos últimos no demuestran vuelo estabilizado ni rechazo experimental de la manguera. Se conservan las atribuciones y licencias del código de referencia que permanece como variante. No se incluyen credenciales ni calibraciones NVS.

## Integrantes y trabajo del equipo

- Cáceres Choquepuma, Jonathan Andrés — CUI 20212008.
- Cueva Ticona, Dariem Víctor — CUI 20231425.
- Quispe Iquiapaza, Alonso Daol Octavio — CUI 20231994.

El equipo realizó el montaje y las mediciones comunicadas del prototipo, desarrolló la simulación y adaptó y probó el firmware y el visor con asistencia de IA. La asignación específica de tareas por integrante debe confirmarla el equipo. Las referencias de terceros se identifican en el código y en el informe.

## Procedencia y nombres del código

Los componentes `control_actitud` y `control_sombra` son nombres descriptivos de módulos experimentales. El primero conserva la atribución a la revisión de Artheris_Drone utilizada como referencia; el equipo adaptó e integró el código. El identificador histórico `diego_sombra_us` se conserva en la telemetría por compatibilidad con placas ya programadas. Cambiar nombres no convierte código adaptado en una obra creada desde cero.
