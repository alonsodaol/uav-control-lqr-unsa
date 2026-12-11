# UAV: simulación de altura y actitud con LQR discreto

Proyecto del curso Sistemas de Control Avanzado, UNSA. El modelo de Simulink estudia altura, roll y pitch con entradas ideales y perturbaciones hipotéticas. No es un controlador de vuelo validado.

## Ejecutar
Abra MATLAB y cambie a la carpeta de estos archivos, después ejecute `abrir_lqr_interactivo`. El modelo fue comprobado en MATLAB/Simulink R2026b con una ejecución corta. `calcular_ganancias_lqr` requiere Control System Toolbox.

## Alcance y procedencia
Los scripts de esta carpeta fueron desarrollados para el proyecto con asistencia de OpenAI Codex y se basan en los apuntes de J. C. Cutipa-Luque, Temas 14 y 15. Los integrantes deben revisarlos y asumir responsabilidad por su presentación. No se incluye el controlador PID de Diego, que se usó como referencia de terceros en otro experimento HIL. Los valores de inercia y perturbación son supuestos, no mediciones; el modelo visual utiliza la geometría medida. El modelo usa fuerza total ideal, no motores individuales. No hay validación de vuelo.

Ver `LEEME_LQR.md` y `COMPARATIVA_FISICO_SIMULACION.md`. Las gráficas y el CSV son resultados simulados.

