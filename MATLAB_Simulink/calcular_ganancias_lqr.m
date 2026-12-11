% Recalculo de ganancias LQR discreto: Control System Toolbox requerido.
Ts=0.05; Ixx=0.0221; A=[1 Ts;0 1];
Bz=[Ts^2/2;Ts]; Br=Bz/Ixx;
Qz=diag([4 2]); Rz=1; Qr=diag([1 .2]); Rr=4;
[Kaltura,Paltura,polos_altura]=dlqr(A,Bz,Qz,Rz);
[Kactitud,Pactitud,polos_actitud]=dlqr(A,Br,Qr,Rr);
disp('K altura (aceleracion):'); disp(Kaltura); disp('K actitud (torque):'); disp(Kactitud);
disp('Polos discretos altura y actitud:'); disp(polos_altura); disp(polos_actitud);
