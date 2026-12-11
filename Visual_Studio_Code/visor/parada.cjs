const { randomBytes } = require('node:crypto');

// Una petición conserva su identificador durante los reintentos.
// La confirmación requiere el mismo identificador y cuatro PWM mínimos.
function crearParada(enviar) {
  let solicitud = null;
  let temporizador = null;
  function detenerReintentos() {
    clearInterval(temporizador);
    temporizador = null;
  }
  function intentar() {
    if (Date.now() - solicitud.enviada >= 5000) {
      solicitud.estado = 'sin_confirmacion';
      detenerReintentos();
      return;
    }
    const actual = solicitud;
    enviar(Buffer.from((actual.liberando ? 'UAV_CLEAR_V1:' : 'UAV_STOP_V1:') + actual.id), actual.direccion, error => {
      if (error && actual === solicitud) actual.error = error.message;
    });
  }
  return {
    solicitar(direccion) {
      if (!direccion) throw Error('Todavía falta recibir la dirección de la placa por telemetría.');
      detenerReintentos();
      solicitud = { id: randomBytes(8).toString('hex'), direccion,
        estado: 'enviando', enviada: Date.now(), confirmada: null };
      intentar();
      temporizador = setInterval(intentar, 100);
      return { ...solicitud };
    },
    liberar(direccion) {
      if (!solicitud || solicitud.estado !== 'confirmada' || solicitud.direccion !== direccion)
        throw Error('Se requiere una parada confirmada en esta sesi�n.');
      detenerReintentos();
      solicitud = { ...solicitud, liberando: true, estado: 'enviando', enviada: Date.now(), confirmada: null };
      intentar(); temporizador = setInterval(intentar, 100);
      return { ...solicitud };
    },
    recibir(p, direccion) {
      if (solicitud && direccion === solicitud.direccion && p.parada_id === solicitud.id &&
          p.emergencia === !solicitud.liberando && p.habilitado === false &&
          Array.isArray(p.pwm) && p.pwm.length === 4 && p.pwm.every(v => v === 1000)) {
        solicitud.estado = 'confirmada';
        solicitud.confirmada = Date.now();
        detenerReintentos();
      }
    },
    estado() { return solicitud ? { ...solicitud } : { estado: 'sin_solicitud' }; },
    cerrar: detenerReintentos
  };
}
module.exports = { crearParada };
