# Contraste: plataforma física y simulación LQR

## Finalidad
Proyecto: control de un UAV sujeto a perturbaciones asociadas a viento y manguera. La plataforma física aporta componentes, mediciones y pruebas reales; la simulación permite estudiar un modelo hipotético antes de integrar el control. Ninguna demostración de vuelo estabilizado está verificada.

| Aspecto | Plataforma física: avance comunicado | Simulación LQR interactiva | Aporte y diferencia |
|---|---|---|---|
| Masa | 1,039 kg con batería | 1,039 kg en T=m(g+a) | Relaciona aceleración ideal y empuje total; en el modelo ideal la masa se cancela al obtener la aceleración. No mide empuje. |
| Geometría | Medida respecto al punto de equilibrio con batería | Motor 1: (0,1625; -0,1655), M2: (-0,1580; -0,1620), M3: (-0,1560; 0,1540), M4: (0,1670; 0,1565) m. X adelante, Y izquierda. | Dibujo 3D; aún no se utiliza como matriz de mezcla en esta simulación. |
| Actitud | MPU6050: el usuario confirmó que roll y pitch cambian correctamente al mover el dron; calibración de seis posiciones guardada según usuario. | Se conocen estados de ángulo y velocidad angular sin ruido ni retardo. | La IMU puede alimentar una estimación futura; la simulación actual no valida calibración ni imita su ruido. |
| Motores y ESC | Funcionamiento y diferencias entre motores observados por el usuario; no se dispone aquí de un registro de empuje por PWM. | Empuje total ideal y torques ideales. | La física aporta qué calibrar y medir; aún no hay saturaciones, tiempos o fallos individuales representativos de los ESC. |
| Mando | FlySky, entradas CH1-CH6 y habilitación CH5 probadas; failsafe no confirmado. | Altura por interfaz; perturbaciones por botones. | La simulación permite repetir escenarios; aún no utiliza mando real ni prueba de failsafe. |
| LQR | No consta vuelo estabilizado validado bajo este nuevo LQR. | LQR discreto para altura, roll y pitch, con estados completos. | Puede estudiarse el diseño, pero necesita adaptación, estimación de estados y ensayos físicos. |
| Viento/manguera | Manguera real aún no caracterizada. | Torque constante supuesto con botón: 0,015 y 0,025 N m. | Probar sensibilidad del modelo; no prueba rechazo de perturbaciones reales ni mide empuje de manguera. |
| Altura | No se ha confirmado sensor de altura. | Estado de altura ideal conocido. | Antes de control real de altura hace falta medición confiable y verificar su integración. |
| ESP32 / HIL | En un ensayo anterior, ESP32 intercambió información con Simulink ejecutando PID de Diego; plazos no garantizados. | El LQR interactivo se ejecuta en PC, no en ESP32. | El HIL anterior verifica un flujo de comunicación distinto; no es prueba de que este LQR funcione en la placa. |

## Base de clase y ecuaciones
Fuente: Juan C. Cutipa-Luque, Sistemas de Control Avanzado, Temas 14 y 15, páginas 2 y 13–14. Planta xdot=Ax+Bu, ley u=-Gx y costo integral cuadrático. Se utiliza la versión discreta: x[k+1]=Ad x[k]+Bd u[k]; J=sum(x[k]^T Q x[k]+u[k]^T R u[k]); u[k]=-Kx[k]. K se obtiene de la ecuación algebraica de Riccati discreta, script calcular_ganancias_lqr.m. Los estados se conocen idealmente; no se implementa observador de Kalman, por tanto no es LQG. No hay integrador ni MRAC en esta versión.

Altura: e=[z-zref; zdot], entrada LQR aceleración a=-Kz e; fuerza ideal T=m(g+a), zddot=T/m-g. Por construcción la masa se cancela en la respuesta ideal sin saturación individual. Actitud: x=[ángulo; velocidad angular], torque=-Kx; dinámica angular I*anguloddot=torque_control+torque_perturbación. Ts=0,05 s. Hay saturación sobre aceleración y torque, y suelo simplificado. Ixx=Iyy=0,0221 kg m² son SUPUESTAS. Ver parametros_lqr_uav.m para Q, R, K y datos.

## Qué falta para relacionar cuantitativamente
1. Registrar y validar orientación y velocidad angular con ejes del MPU y tiempos de muestreo conocidos.
2. Caracterizar empuje de hélices/ESC en banco adecuado y estimar inercias, incluida incertidumbre.
3. Incorporar distribución de fuerzas por motor, geometría, mezcla, saturaciones, tiempo de respuesta, ruido y errores del sensor.
4. Para altura real: añadir sensor y estimación; para manguera: medir fuerzas/torques de perturbación.
5. Integrar y verificar el LQR en HIL sobre ESP32, incluyendo pérdidas de comunicación y plazos; ensayos seguros de banco antes de cualquier prueba física de vuelo.

## Resultados y procedencia
Las gráficas en graficas_respuesta_lqr.png y respuesta_lqr.csv representan un escenario teórico calculado con el mismo modelo simplificado. No son mediciones experimentales. La simulación HIL PID anterior está en ../HIL. El modelo anterior LQR+I usa 2,5 kg y no representa directamente este dron. Las extensiones MRAC guardadas no fueron validadas aquí.
