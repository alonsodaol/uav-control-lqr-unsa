function msfcn_uav_esp32(block)
setup(block);
end
function setup(block)
block.NumInputPorts=1;block.NumOutputPorts=1;
block.SetPreCompInpPortInfoToDynamic;block.SetPreCompOutPortInfoToDynamic;
block.InputPort(1).Dimensions=12;block.InputPort(1).DirectFeedthrough=true;
block.OutputPort(1).Dimensions=4;block.SampleTimes=[0.02 0];
block.SimStateCompliance='DisallowSimState';
block.RegBlockMethod('Start',@start);block.RegBlockMethod('Outputs',@outputs);block.RegBlockMethod('Terminate',@finish);
end
function start(block)
global uav_hil_serial_estado
port=evalin('base','puerto_esp32'); h=serialport(port,115200,'Timeout',2);configureTerminator(h,'LF');pause(2);flush(h);uav_hil_serial_estado=struct('serial',h,'seq',0,'inicio',tic,'atrasos',0);
end
function outputs(block)
global uav_hil_serial_estado
s=uav_hil_serial_estado;s.seq=s.seq+1;estado=block.InputPort(1).Data(:);x=estado([4 5 6 10 11 12]);
if any(~isfinite(x)),error('Estado no finito: prueba detenida');end
msg=sprintf('H %u %.5f %.9g %.9g %.9g %.9g %.9g %.9g 0 0 0 1400',s.seq,0.02,x);
writeline(s.serial,msg); t=tic; found=false;
while toc(t)<2
 line=char(readline(s.serial));v=sscanf(line,'R %u %d %d %d %d %d %f %f %f %f');
 if numel(v)==10 && v(1)==s.seq
   if v(2)~=1,error('Controlador rechazo la muestra %d',s.seq);end
   block.OutputPort(1).Data=v(3:6)-1400;found=true;break;
 end
end
if ~found,error('Sin respuesta valida del ESP32 para muestra %d',s.seq);end
objetivo=s.seq*0.02; demora=objetivo-toc(s.inicio);if demora>0,pause(demora);else,s.atrasos=s.atrasos+1;end
uav_hil_serial_estado=s;
end
function finish(block)
global uav_hil_serial_estado
s=uav_hil_serial_estado;if ~isempty(s),fprintf('HIL: %d muestras; %d fuera de plazo; tiempo %.3f s\n',s.seq,s.atrasos,toc(s.inicio));assignin('base','hil_plazos',struct('muestras',s.seq,'tardias',s.atrasos,'duracion',toc(s.inicio)));delete(s.serial);uav_hil_serial_estado=[];end
end
