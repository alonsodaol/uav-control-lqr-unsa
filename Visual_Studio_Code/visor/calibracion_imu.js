(() => {
const tabla=[
 ['z+','1. Normal: patas abajo, parte superior del dron hacia arriba.',2,1],
 ['z-','2. Invertido: parte inferior del dron hacia arriba.',2,-1],
 ['x+','3. Frente hacia arriba: motores M1 y M4 arriba.',0,1],
 ['x-','4. Parte trasera hacia arriba: motores M2 y M3 arriba.',0,-1],
 ['y+','5. Lado izquierdo hacia arriba: motores M3 y M4 arriba.',1,1],
 ['y-','6. Lado derecho hacia arriba: motores M1 y M2 arriba.',1,-1]
];
const caja=document.createElement('section');caja.innerHTML=`<h2>Calibración MPU6050: seis posiciones</h2>
<p>Retira las hélices. Pon CH5 abajo y CH3 al mínimo. Mantén encendido el transmisor y el receptor. Apoya el dron de forma firme sin presionar cables, antenas ni componentes. Cada eje debe quedar vertical. No lo sostengas en movimiento.</p>
<p>Coloca la posición indicada, espera a que deje de moverse y pulsa su botón. Mantén la posición 4 segundos. Puedes capturar en cualquier orden.</p><div id="caras-cal"></div>
<button id="cal-guardar" type="button">Calcular y guardar en ESP32</button><button id="cal-borrar" type="button">Borrar capturas</button><pre id="cal-estado" role="status" style="white-space:pre-wrap">Sin capturas. El código nuevo debe estar instalado en el ESP32.</pre>
<p>Tras guardar, el ESP32 reinicia y recalibra su giroscopio: deja el dron quieto y nivelado. La calibración requiere verificación independiente y no activa el LQR ni autoriza el vuelo. La página y la placa deben compartir una red de confianza.</p>`;
document.querySelector('.scene').closest('section').before(caja);
const capturas={},estado=document.getElementById('cal-estado');let ultimo=null,actual=null;
function seguro(p){return p && p.receptor_ok && !p.habilitado && !p.mando_habilitado && p.ch[4]>=900 && p.ch[4]<=1500 && p.ch[2]>=900 && p.ch[2]<=1050 && Array.isArray(p.acc_raw) && p.acc_raw.length===3 && p.acc_raw.every(Number.isFinite) && Array.isArray(p.gyro_raw) && p.gyro_raw.length===3 && p.gyro_raw.every(Number.isFinite);}
const zona=document.getElementById('caras-cal');
for(const [id,label,eje,signo] of tabla){const div=document.createElement('p');const btn=document.createElement('button');btn.type='button';btn.textContent='Capturar';const info=document.createElement('span');info.textContent=' '+label+' — pendiente';div.append(btn,info);zona.append(div);btn.onclick=()=>{if(!seguro(ultimo)){estado.textContent='Sin datos crudos válidos o mando no seguro. Receptor encendido, CH5 abajo y CH3 al mínimo.';return;} actual={id,eje,signo,inicio:Date.now(),ultimots:null,muestras:[],info};estado.textContent='Capturando '+label+' Mantén quieto 4 segundos.';};}
function procesar(p){ultimo=p;if(!actual)return;if(!seguro(p)){estado.textContent='Captura cancelada: señal ausente, CH5 activo o datos IMU no disponibles.';actual=null;return;}
 if(p.ts!==actual.ultimots){actual.ultimots=p.ts;actual.muestras.push({a:p.acc_raw.slice(),g:p.gyro_raw.slice()});}
 if(Date.now()-actual.inicio<4000)return;
 const c=actual;actual=null;const m=c.muestras;
 if(m.length<20 || Date.now()-p.ts>800){estado.textContent='Captura rechazada: pocas muestras recientes.';return;}
 const media=[0,1,2].map(i=>m.reduce((s,x)=>s+x.a[i],0)/m.length);
 const rango=[0,1,2].map(i=>Math.max(...m.map(x=>x.a[i]))-Math.min(...m.map(x=>x.a[i])));
 const velocidad=Math.max(...m.flatMap(x=>x.g.map(Math.abs)));
 const principal=media[c.eje]*c.signo,otros=media.filter((_,i)=>i!==c.eje);
 if(principal<8192 || principal>24576 || otros.some(x=>Math.abs(x)>8000) || rango.some(x=>x>1000) || velocidad>10){estado.textContent='Captura rechazada: posición incorrecta o movimiento. Revisa la orientación y repite con el dron quieto.';return;}
 capturas[c.id]=media;c.info.textContent=c.info.textContent.replace(/ — .*/, ' — capturada ('+m.length+' muestras)');estado.textContent='Capturada '+c.id+'. Continúa con las demás posiciones.';
}
window.addEventListener('telemetriaLQR',e=>procesar(e.detail));
document.getElementById('cal-borrar').onclick=()=>{actual=null;for(const k of Object.keys(capturas))delete capturas[k];for(const span of zona.querySelectorAll('span'))span.textContent=span.textContent.replace(/ — .*/,' — pendiente');estado.textContent='Capturas borradas.';};
document.getElementById('cal-guardar').onclick=async()=>{if(!seguro(ultimo)){estado.textContent='Mando inseguro o IMU sin datos. Baja CH5 y CH3.';return;}if(tabla.some(([k])=>!capturas[k])){estado.textContent='Faltan capturas de las seis posiciones.';return;}
 const ejes=['x','y','z'],offset=[],escala=[];
 for(let i=0;i<3;i++){const p=capturas[ejes[i]+'+'][i],n=capturas[ejes[i]+'-'][i];offset.push((p+n)/2);escala.push((p-n)/2);}
 if(offset.some(x=>Math.abs(x)>8000)||escala.some(x=>x<10000||x>22000)){estado.textContent='Calibración inconsistente; revisa posiciones y repite las capturas.';return;}
 try{estado.textContent='Guardando calibración…';const r=await fetch('/calibracion-imu',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({offset,escala}),signal:AbortSignal.timeout(10000)});const d=await r.json();if(!r.ok)throw Error(d.error);estado.textContent='Guardado confirmado. ESP32 reiniciando; pon el dron nivelado y quieto. Verifica las seis posiciones antes de usar el resultado.';}catch(e){estado.textContent='No se confirmó el guardado: '+e.message;}
};
})();
