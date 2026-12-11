# Simulacion interactiva LQR - guia y limites

## Abrir
En MATLAB, cambie a esta carpeta y ejecute `abrir_lqr_interactivo`. En la ventana, introduzca una altura entre 0 y 3 m y presione Enter; pulse INICIAR. Active VIENTO o MANGUERA durante la ejecucion y pulse nuevamente para retirarlos. El programa pretende seguir el reloj, pero no garantiza tiempo real determinista.

## Fundamento y bibliografia
Juan C. Cutipa-Luque, Sistemas de Control Avanzado, Temas 14 y 15, pp. 2 y 13-14: modelo de espacio de estados, u=-Gx, funcional cuadratico y ecuacion algebraica de Riccati. Aqui se emplea su equivalente discreto y dos subsistemas por eje con estados completos; no se implementa filtro de Kalman, LQG, MRAC ni integral.

Ts=0.05 s. A=[1 Ts;0 1]. Altura: estado [z-z_ref; velocidad_z], B=[Ts^2/2;Ts], entrada aceleracion ideal. Q=diag(4,2), R=1; K=[1.88122411 2.35200984]. Actitud: estado [angulo; velocidad angular], B=[Ts^2/2;Ts]/I, con I=0.0221 kg m^2 supuesto. Q=diag(1,0.2), R=4; K=[0.37004822 0.20914891]. El comando se satura. `calcular_ganancias_lqr.m` recalcula con dlqr si esta disponible Control System Toolbox.

La masa medida es 1.039 kg, y las posiciones de motores medidas se usan en la geometria visual. En este modelo simplificado las entradas son empuje total y torque ideales: la masa se usa para convertir la aceleracion de control en empuje total ideal T=m(g+a); al sustituir en la dinamica ideal se cancela y la geometria NO interviene en la dinamica. Los motores individuales, tiempo de respuesta y empuje PWM no se modelan. Inercias y torques de viento (0.015 N m) y manguera (0.025 N m) son hipotesis. Posicion horizontal fija. Sin sensor de altura ni modelo de bateria. Con perturbacion constante el LQR sin integral puede quedar con error permanente; al retirarla deberia retornar hacia cero. NO representa el firmware en ESP32 ni valida el vuelo. Es solo simulacion en PC; el HIL anterior permanece en HIL.

## Graficas
Las figuras y el caso predefinido fueron generados con el mismo modelo discreto: altura objetivo 1 m, viento hipotetico entre 5 y 9 s, manguera entre 13 y 17 s. Son resultados teoricos reproducibles, no mediciones del dron.
