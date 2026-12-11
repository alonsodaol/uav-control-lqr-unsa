function abrir_lqr_interactivo
% Planta simplificada, valores supuestos, control ideal; no firmware de vuelo.
global UAV_GUI
UAV_GUI=struct('altura',1,'viento',0,'manguera',0,'realtime',true); UAV_GUI.parametros=parametros_lqr_uav();
modelo='UAV_LQR_INTERACTIVO'; if ~bdIsLoaded(modelo) && exist([modelo '.slx'],'file'), load_system(modelo); end
if ~bdIsLoaded(modelo), new_system(modelo); add_block('simulink/User-Defined Functions/Level-2 MATLAB S-Function',[modelo '/Dinamica y controles simulados'],'FunctionName','msfcn_uav_lqr','Position',[100 100 300 190]); add_block('simulink/Sinks/Scope',[modelo '/Senales'],'Position',[370 125 410 165]); add_line(modelo,'Dinamica y controles simulados/1','Senales/1'); set_param(modelo,'Solver','FixedStepDiscrete','FixedStep','0.05','StopTime','120'); save_system(modelo); end
open_system(modelo);
f=figure('Name','UAV LQR SIMULADO - NO vuelo real','NumberTitle','off','Color','w','Position',[50 50 1400 760],'CloseRequestFcn',@cerrar); UAV_GUI.fig=f;
uicontrol(f,'Style','text','String','Altura objetivo (m):','Units','normalized','Position',[.02 .93 .13 .04],'BackgroundColor','w');
uicontrol(f,'Style','edit','String','1','Units','normalized','Position',[.15 .93 .07 .04],'Callback',@altura);
uicontrol(f,'Style','togglebutton','String','VIENTO: apagado','Units','normalized','Position',[.25 .93 .15 .045],'Callback',@viento);
uicontrol(f,'Style','togglebutton','String','MANGUERA: apagada','Units','normalized','Position',[.42 .93 .17 .045],'Callback',@manguera);
uicontrol(f,'Style','pushbutton','String','INICIAR / REINICIAR','Units','normalized','Position',[.62 .93 .17 .045],'Callback',@iniciar);
uicontrol(f,'Style','pushbutton','String','DETENER','Units','normalized','Position',[.81 .93 .12 .045],'Callback',@detener);
UAV_GUI.estado=uicontrol(f,'Style','text','String','Pulsa INICIAR. LQR simulado: actitud y altura.','Units','normalized','Position',[.02 .88 .91 .04],'BackgroundColor','w');
a=axes('Parent',f,'Position',[.05 .12 .43 .70]);hold(a,'on');grid(a,'on');axis(a,'equal');xlim(a,[-.7 .7]);ylim(a,[-.7 .7]);zlim(a,[-.05 3.5]);view(a,40,20);xlabel(a,'Frente X (m)');ylabel(a,'Izquierda Y (m)');zlabel(a,'Altura (m)');title(a,'Dron virtual: posicion horizontal fija');
patch(a,[-.6 .6 .6 -.6],[-.6 -.6 .6 .6],[0 0 0 0],[.85 .9 .93]);UAV_GUI.grupo=hgtransform('Parent',a);mx=UAV_GUI.parametros.x;my=UAV_GUI.parametros.y;
for j=1:4, line([0 mx(j)],[0 my(j)],[0 0],'Parent',UAV_GUI.grupo,'LineWidth',6,'Color',[.15 .3 .5]);th=linspace(0,2*pi,50);line(mx(j)+.06*cos(th),my(j)+.06*sin(th),zeros(size(th)),'Parent',UAV_GUI.grupo,'Color',[.15 .4 .8]);text(mx(j),my(j),.04,sprintf('M%d',j),'Parent',UAV_GUI.grupo,'Color','k','FontWeight','bold');end
patch('XData',[.07 .07 -.07 -.07],'YData',[-.06 .06 .06 -.06],'ZData',[0 0 0 0],'FaceColor',[.4 .4 .45],'Parent',UAV_GUI.grupo);
b=axes('Parent',f,'Position',[.56 .55 .40 .27]);hold(b,'on');grid(b,'on');title(b,'Altura');ylabel(b,'m'); UAV_GUI.altline=plot(b,nan,nan,'b','LineWidth',1.5);UAV_GUI.refline=plot(b,nan,nan,'--r','LineWidth',1.2);legend(b,'Altura simulada','Referencia');
c=axes('Parent',f,'Position',[.56 .15 .40 .27]);hold(c,'on');grid(c,'on');title(c,'Respuesta de actitud');xlabel(c,'Tiempo (s)');ylabel(c,'grados');UAV_GUI.rollline=plot(c,nan,nan,'b','LineWidth',1.5);UAV_GUI.pitchline=plot(c,nan,nan,'r','LineWidth',1.5);legend(c,'Roll','Pitch');
end
function altura(h,~), global UAV_GUI; a=str2double(get(h,'String'));if isfinite(a)&&a>=0&&a<=3,UAV_GUI.altura=a;else,set(h,'String',num2str(UAV_GUI.altura));end,end
function viento(h,~), global UAV_GUI; UAV_GUI.viento=UAV_GUI.parametros.torque_viento*get(h,'Value'); if get(h,'Value'),set(h,'String','VIENTO: encendido');else,set(h,'String','VIENTO: apagado');end,end
function manguera(h,~), global UAV_GUI; UAV_GUI.manguera=UAV_GUI.parametros.torque_manguera*get(h,'Value');if get(h,'Value'),set(h,'String','MANGUERA: encendida');else,set(h,'String','MANGUERA: apagada');end,end
function iniciar(~,~),global UAV_GUI;set(UAV_GUI.altline,'XData',nan,'YData',nan);set(UAV_GUI.refline,'XData',nan,'YData',nan);set(UAV_GUI.rollline,'XData',nan,'YData',nan);set(UAV_GUI.pitchline,'XData',nan,'YData',nan);set_param('UAV_LQR_INTERACTIVO','SimulationCommand','start');end
function detener(~,~),if bdIsLoaded('UAV_LQR_INTERACTIVO'),set_param('UAV_LQR_INTERACTIVO','SimulationCommand','stop');end,end
function cerrar(h,~),detener([],[]);delete(h);end
