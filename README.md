# Proyecto UAV: control y simulación

Trabajo de Sistemas de Control Avanzado, UNSA. Desarrollado con asistencia de IA.

- [MATLAB y Simulink](MATLAB_Simulink/): simulación LQR discreta, parámetros y gráficas.
- [Firmware y visor](Visual_Studio_Code/): ESP32-S3, receptor, IMU, mezcla experimental y registros.
- [Informe y evidencias](Anexos/): informe final, captura de la interfaz y registros rápidos anonimizados.

El LQR discreto se evaluó en simulación con supuestos; el firmware físico utiliza un controlador experimental derivado de Artheris_Drone con prioridad de mezcla roll/pitch. Los registros y las pruebas físicas no demuestran vuelo estabilizado ni rechazo experimental de la manguera. Se conservaron atribuciones y licencias. No se incluyen credenciales ni calibraciones NVS.
