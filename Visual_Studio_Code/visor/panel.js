const panel = document.createElement('section');
panel.innerHTML = `<h2>Estado del control</h2><p id="estado-control">Sin telemetría reciente.</p><p id="correccion-control"></p><p id="ultimo-desarmado" role="status">Último desarmado: sin datos.</p><p><small>Las órdenes son señales solicitadas; no miden las RPM de los motores.</small></p>`;
document.querySelector('header').after(panel);
window.addEventListener('telemetriaLQR', ({ detail: p }) => {
  const causas = [[1,'Receptor sin señal'],[2,'CH5 desactivado'],[4,'IMU sin datos válidos'],[8,'Inclinación excedida'],[16,'Tiempo de ciclo fuera de rango'],[32,'Comunicación Wi-Fi perdida'],[64,'Parada de emergencia'],[128,'Actualización activa'],[256,'Control no disponible'],[512,'Error del controlador'],[1024,'Causa no identificada']];
  if (p) document.getElementById('ultimo-desarmado').textContent = p.causas_desarmado == null ? 'Último desarmado: sin datos.' : p.causas_desarmado === 0 ? 'Último desarmado: ninguno registrado desde el arranque.' : 'Último desarmado: ' + causas.filter(([bit]) => p.causas_desarmado & bit).map(([,nombre]) => nombre).join(' · ');
  document.getElementById('estado-control').textContent = p ? `${p.modo} · ${p.habilitado ? 'Armado' : 'Desarmado'} · Receptor ${p.receptor_ok ? 'con señal' : 'sin señal'}` : 'Sin telemetría reciente.';
  document.getElementById('correccion-control').textContent = p && p.correccion_pwm_us ? `Correcciones roll / pitch / yaw: ${p.correccion_pwm_us.map(v => v.toFixed(1)).join(' / ')} µs · Escala aplicada: ${(p.escala * 100).toFixed(0)} %` : 'Correcciones no disponibles.';
});

// Registro de observación: no envía comandos al ESP32.
const registro = document.createElement('section');
registro.innerHTML = `<h2>Registro guiado de telemetría</h2>
<p>Retira las hélices y desconecta la batería de los motores. Alimenta el ESP32, el MPU y el receptor; enciende el transmisor con CH5 abajo y CH3 al mínimo.</p>
<button type="button" id="registro-iniciar">Registrar telemetría</button>
<button type="button" id="registro-detener" disabled>Detener y descargar</button>
<p id="registro-mensaje" role="status" aria-live="polite">Listo para registrar. La prueba dura 40 segundos.</p>`;
panel.after(registro);
const inicioRegistro = document.getElementById('registro-iniciar');
const finRegistro = document.getElementById('registro-detener');
const mensajeRegistro = document.getElementById('registro-mensaje');
const pasosRegistro = [
  [0, 8, 'Deja el dron nivelado y quieto.'],
  [8, 16, 'Inclina suavemente el lado derecho hacia abajo y vuelve a nivel.'],
  [16, 24, 'Inclina suavemente el lado izquierdo hacia abajo y vuelve a nivel.'],
  [24, 32, 'Inclina suavemente el frente hacia abajo y vuelve a nivel.'],
  [32, 40, 'Inclina suavemente la parte trasera hacia abajo y vuelve a nivel.']
];
let ultimoRegistro = null, sesionRegistro = null;
function seguroRegistro(p) {
  return p && Date.now() - p.ts < 1500 && p.receptor_ok === true &&
    p.habilitado === false && p.mando_habilitado === false &&
    Array.isArray(p.ch) && p.ch[4] >= 900 && p.ch[4] <= 1500 &&
    p.ch[2] >= 900 && p.ch[2] <= 1050 && Array.isArray(p.ang) &&
    p.ang.length === 3 && p.ang.every(Number.isFinite);
}
function finalizarRegistro(razon) {
  if (!sesionRegistro) return;
  const sesion = sesionRegistro;
  sesionRegistro = null;
  clearInterval(sesion.temporizador);
  inicioRegistro.disabled = false;
  finRegistro.disabled = true;
  if (sesion.muestras.length) {
    const contenido = JSON.stringify({ version: 1, fecha: new Date().toISOString(), motivo_fin: razon,
      advertencia: 'Ensayo desarmado; PWM solicitado no mide RPM. Tiempos de recepción en la laptop.',
      muestras: sesion.muestras }, null, 2);
    const url = URL.createObjectURL(new Blob([contenido], {type: 'application/json'}));
    const enlace = document.createElement('a');
    enlace.href = url;
    enlace.download = 'telemetria-uav-' + new Date().toISOString().replace(/[:.]/g, '-') + '.json';
    enlace.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    mensajeRegistro.textContent = razon + ' Descargadas ' + sesion.muestras.length + ' muestras.';
  } else mensajeRegistro.textContent = razon + ' No se recibieron muestras.';
}
function actualizarRegistro() {
  if (!sesionRegistro) return;
  if (!seguroRegistro(ultimoRegistro)) return finalizarRegistro('Registro interrumpido: señal, IMU o posición segura del mando no disponible.');
  const segundos = (Date.now() - sesionRegistro.inicio) / 1000;
  if (segundos >= 40) return finalizarRegistro('Registro completado.');
  const paso = pasosRegistro.find(([desde, hasta]) => segundos >= desde && segundos < hasta);
  mensajeRegistro.textContent = `${Math.floor(segundos)} / 40 s · ${paso[2]}`;
}
inicioRegistro.addEventListener('click', () => {
  if (!seguroRegistro(ultimoRegistro)) {
    mensajeRegistro.textContent = 'No se inició: conecta el receptor y la IMU, baja CH5 y CH3, y espera telemetría válida.';
    return;
  }
  sesionRegistro = { inicio: Date.now(), muestras: [], ultimoTs: null, temporizador: null };
  inicioRegistro.disabled = true;
  finRegistro.disabled = false;
  sesionRegistro.temporizador = setInterval(actualizarRegistro, 250);
  actualizarRegistro();
});
finRegistro.addEventListener('click', () => finalizarRegistro('Registro detenido.'));
window.addEventListener('telemetriaLQR', ({detail: p}) => {
  ultimoRegistro = p;
  if (!sesionRegistro) return;
  if (!seguroRegistro(p)) return finalizarRegistro('Registro interrumpido: señal, IMU o posición segura del mando no disponible.');
  if (p.ts !== sesionRegistro.ultimoTs) {
    sesionRegistro.ultimoTs = p.ts;
    sesionRegistro.muestras.push({ tiempo_relativo_s: (Date.now() - sesionRegistro.inicio) / 1000,
      etapa: pasosRegistro.find(([d, h]) => (Date.now() - sesionRegistro.inicio) / 1000 >= d && (Date.now() - sesionRegistro.inicio) / 1000 < h)?.[2] || 'Final',
      telemetria: p });
  }
});

// Diagnóstico pasivo: guarda el estado recibido, tanto armado como desarmado.
const diagnostico = document.createElement('section');
diagnostico.innerHTML = `<h2>Diagnóstico de oscilación</h2>
<p>Registra ángulos, giroscopio, canales, órdenes PWM, correcciones y estado recibido. Las órdenes no miden RPM ni empuje. Para comprobar correcciones en banco, retira las hélices.</p>
<button type="button" id="diag-iniciar">Registrar diagnóstico de oscilación</button>
<button type="button" id="diag-terminar" disabled>Detener y descargar diagnóstico</button>
<p id="diag-estado" role="status" aria-live="polite">Listo para registrar; duración máxima: 5 minutos.</p>`;
registro.after(diagnostico);
const capturaRapidaUI = document.createElement('section');
capturaRapidaUI.innerHTML = `<h2>Registro rápido del ESP32</h2>
<p>Guarda directamente en la laptop las muestras rápidas, sin depender de la velocidad de la página. Las órdenes PWM no miden RPM ni empuje.</p>
<button type="button" id="rapido-iniciar">Iniciar registro rápido</button>
<button type="button" id="rapido-detener" disabled>Detener registro rápido</button>
<a id="rapido-descargar" href="/rapido/descargar" download="registro-rapido.jsonl" hidden>Descargar registro rápido</a>
<p id="rapido-estado" role="status" aria-live="polite">Comprobando conexión…</p>`;
diagnostico.after(capturaRapidaUI);
const rapidoIniciarUI = document.getElementById('rapido-iniciar');
const rapidoDetenerUI = document.getElementById('rapido-detener');
const rapidoDescargarUI = document.getElementById('rapido-descargar');
const rapidoEstadoUI = document.getElementById('rapido-estado');
let rapidoOcupado = false;
async function consultarRapido() {
  try {
    const respuesta = await fetch('/rapido/estado', {cache:'no-store'});
    if (!respuesta.ok) throw Error('Servidor no disponible');
    const s = await respuesta.json();
    rapidoIniciarUI.disabled = rapidoOcupado || s.activa || !s.disponible || !s.senal_reciente;
    rapidoDetenerUI.disabled = rapidoOcupado || !s.activa;
    rapidoDescargarUI.hidden = s.activa || !s.muestras;
    rapidoEstadoUI.textContent = !s.disponible ? 'Puerto rápido no disponible (UDP 4215).' :
      s.activa ? `Grabando: ${s.muestras} muestras; ${s.huecos} secuencias faltantes observadas. ${s.senal_reciente ? '' : 'Sin datos recientes.'}` :
      s.muestras ? `Registro detenido: ${s.muestras} muestras; ${s.huecos} secuencias faltantes observadas. Descárgalo antes de iniciar otro.` :
      s.senal_reciente ? 'Listo para registrar.' : 'Sin datos rápidos; comprueba el firmware y la conexión Wi-Fi.';
  } catch { rapidoIniciarUI.disabled = true; rapidoDetenerUI.disabled = true; rapidoEstadoUI.textContent = 'Servidor del visor no disponible.'; }
}
async function accionRapida(accion) {
  if (rapidoOcupado) return;
  rapidoOcupado = true;
  try {
    const r = await fetch('/rapido/' + accion, {method:'POST'});
    const datos = await r.json();
    if (!r.ok) throw Error(datos.error || 'No se pudo completar');
    if (accion === 'detener') rapidoDescargarUI.hidden = false;
  } catch (error) { rapidoEstadoUI.textContent = error.message; }
  finally { rapidoOcupado = false; await consultarRapido(); }
}
rapidoIniciarUI.addEventListener('click', () => accionRapida('iniciar'));
rapidoDetenerUI.addEventListener('click', () => accionRapida('detener'));
consultarRapido();
setInterval(consultarRapido, 1000);
const diagIniciar = document.getElementById('diag-iniciar');
const diagTerminar = document.getElementById('diag-terminar');
const diagEstado = document.getElementById('diag-estado');
let diagSesion = null, diagUltimo = null;
function diagTerminarYGuardar(motivo) {
  if (!diagSesion) return;
  const sesion = diagSesion;
  diagSesion = null;
  clearInterval(sesion.reloj);
  diagIniciar.disabled = false;
  diagTerminar.disabled = true;
  const salida = { version: 1, inicio_utc: sesion.inicioUtc, fin_utc: new Date().toISOString(), motivo_fin: motivo,
    limitaciones: 'Datos recibidos por Wi-Fi y muestreados en el navegador; no son RPM, empuje ni PWM medido. Pueden faltar paquetes.',
    muestras: sesion.muestras, eventos: sesion.eventos };
  const url = URL.createObjectURL(new Blob([JSON.stringify(salida, null, 2)], { type: 'application/json' }));
  const a = document.createElement('a');
  a.href = url;
  a.download = 'diagnostico-oscilacion-' + new Date().toISOString().replace(/[:.]/g, '-') + '.json';
  a.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
  diagEstado.textContent = `${motivo} Archivo descargado con ${sesion.muestras.length} muestras y ${sesion.eventos.length} avisos.`;
}
diagIniciar.addEventListener('click', () => {
  if (!diagUltimo || Date.now() - diagUltimo.ts >= 1500) {
    diagEstado.textContent = 'Conecta la telemetría antes de iniciar el diagnóstico.';
    return;
  }
  diagSesion = {inicio: Date.now(), inicioUtc: new Date().toISOString(), muestras: [], eventos: [], ultimoTs: null, sinDatos: false, reloj: null};
  diagIniciar.disabled = true;
  diagTerminar.disabled = false;
  diagSesion.reloj = setInterval(() => {
    if (!diagSesion) return;
    const edad = Date.now() - diagSesion.inicio;
    const perdido = !diagUltimo || Date.now() - diagUltimo.ts >= 1500;
    if (perdido !== diagSesion.sinDatos) {
      diagSesion.eventos.push({ tiempo_relativo_s: edad / 1000, evento: perdido ? 'Telemetria perdida' : 'Telemetria recuperada' });
      diagSesion.sinDatos = perdido;
    }
    if (edad >= 300000 || diagSesion.muestras.length >= 4000) return diagTerminarYGuardar('Límite de registro alcanzado.');
    diagEstado.textContent = `Grabando ${Math.floor(edad / 1000)} s · ${diagSesion.muestras.length} muestras · ${perdido ? 'sin telemetría reciente' : (diagUltimo.habilitado ? 'armado' : 'desarmado')}`;
  }, 250);
});
diagTerminar.addEventListener('click', () => diagTerminarYGuardar('Registro detenido.'));
window.addEventListener('telemetriaLQR', ({detail: p}) => {
  diagUltimo = p;
  if (!diagSesion || !p || p.ts === diagSesion.ultimoTs) return;
  diagSesion.ultimoTs = p.ts;
  diagSesion.muestras.push({ tiempo_relativo_s: (Date.now() - diagSesion.inicio) / 1000, telemetria: p });
});
