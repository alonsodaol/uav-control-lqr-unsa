const test = require('node:test');
const assert = require('node:assert/strict');
const { crearParada } = require('./parada.cjs');

test('Envía un identificador y rechaza confirmaciones ajenas o salidas activas', t => {
  const mensajes = [];
  const parada = crearParada((buf, ip, cb) => { mensajes.push({ texto: buf.toString(), ip }); cb(null); });
  t.after(() => parada.cerrar());
  const solicitud = parada.solicitar('192.0.2.10');
  assert.match(mensajes[0].texto, /^UAV_STOP_V1:[0-9a-f]{16}$/);
  assert.equal(Buffer.byteLength(mensajes[0].texto), 28);
  const datos = { parada_id: solicitud.id, emergencia: true, habilitado: false, pwm: [1000,1000,1000,1000] };
  parada.recibir(datos, '192.0.2.11');
  assert.equal(parada.estado().estado, 'enviando');
  parada.recibir({...datos, parada_id: 'anterior'}, '192.0.2.10');
  assert.equal(parada.estado().estado, 'enviando');
  parada.recibir({...datos, pwm:[1000,1000,1100,1000]}, '192.0.2.10');
  assert.equal(parada.estado().estado, 'enviando');
  parada.recibir({...datos, habilitado:true}, '192.0.2.10');
  assert.equal(parada.estado().estado, 'enviando');
  parada.recibir(datos, '192.0.2.10');
  assert.equal(parada.estado().estado, 'confirmada');
});

test('Una nueva petición invalida la confirmación anterior', t => {
  const parada = crearParada((buf, ip, cb) => cb(null));
  t.after(() => parada.cerrar());
  const anterior = parada.solicitar('192.0.2.10');
  const nueva = parada.solicitar('192.0.2.10');
  assert.notEqual(anterior.id, nueva.id);
  parada.recibir({parada_id:anterior.id,emergencia:true,habilitado:false,pwm:[1000,1000,1000,1000]}, '192.0.2.10');
  assert.equal(parada.estado().estado, 'enviando');
});

test('Sin dirección conocida, informa del bloqueo y no envía', () => {
  const parada = crearParada(() => assert.fail('No debe enviar'));
  assert.throws(() => parada.solicitar(null), /dirección/);
  assert.equal(parada.estado().estado,'sin_solicitud');
});

test('Reintenta durante cinco segundos y distingue falta de confirmación', async t => {
  let envios = 0;
  const parada = crearParada((buf, ip, cb) => { envios++; cb(null); });
  t.after(() => parada.cerrar());
  parada.solicitar('192.0.2.10');
  await new Promise(resolve => setTimeout(resolve, 5300));
  assert(envios > 1);
  assert.equal(parada.estado().estado, 'sin_confirmacion');
  assert.equal(parada.estado().confirmada, null);
});
