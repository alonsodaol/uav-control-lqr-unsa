const dgram = require('node:dgram');
const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const configuracion = require('./configuracion.cjs');
const { crearParada } = require('./parada.cjs');
let ultimo = null;
let direccionPlaca = null;
const udp = dgram.createSocket('udp4');
const parada = crearParada((buffer, direccion, callback) => udp.send(buffer, 4214, direccion, callback));
udp.on('error', error => { console.error('UDP 4213:', error.message); process.exit(1); });
udp.on('message', (buffer, remoto) => {
  if (buffer.length > 1200) return;
  try {
    const p = JSON.parse(buffer);
    const vector = (v, n) => Array.isArray(v) && v.length === n && v.every(Number.isFinite);
    if (p.tipo !== 'uav_lqr' || typeof p.habilitado !== 'boolean' ||
        !vector(p.ch, 6) || !p.ch.every(v => Number.isInteger(v) && (v === 0 || v >= 900 && v <= 2100)) ||
        !vector(p.pwm, 4) || !p.pwm.every(v => Number.isInteger(v) && v >= 1000 && v <= 2000) ||
        !Number.isFinite(p.esc) || p.esc < 1000 || p.esc > 2000) return;
    direccionPlaca = remoto.address;
    parada.recibir(p, remoto.address);
    ultimo = { ip: remoto.address, mando_habilitado: p.mando_habilitado === true, ch: p.ch, pwm: p.pwm, esc: p.esc, habilitado: p.habilitado,
      acc_raw: vector(p.acc_raw, 3) ? p.acc_raw : null, gyro_raw: vector(p.gyro_raw, 3) ? p.gyro_raw : null,
      causas_desarmado: Number.isInteger(p.causas_desarmado) ? p.causas_desarmado : null,
      emergencia: p.emergencia === true, receptor_ok: p.receptor_ok === true,
      imu: typeof p.imu === 'string' ? p.imu.slice(0, 100) : 'Sin IMU',
      ang: vector(p.ang, 3) ? p.ang : null, tau: vector(p.tau, 3) ? p.tau : null,
      controlador: ['diego_pwm', 'lqr_fisico'].includes(p.controlador) ? p.controlador : null,
      correccion_pwm_us: vector(p.correccion_pwm_us, 3) ? p.correccion_pwm_us : null,
      diego_sombra_us: vector(p.diego_sombra_us, 3) ? p.diego_sombra_us : null,
      sombra_saturada: p.sombra_saturada === true,
      modo: typeof p.modo === 'string' ? p.modo.slice(0, 80) : 'Desconocido',
      escala: Number.isFinite(p.escala) ? p.escala : 0, ts: Date.now() };
  } catch {}
});
udp.bind(4213);
// La captura rápida se realiza en el servidor, independientemente del navegador.
const rapido = dgram.createSocket('udp4');
let rapidoDisponible = false, ultimoRapido = 0, capturaRapida = null;
rapido.on('error', error => { rapidoDisponible = false; console.error('UDP 4215:', error.message); });
rapido.on('listening', () => { rapidoDisponible = true; console.log('Diagnóstico rápido: UDP 4215'); });
rapido.on('message', (buffer, remoto) => {
  if (buffer.length > 1200 || !direccionPlaca || remoto.address !== direccionPlaca) return;
  try {
    const p = JSON.parse(buffer.toString('utf8'));
    if (!Number.isInteger(p.seq) || !Number.isFinite(p.t_us) || !Number.isFinite(p.dt) || !Array.isArray(p.x) || p.x.length !== 6 || !p.x.every(Number.isFinite) || !Array.isArray(p.pwm) || p.pwm.length !== 4 || !p.pwm.every(Number.isFinite)) return;
    ultimoRapido = Date.now();
    const c = capturaRapida;
    if (!c || !c.activa) return;
    if (c.ultimaSecuencia !== null && p.t_us > c.ultimoTiempo && p.seq > c.ultimaSecuencia + 1) c.huecos += p.seq - c.ultimaSecuencia - 1;
    if (c.ultimoTiempo !== null && p.t_us < c.ultimoTiempo) c.reinicios++;
    c.ultimaSecuencia = p.seq;
    c.ultimoTiempo = p.t_us;
    c.muestras.push({recibido_utc: new Date().toISOString(), origen: remoto.address, muestra: p});
    if (c.muestras.length >= 18000) { c.activa = false; c.motivo = 'Límite de muestras'; }
  } catch {}
});
rapido.bind(4215, '0.0.0.0');
function estadoRapido() {
  if (capturaRapida?.activa && Date.now() - capturaRapida.inicio >= 300000) { capturaRapida.activa = false; capturaRapida.motivo = 'Límite de cinco minutos'; }
  return {disponible: rapidoDisponible, senal_reciente: Date.now() - ultimoRapido < 1500,
    activa: capturaRapida?.activa || false, muestras: capturaRapida?.muestras.length || 0,
    huecos: capturaRapida?.huecos || 0, reinicios: capturaRapida?.reinicios || 0, motivo: capturaRapida?.motivo || null};
}
// Latido desde el mismo socket/IP que las ordenes; sin telemetria reciente no
// se presume que la ruta de vuelta funcione. No depende de tener una pestaÃ±a abierta.
const latido = Buffer.from('UAV_HB_V1');
setInterval(() => {
  if (direccionPlaca && ultimo && Date.now() - ultimo.ts < 1000)
    udp.send(latido, 4214, direccionPlaca, error => {
      if (error) console.error('Latido no enviado:', error.message);
    });
}, 250);
function json(res, status, data) {
  res.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8' });
  res.end(JSON.stringify(data));
}
http.createServer(async (req, res) => {
  res.setHeader('Cache-Control', 'no-store');
  res.setHeader('X-Content-Type-Options', 'nosniff');
  if (!['127.0.0.1:8083', 'localhost:8083'].includes(req.headers.host)) return json(res, 403, { error: 'Host invÃ¡lido' });
  if (req.method === 'GET' && req.url === '/estado') return json(res, 200, ultimo && Date.now() - ultimo.ts < 1500 ? ultimo : null);
  if (req.url === '/rapido/estado' && req.method === 'GET') return json(res, 200, estadoRapido());
  if (req.url === '/rapido/iniciar' || req.url === '/rapido/detener') {
    if (req.method !== 'POST') return json(res, 405, {error: 'Método inválido'});
    if (!['http://127.0.0.1:8083','http://localhost:8083'].includes(req.headers.origin)) return json(res, 403, {error: 'Usa el visor local'});
    if (req.url === '/rapido/iniciar') {
      if (capturaRapida?.activa) return json(res, 409, {error: 'Ya hay una captura activa'});
      if (capturaRapida && capturaRapida.muestras.length && !capturaRapida.descargada) return json(res, 409, {error: 'Descarga primero el registro anterior'});
      if (!rapidoDisponible || Date.now() - ultimoRapido >= 1500) return json(res, 409, {error: 'Sin paquetes rápidos recientes; comprueba firmware, red y puerto 4215'});
      capturaRapida = {activa:true, inicio:Date.now(), muestras:[], huecos:0, reinicios:0, ultimaSecuencia:null, ultimoTiempo:null, motivo:null, descargada:false};
    } else {
      if (!capturaRapida) return json(res, 409, {error: 'No hay registro'});
      capturaRapida.activa = false; capturaRapida.motivo = 'Detenido por el usuario';
    }
    return json(res, 200, estadoRapido());
  }
  if (req.url === '/rapido/descargar' && req.method === 'GET') {
    if (!capturaRapida || capturaRapida.activa) return json(res, 409, {error:'Detén primero el registro'});
    capturaRapida.descargada = true;
    res.writeHead(200, {'Content-Type':'application/x-ndjson; charset=utf-8','Content-Disposition':'attachment; filename="registro-rapido.jsonl"'});
    for (const muestra of capturaRapida.muestras) res.write(JSON.stringify(muestra) + '\n');
    return res.end();
  }
  if (req.url === '/parada' || req.url === '/liberar-parada') {
    if (req.method === 'GET') return json(res, 200, { ...parada.estado(), placaConocida: !!direccionPlaca });
    if (req.method !== 'POST') return json(res, 405, { error: 'MÃ©todo invÃ¡lido' });
    if (!['http://127.0.0.1:8083', 'http://localhost:8083'].includes(req.headers.origin)) {
      return json(res, 403, { error: 'Utiliza el botÃ³n del panel local' });
    }
    try {
      if (req.url === '/liberar-parada') {
        if (!ultimo || Date.now()-ultimo.ts > 1000 || !ultimo.receptor_ok || ultimo.ch[2] > 1050 || ultimo.ch[4] > 1500 || ultimo.habilitado || !ultimo.emergencia) throw Error('Requiere receptor activo, CH3 al mínimo y CH5 abajo.');
        return json(res, 202, parada.liberar(direccionPlaca));
      }
      return json(res, 202, parada.solicitar(direccionPlaca));
    }
    catch (error) { return json(res, 409, { error: error.message }); }
  }
  if (req.url === '/calibracion-imu') {
    if (req.method !== 'POST') return json(res,405,{error:'MÃ©todo invÃ¡lido'});
    if (!['http://127.0.0.1:8083','http://localhost:8083'].includes(req.headers.origin) || req.headers['content-type'] !== 'application/json') return json(res,403,{error:'Utiliza el panel local'});
    try {
      let body='';for await (const chunk of req) {body+=chunk;if(body.length>1000)return json(res,413,{error:'Solicitud demasiado grande'});}
      const p=JSON.parse(body),valid=(v,min,max)=>Array.isArray(v)&&v.length===3&&v.every(x=>typeof x==='number'&&Number.isFinite(x)&&x>=min&&x<=max);
      if(!valid(p.offset,-8000,8000)||!valid(p.escala,10000,22000)) throw Error('Coeficientes fuera de rango');
      if(!ultimo || Date.now()-ultimo.ts>1000 || !ultimo.receptor_ok || ultimo.habilitado || ultimo.mando_habilitado || ultimo.ch[4]<900 || ultimo.ch[4]>1500 || ultimo.ch[2]<900 || ultimo.ch[2]>1050 || !ultimo.acc_raw) throw Error('Conecta receptor, baja CH5 y gas; requiere telemetrÃ­a reciente');
      const clave=fs.readFileSync(path.join(__dirname,'../firmware/ota-clave.txt'),'utf8').trim();
      const resultado=await new Promise((resolve,reject)=>{
        const q=http.request({hostname:ultimo.ip,port:8080,path:'/calibracion',method:'POST',timeout:8000,headers:{'X-UAV-Key':clave,'Content-Type':'application/json'}},r=>{let datos='';r.on('data',b=>datos+=b);r.on('end',()=>r.statusCode===200?resolve(datos):reject(Error('ESP32 rechazÃ³ la calibraciÃ³n: '+datos)));});
        q.on('timeout',()=>q.destroy(Error('Tiempo de espera agotado')));q.on('error',reject);q.end(JSON.stringify(p));
      });
      return json(res,200,{mensaje:resultado});
    } catch(error) {return json(res,400,{error:error.message});}
  }
  if (req.url === '/configuracion') {
    try {
      if (req.method === 'GET') {
        const parametros = configuracion.leer();
        return json(res, 200, { parametros, ...configuracion.calcular(parametros) });
      }
      if (req.method !== 'POST') return json(res, 405, { error: 'MÃ©todo invÃ¡lido' });
      if (!['http://127.0.0.1:8083', 'http://localhost:8083'].includes(req.headers.origin) ||
          req.headers['content-type'] !== 'application/json') return json(res, 403, { error: 'Guardar desde el panel local' });
      let body = '';
      for await (const chunk of req) {
        body += chunk;
        if (body.length > 12000) return json(res, 413, { error: 'ConfiguraciÃ³n demasiado grande' });
      }
      const parametros = configuracion.validar(JSON.parse(body));
      return json(res, 200, { parametros, ...configuracion.generar(parametros),
        mensaje: 'Guardado en el proyecto. Compila y carga el firmware para aplicarlo al ESP32.' });
    } catch (error) { return json(res, 400, { error: error.message }); }
  }
  const files = { '/': ['visor.html', 'text/html; charset=utf-8'], '/panel.js': ['panel.js', 'text/javascript; charset=utf-8'], '/estimador.js': ['estimador.js','text/javascript; charset=utf-8'], '/mediciones.js': ['mediciones.js','text/javascript; charset=utf-8'], '/calibracion_imu.js': ['calibracion_imu.js','text/javascript; charset=utf-8'] };
  if (req.method !== 'GET' || !files[req.url]) { res.writeHead(404); return res.end(); }
  res.setHeader('Content-Type', files[req.url][1]);
  res.end(fs.readFileSync(path.join(__dirname, files[req.url][0])));
}).listen(8083, '127.0.0.1', () => console.log('Visor LQR: http://127.0.0.1:8083'));
