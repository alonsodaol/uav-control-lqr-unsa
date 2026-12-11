% Reproduccion 3D de los resultados HIL guardados; no representa video real.
load('resultado_hil.mat');
X=resultado.get('x_hil'); P=resultado.get('delta_pwm'); t=X.Time; v=squeeze(X.Data); if size(v,1)~=numel(t), v=v'; end
p=squeeze(P.Data); if size(p,1)~=numel(P.Time), p=p'; end
ang=v(:,4:6)*180/pi;
f=figure('Name','UAV HIL - movimiento y graficas','Color','w','NumberTitle','off','Position',[60 80 1400 750]);
tiledlayout(f,2,2,'TileSpacing','compact');
a=nexttile([2 1]); hold(a,'on'); grid(a,'on'); axis(a,'equal');
xlim(a,[-.5 .5]); ylim(a,[-.5 .5]); zlim(a,[-.35 .45]); view(a,35,22);
xlabel(a,'Frente X (m)'); ylabel(a,'Izquierda Y (m)'); zlabel(a,'Altura visual (m)');
title(a,'Reproduccion 3D de actitud - posicion fija');
patch(a,[-.5 .5 .5 -.5],[-.5 -.5 .5 .5],[-.3 -.3 -.3 -.3],[.88 .91 .93],'FaceAlpha',0.65,'EdgeColor','none');
% Coordenadas medidas: X hacia el frente, Y hacia la izquierda.
mx=[.1625 -.158 -.156 .167]; my=[-.1655 -.162 .154 .1565];
g=hgtransform('Parent',a);
for j=1:4
 line([0 mx(j)],[0 my(j)],[0 0],'Parent',g,'Color',[.15 .15 .18],'LineWidth',7);
 th=linspace(0,2*pi,60); line(mx(j)+.065*cos(th),my(j)+.065*sin(th),zeros(size(th)),'Parent',g,'Color',[.3 .55 .75],'LineWidth',1);
 line(mx(j)+[-.055 .055],my(j)+[0 0],[.01 .01],'Parent',g,'Color',[.1 .3 .55],'LineWidth',3);
 text(mx(j),my(j),.035,sprintf('M%d',j),'Parent',g,'FontWeight','bold','FontSize',12);
end
patch('XData',[.07 .07 -.07 -.07],'YData',[-.06 .06 .06 -.06],'ZData',[.012 .012 .012 .012],'FaceColor',[.2 .28 .34],'Parent',g);
text(.09,0,.04,'FRENTE','Parent',g,'Color',[.7 .15 .1],'FontWeight','bold');
b=nexttile; plot(b,t,ang,'LineWidth',1.4); hold(b,'on'); xline(b,5,'--','Perturbacion'); cursor1=xline(b,0,'k'); grid(b,'on'); ylabel(b,'Angulo (grados)'); title(b,'Orientacion simulada'); legend(b,'Roll','Pitch','Yaw','Location','best');
c=nexttile; plot(c,P.Time,p+1400,'LineWidth',1.2); hold(c,'on'); xline(c,5,'--'); cursor2=xline(c,0,'k'); grid(c,'on'); xlabel(c,'Tiempo simulado (s)'); ylabel(c,'Orden PWM (us)'); title(c,'Ordenes calculadas por ESP32'); legend(c,'M1','M2','M3','M4','Location','best');
annotation(f,'textbox',[.01 .01 .94 .035],'String','Resultado simulado HIL: posicion fija; masa y geometria medidas; inercias y actuadores supuestos. No es vuelo real.','EdgeColor','none','FontSize',10);
for k=1:numel(t)
 if ~isgraphics(f), break; end
 phi=v(k,4); theta=v(k,5); psi=v(k,6);
 Rx=[1 0 0;0 cos(phi) -sin(phi);0 sin(phi) cos(phi)]; Ry=[cos(theta) 0 sin(theta);0 1 0;-sin(theta) 0 cos(theta)]; Rz=[cos(psi) -sin(psi) 0;sin(psi) cos(psi) 0;0 0 1];
 T=eye(4); T(1:3,1:3)=Rz*Ry*Rx; set(g,'Matrix',T); cursor1.Value=t(k); cursor2.Value=t(k); title(a,sprintf('Actitud simulada - t = %.1f s',t(k))); drawnow limitrate; if k<numel(t), pause(min(t(k+1)-t(k),.05)); end
end
