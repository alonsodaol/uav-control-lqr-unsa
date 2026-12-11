(function(root) {
  function estimar(piezas) {
    if (!Array.isArray(piezas) || !piezas.length) throw Error('Añade componentes medidos.');
    for (const p of piezas) {
      if (!['m','x','y','z','lx','ly','lz'].every(k => Number.isFinite(p[k])) || p.m <= 0 ||
          [p.lx,p.ly,p.lz].some(v => v < 0)) throw Error('Completa masas positivas, posiciones y dimensiones no negativas.');
    }
    const masa = piezas.reduce((s,p) => s+p.m,0);
    const centro = ['x','y','z'].map(k => piezas.reduce((s,p) => s+p.m*p[k],0)/masa);
    const tensor = Array.from({length:3},()=>[0,0,0]);
    for (const p of piezas) {
      const r = [p.x,p.y,p.z].map((v,i)=>v-centro[i]);
      const l = [p.lx,p.ly,p.lz];
      for (let i=0;i<3;i++) for(let j=0;j<3;j++) {
        tensor[i][j] += i===j ? p.m*(r.reduce((s,v,k)=>s+(k===i?0:v*v),0)+l.reduce((s,v,k)=>s+(k===i?0:v*v),0)/12) : -p.m*r[i]*r[j];
      }
    }
    return {masa, centro, tensor, inercia:tensor.map((r,i)=>r[i]), procedencia:'Estimación: bloques uniformes alineados con los ejes; no validada experimentalmente'};
  }
  if (typeof module !== 'undefined') module.exports = {estimar};
  else root.estimarInercias = estimar;
})(globalThis);
