# Ensayo HIL anterior: ESP32 y Simulink

La planta simulada de 12 estados intercambia datos por USB con un ESP32-S3 que ejecuta un controlador PWM de actitud derivado de Artheris_Drone; no ejecuta el LQR interactivo del proyecto. El firmware HIL no inicializa motores, receptor ni Wi-Fi. El resultado no valida vuelo físico.

El modelo usa masa 1,039 kg y geometría medidas; inercias [0,0221; 0,0221; 0,0366] kg·m², pendiente de empuje 0,002 N/µs y relación par/empuje 0,01 m son supuestos. La perturbación de 0,005 N·m desde t=5 s es hipotética.

El registro previo contiene 601 muestras durante 12 s: pico de roll 0,67437°, RMS 0,48992° entre 5 y 12 s y valor final 0,32096°. En Windows, 361 de 601 muestras se retrasaron respecto al plazo acumulado; no se demostró tiempo real determinista.

Para reproducir, revise el puerto en `crear_modelo_hil.m`, cargue exclusivamente el firmware de esta carpeta en una placa aislada de motores y ejecute `ejecutar_hil` desde MATLAB con Simulink. Esto sustituye el firmware anterior de la placa. El binario de respaldo y configuraciones locales no se publican. El ensayo se documenta como histórico; no se verifica aquí su ejecución actual.

Referencia de controlador: https://github.com/Diegui3o/Artheris_Drone/blob/e00e83ed29721455e6dea21e861843b219056dfb/src/manual_mode.cpp
