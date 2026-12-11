const panel = document.createElement('section');
panel.innerHTML = `<h2>Estado del control</h2><p id="estado-control">Sin telemetría reciente.</p><p id="correccion-control"></p><p id="ultimo-desarmado" role="status">Último desarmado: sin datos.</p><p><small>Las órdenes son señales solicitadas; no miden las RPM de los motores.</small></p>`;
document.querySelector('header').after(panel);
window.addEventListener('telemetriaLQR', ({ detail: p }) => {
  const causas = [[1,'Receptor sin señal'],[2,'CH5 desactivado'],[4,'IMU sin datos válidos'],[8,'Inclinación excedida'],[16,'Tiempo de ciclo fuera de rango'],[32,'Comunicación Wi-Fi perdida'],[64,'Parada de emergencia'],[128,'Actualización activa'],[256,'Control no disponible'],[512,'Error del controlador'],[1024,'Causa no identificada']];
  if (p) document.getElementById('ultimo-desarmado').textContent = p.causas_desarmado == null ? 'Último desarmado: sin datos.' : p.causas_desarmado === 0 ? 'Último desarmado: ninguno registrado desde el arranque.' : 'Último desarmado: ' + causas.filter(([bit]) => p.causas_desarmado & bit).map(([,nombre]) => nombre).join(' · ');
  document.getElementById('estado-control').textContent = p ? `${p.modo} · ${p.habilitado ? 'Armado' : 'Desarmado'} · Receptor ${p.receptor_ok ? 'con señal' : 'sin señal'}` : 'Sin telemetría reciente.';
  document.getElementById('correccion-control').textContent = p && p.correccion_pwm_us ? `Correcciones roll / pitch / yaw: ${p.correccion_pwm_us.map(v => v.toFixed(1)).join(' / ')} µs · Escala aplicada: ${(p.escala * 100).toFixed(0)} %` : 'Correcciones no disponibles.';
});
