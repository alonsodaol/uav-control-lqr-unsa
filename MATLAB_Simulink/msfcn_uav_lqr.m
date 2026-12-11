function msfcn_uav_lqr(block)
setup(block);
end
function setup(b)
b.NumInputPorts=0; b.NumOutputPorts=1; b.OutputPort(1).Dimensions=8; b.SampleTimes=[0.05 0]; b.NumDialogPrms=0; b.SimStateCompliance='DefaultSimState';
b.RegBlockMethod('PostPropagationSetup',@post); b.RegBlockMethod('InitializeConditions',@init); b.RegBlockMethod('Outputs',@output); b.RegBlockMethod('Update',@update); b.RegBlockMethod('Start',@start);
end
function post(b)
b.NumDworks=1;b.Dwork(1).Name='estado';b.Dwork(1).Dimensions=6;b.Dwork(1).DatatypeID=0;b.Dwork(1).Complexity='Real';b.Dwork(1).UsedAsDiscState=true;
end
function init(b), b.Dwork(1).Data=zeros(6,1); end
function start(~), global UAV_GUI; UAV_GUI.reloj=tic; end
function output(b)
global UAV_GUI
s=b.Dwork(1).Data; b.OutputPort(1).Data=[s;UAV_GUI.altura;UAV_GUI.viento+UAV_GUI.manguera];
t=b.CurrentTime;
if isfield(UAV_GUI,'fig') && isgraphics(UAV_GUI.fig) && mod(round(t/.05),2)==0
 set(UAV_GUI.altline,'XData',[get(UAV_GUI.altline,'XData') t],'YData',[get(UAV_GUI.altline,'YData') s(1)]); set(UAV_GUI.refline,'XData',[get(UAV_GUI.refline,'XData') t],'YData',[get(UAV_GUI.refline,'YData') UAV_GUI.altura]);
 set(UAV_GUI.rollline,'XData',[get(UAV_GUI.rollline,'XData') t],'YData',[get(UAV_GUI.rollline,'YData') s(3)*180/pi]); set(UAV_GUI.pitchline,'XData',[get(UAV_GUI.pitchline,'XData') t],'YData',[get(UAV_GUI.pitchline,'YData') s(5)*180/pi]);
 R1=[1 0 0;0 cos(s(3)) -sin(s(3));0 sin(s(3)) cos(s(3))]; R2=[cos(s(5)) 0 sin(s(5));0 1 0;-sin(s(5)) 0 cos(s(5))]; T=eye(4);T(1:3,1:3)=R2*R1;T(3,4)=s(1);set(UAV_GUI.grupo,'Matrix',T);set(UAV_GUI.estado,'String',sprintf('t = %.1f s  |  altura = %.2f m  |  roll = %.2f grados',t,s(1),s(3)*180/pi)); drawnow;
end
if isfield(UAV_GUI,'reloj') && isfield(UAV_GUI,'realtime') && UAV_GUI.realtime
 espera=t-toc(UAV_GUI.reloj); if espera>0, pause(min(espera,.05)); end
end
end
function update(b)
global UAV_GUI
s=b.Dwork(1).Data; dt=.05; m=UAV_GUI.parametros.masa; gravedad=UAV_GUI.parametros.g; ix=UAV_GUI.parametros.Ixx; iy=UAV_GUI.parametros.Iyy;
% LQR discreto de estados completos; entradas ideales: aceleracion y torques.
Kz=UAV_GUI.parametros.Kaltura; Kr=UAV_GUI.parametros.Kactitud;
az=max(-4,min(4,Kz(1)*(UAV_GUI.altura-s(1))-Kz(2)*s(2)));
% Fuerza total ideal: equilibrio m*g y accion LQR m*az. Sin modelo de ESC/motores.
empuje_total=max(0,m*(gravedad+az)); az=empuje_total/m-gravedad;
tauroll=max(-.12,min(.12,-Kr(1)*s(3)-Kr(2)*s(4))); taupitch=max(-.12,min(.12,-Kr(1)*s(5)-Kr(2)*s(6)));
% Disturbios representan momentos externos supuestos, no fuerzas medidas.
rollacc=(tauroll+UAV_GUI.viento+UAV_GUI.manguera)/ix; pitchacc=(taupitch+0.35*UAV_GUI.viento)/iy;
s(1)=max(0,s(1)+dt*s(2)+.5*dt^2*az);s(2)=s(2)+dt*az;if s(1)==0 && s(2)<0,s(2)=0;end
s(3)=s(3)+dt*s(4)+.5*dt^2*rollacc;s(4)=s(4)+dt*rollacc;s(5)=s(5)+dt*s(6)+.5*dt^2*pitchacc;s(6)=s(6)+dt*pitchacc;
b.Dwork(1).Data=s;
end
