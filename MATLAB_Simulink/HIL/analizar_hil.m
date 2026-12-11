% Analisis de la prueba con la placa: datos simulados, no vuelo real.
load('resultado_hil.mat'); X=resultado.get('x_hil'); P=resultado.get('delta_pwm'); t=X.Time; v=squeeze(X.Data); if size(v,1)~=numel(t),v=v';end
p=squeeze(P.Data); if size(p,1)~=numel(P.Time),p=p';end
idx=t>=5;roll=v(:,4)*180/pi;pitch=v(:,5)*180/pi;yaw=v(:,6)*180/pi;
fprintf('roll RMS desde 5s: %.5f grados; pico: %.5f grados\n',sqrt(trapz(t(idx),roll(idx).^2)/(t(end)-t(find(idx,1)))),max(abs(roll(idx))));
fprintf('roll final: %.5f grados; muestras %d, tardes %d\n',roll(end),hil_plazos.muestras,hil_plazos.tardias);
fig=figure('Visible','off','Color','w');tiledlayout(2,1);nexttile;plot(t,[roll pitch yaw],'LineWidth',1.3);xline(5,'--');grid on;ylabel('Angulo (grados)');legend('Roll','Pitch','Yaw');title('Simulacion con ESP32: perturbacion hipotetica desde 5 s');
nexttile;plot(P.Time,p+1400,'LineWidth',1);xline(5,'--');grid on;xlabel('Tiempo simulado (s)');ylabel('Orden PWM (us)');legend('M1','M2','M3','M4');set(findall(fig,'Type','axes'),'Color','w','XColor','k','YColor','k','GridColor',[.5 .5 .5]);set(findall(fig,'Type','text'),'Color','k');exportgraphics(fig,'resultado_hil.png','Resolution',150,'BackgroundColor','white');close(fig);
