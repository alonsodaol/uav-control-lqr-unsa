% HIL experimental: modelo lineal de 12 estados y control solo de actitud: ESP32 calcula PWM; la planta es simulada.
% NO usar para vuelo. Empuje/PWM e inercias son supuestos no medidos.
clear; clc; puerto_esp32='COM14'; Ts=0.02; masa=1.039; g=9.81;
% X delante, Y izquierda, metros: M1 M2 M3 M4.
x=[.1625 -.1580 -.1560 .1670]; y=[-.1655 -.1620 .1540 .1565];
signos=[-1 1 -1 1];
I=diag([.0221 .0221 .0366]); % EJEMPLO: inercias nominales NO medidas.
pendiente=.002; kappa=.01; % SUPUESTOS NO MEDIDOS: N/us y m.
% Estado [x y z roll pitch yaw vx vy vz p q r]. Aproximacion lineal en hover.
G=pendiente*[y;-x;kappa*signos]; A=zeros(12); A(1:6,7:12)=eye(6); A(7,5)=g; A(8,4)=-g;
B=zeros(12,4); B(9,:)=pendiente/masa; B(10:12,:)=I\G; E=zeros(12,3); E(10:12,:)=I\eye(3);
M=expm([A [B E];zeros(7,19)]*Ts);Ad=M(1:12,1:12);Bd=M(1:12,13:19);
modelo='UAV_HIL_ACTITUD';if bdIsLoaded(modelo),close_system(modelo,0);end
new_system(modelo); set_param(modelo,'SolverType','Fixed-step','Solver','FixedStepDiscrete','FixedStep','0.02','StopTime','12','ReturnWorkspaceOutputs','on');
add_block('simulink/Discrete/Discrete State-Space',[modelo '/Planta UAV 12 estados'], 'A','Ad','B','Bd','C','eye(12)','D','zeros(12,7)','X0','zeros(12,1)','SampleTime','Ts','Position',[370 115 530 195]);
add_block('simulink/User-Defined Functions/Level-2 MATLAB S-Function',[modelo '/ESP32 controlador'], 'FunctionName','msfcn_uav_esp32','Position',[95 115 250 175]);
add_block('simulink/Sources/Step',[modelo '/Perturbacion roll manguera'], 'Time','5','Before','0','After','0.005','SampleTime','Ts','Position',[90 250 130 280]);
add_block('simulink/Sources/Constant',[modelo '/Torques restantes'], 'Value','[0;0]','SampleTime','Ts','Position',[90 320 135 350]);
add_block('simulink/Signal Routing/Mux',[modelo '/Entradas'], 'Inputs','3','Position',[300 125 305 320]);
add_block('simulink/Sinks/To Workspace',[modelo '/Estados'], 'VariableName','x_hil','SaveFormat','Timeseries','Position',[620 90 735 125]);
add_block('simulink/Sinks/To Workspace',[modelo '/Ordenes'], 'VariableName','delta_pwm','SaveFormat','Timeseries','Position',[185 20 305 55]);
add_block('simulink/Sinks/Scope',[modelo '/Actitud'], 'Position',[620 160 650 190]);
add_line(modelo,'Planta UAV 12 estados/1','ESP32 controlador/1','autorouting','on');add_line(modelo,'ESP32 controlador/1','Entradas/1','autorouting','on');add_line(modelo,'Perturbacion roll manguera/1','Entradas/2','autorouting','on');add_line(modelo,'Torques restantes/1','Entradas/3','autorouting','on');add_line(modelo,'Entradas/1','Planta UAV 12 estados/1','autorouting','on');add_line(modelo,'Planta UAV 12 estados/1','Estados/1','autorouting','on');add_line(modelo,'Planta UAV 12 estados/1','Actitud/1','autorouting','on');add_line(modelo,'ESP32 controlador/1','Ordenes/1','autorouting','on');
save_system(modelo); disp('Modelo generado. Ejecuta sim(modelo) con firmware HIL en COM14.');
