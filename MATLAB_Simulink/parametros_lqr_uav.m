function p=parametros_lqr_uav()
% Medidos por el equipo: masa con bateria, coordenadas respecto al equilibrio.
p.masa=1.039; p.g=9.81;
p.x=[.1625 -.1580 -.1560 .1670]; p.y=[-.1655 -.1620 .1540 .1565];
% Inercias no medidas; geometria se usa solo en el dibujo.
p.Ixx=.0221;p.Iyy=.0221;p.Ts=.05;
% LQR discreto obtenido resolviendo DARE; ver calcular_ganancias_lqr.m.
p.Qaltura=diag([4 2]);p.Raltura=1;p.Kaltura=[1.88122411 2.35200984];
p.Qactitud=diag([1 .2]);p.Ractitud=4;p.Kactitud=[.37004822 .20914891];
% Perturbaciones en N*m son ejemplos, no mediciones.
p.torque_viento=.015;p.torque_manguera=.025;
end
