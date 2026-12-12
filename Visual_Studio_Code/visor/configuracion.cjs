const fs = require('node:fs');
const path = require('node:path');
const referencias = require('../matematica/parametros_referencia.json');
const archivo = path.join(__dirname, 'parametros.json');
const cabeceras = path.join(__dirname, '../firmware/components/lqr/include');
const inicial = {
  controlador: 'fisico', masa: null, brazoX: null, brazoY: null, kappa: null,
  inercia: [...referencias.perfiles[referencias.perfilNominal].inerciaKgM2],
  qAngulo: [80, 80, 40], qVelocidad: [8, 8, 8], rTorque: [50, 50, 50],
  pendiente: [null, null, null, null], signoYaw: [0, 0, 0, 0],
  pwmMin: 1000, pwmMax: 1150, referenciaGrados: 10, corteGrados: 60,
  yawGradosSegundo: 20, medidos: false, actuar: true
};

function validar(p) {
  if (!p || typeof p !== 'object' || Array.isArray(p)) throw Error('Configuración inválida');
  // Migración de configuraciones guardadas antes de incorporar el controlador de referencia.
  if (!('controlador' in p)) p = { ...p, controlador: 'fisico' };
  if (!['fisico', 'diego'].includes(p.controlador)) throw Error('Controlador desconocido');
  for (const key of Object.keys(inicial)) if (!(key in p)) throw Error('Falta ' + key);
  for (const key of Object.keys(p)) if (!(key in inicial)) throw Error('Campo desconocido ' + key);
  const numero = (v, minimo, maximo) => typeof v === 'number' && Number.isFinite(v) && v >= minimo && v <= maximo;
  for (const key of ['masa', 'brazoX', 'brazoY', 'kappa']) {
    if (p[key] !== null && !numero(p[key], 0.000001, 100)) throw Error('Valor inválido ' + key);
  }
  for (const key of ['inercia', 'qAngulo', 'qVelocidad', 'rTorque']) {
    if (!Array.isArray(p[key]) || p[key].length !== 3 || !p[key].every(v => numero(v, 0.000001, 100000))) throw Error('Revisa ' + key);
  }
  if (!Array.isArray(p.pendiente) || p.pendiente.length !== 4 || !p.pendiente.every(v => v === null || numero(v, 0.000001, 10))) throw Error('Revisa pendiente N/us');
  if (!Array.isArray(p.signoYaw) || p.signoYaw.length !== 4 || !p.signoYaw.every(v => [-1, 0, 1].includes(v))) throw Error('Revisa signos de yaw');
  if (p.pwmMin !== 1000 || !Number.isInteger(p.pwmMax) || !numero(p.pwmMax, 1001, 2000)) throw Error('PWM mínimo 1000, máximo 1001–2000');
  if (!numero(p.referenciaGrados, 0, 15) || !numero(p.corteGrados, 20, 60) || !numero(p.yawGradosSegundo, 0, 45)) throw Error('Revisa límites angulares');
  if (typeof p.medidos !== 'boolean' || typeof p.actuar !== 'boolean') throw Error('Indicadores inválidos');
  const completo = [p.masa, p.brazoX, p.brazoY, p.kappa, ...p.pendiente].every(v => v !== null) &&
    Math.abs(p.signoYaw[0]) === 1 && p.signoYaw.every((s, i) => s === p.signoYaw[0] * (i % 2 ? -1 : 1));
  if (p.medidos && !completo) throw Error('Faltan medidas o patrón alternado de rotores');
  // La selección compila la ruta LQR. El firmware conserva el bloqueo de armado
  // hasta que lqr_actuadores_validos() confirme medidas completas y coherentes.
  return p;
}

// DARE 2x2 por eje. Ad=[1 Ts;0 1], Bd=[Ts²/(2I);Ts/I].
function disenarEje(inercia, qa, qv, r) {
  const t = 0.02, b0 = t * t / (2 * inercia), b1 = t / inercia;
  let p00 = qa, p01 = 0, p11 = qv, convergio = false;
  for (let iter = 0; iter < 100000; iter++) {
    const h0 = p00 * b0 + p01 * b1, h1 = p01 * b0 + p11 * b1;
    const s = r + b0 * h0 + b1 * h1;
    const g0 = h0, g1 = t * h0 + h1;
    const n00 = p00 - g0 * g0 / s + qa;
    const n01 = t * p00 + p01 - g0 * g1 / s;
    const n11 = t * t * p00 + 2 * t * p01 + p11 - g1 * g1 / s + qv;
    const error = Math.max(Math.abs(n00 - p00), Math.abs(n01 - p01), Math.abs(n11 - p11));
    p00 = n00; p01 = n01; p11 = n11;
    if (error < 1e-10 * Math.max(1, p00, p11)) { convergio = true; break; }
  }
  if (!convergio) throw Error('Riccati no convergió para estos parámetros');
  const h0 = p00 * b0 + p01 * b1, h1 = p01 * b0 + p11 * b1;
  const s = r + b0 * h0 + b1 * h1;
  const k = [h0 / s, (t * h0 + h1) / s];
  const tr = 2 - b0 * k[0] - b1 * k[1];
  const det = 1 - b1 * k[1] + (t * b1 - b0) * k[0];
  const discriminante = tr * tr - 4 * det;
  const radio = discriminante < 0 ? Math.sqrt(det) : Math.max(Math.abs((tr + Math.sqrt(discriminante)) / 2), Math.abs((tr - Math.sqrt(discriminante)) / 2));
  if (!k.every(Number.isFinite) || !(radio < 1)) throw Error('Modelo nominal discreto inestable');
  return { k, radio };
}

function calcular(p) {
  p = validar(p);
  const ejes = p.inercia.map((v, i) => disenarEje(v, p.qAngulo[i], p.qVelocidad[i], p.rTorque[i]));
  const K = ejes.map((e, i) => Array.from({ length: 6 }, (_, j) => j === i ? e.k[0] : j === i + 3 ? e.k[1] : 0));
  const referenciaInercia = {
    fuente: referencias.fuenteSimulacion,
    perfiles: Object.entries(referencias.perfiles).map(([nombre, perfil]) => ({
      nombre, archivo: perfil.archivo, inercia: perfil.inerciaKgM2,
      coincide: perfil.inerciaKgM2.every((valor, i) => Math.abs(valor - p.inercia[i]) < 1e-12)
    }))
  };
  return { K, radios: ejes.map(e => e.radio), periodo: 0.02, referenciaInercia };
}

function generar(p) {
  p = validar(p);
  const resultado = calcular(p);
  const f = v => Number(v || 0).toExponential(10) + 'f';
  const ganancia = '#pragma once\n// Generado desde visor/parametros.json; estado [phi theta psi p q r].\n' +
    'static const float LQR_K[3][6] = {\n' + resultado.K.map(fila => '    {' + fila.map(f).join(', ') + '}').join(',\n') + '\n};\n';
  const config = `#pragma once
// Generado por configuracion.cjs. Modificar desde el panel web.
#define CONTROL_ACTITUD_REFERENCIA ${Number(p.controlador === 'diego')}
#define LQR_ACTUAR ${Number(p.actuar)}
#define LQR_PARAMETROS_MEDIDOS ${Number(p.medidos)}
#define LQR_PERIODO_MS 20
#define LQR_PWM_MIN ${p.pwmMin}
#define LQR_PWM_MAX ${p.pwmMax}
#define LQR_ANGULO_MAX_RAD ${f(p.corteGrados * Math.PI / 180)}
#define LQR_REFERENCIA_MAX_RAD ${f(p.referenciaGrados * Math.PI / 180)}
#define LQR_YAW_RATE_MAX_RAD_S ${f(p.yawGradosSegundo * Math.PI / 180)}
#define LQR_BRAZO_X_M ${f(p.brazoX)}
#define LQR_BRAZO_Y_M ${f(p.brazoY)}
#define LQR_KAPPA_M ${f(p.kappa)}
static const int LQR_SIGNO_YAW[4] = {${p.signoYaw.join(', ')}};
static const float LQR_EMPUJE_N_POR_US[4] = {${p.pendiente.map(f).join(', ')}};
`;
  // El archivo JSON se guarda al final. La compilación se ejecuta después de guardar.
  fs.writeFileSync(path.join(cabeceras, 'lqr_ganancias.h'), ganancia);
  fs.writeFileSync(path.join(cabeceras, 'lqr_config.h'), config);
  fs.writeFileSync(archivo, JSON.stringify(p, null, 2) + '\n');
  return resultado;
}
function leer() { return validar(fs.existsSync(archivo) ? JSON.parse(fs.readFileSync(archivo, 'utf8')) : structuredClone(inicial)); }
module.exports = { leer, generar, calcular, validar, disenarEje };
if (require.main === module) console.log(JSON.stringify(generar(leer()), null, 2));
