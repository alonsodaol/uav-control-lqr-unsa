# Proyecto UAV: control y simulación

Trabajo de Sistemas de Control Avanzado, UNSA. Desarrollado con asistencia de IA.

- [Simulación en MATLAB y Simulink](MATLAB_Simulink/): modelo interactivo, parámetros, gráficas y comparación con el prototipo. Para abrirlo, cambie a esa carpeta en MATLAB y ejecute `abrir_lqr_interactivo`.
- [Código de Visual Studio Code](Visual_Studio_Code/): firmware ESP-IDF para ESP32-S3 y visor web.

## Control aplicado

En la simulación se usa un regulador cuadrático lineal discreto (LQR): a partir de un modelo aproximado se calculan ganancias que corrigen el error de altura y actitud. Se aplican perturbaciones simuladas para observar la respuesta. El proyecto físico incluye una implementación experimental de control y telemetría; sus opciones y parámetros deben revisarse antes de compilar.

La simulación utiliza entradas ideales y parámetros estimados; sus resultados no demuestran un vuelo estable. El prototipo requiere validación adicional. Se conservaron las atribuciones y licencias de componentes de terceros.
