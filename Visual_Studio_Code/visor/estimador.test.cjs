const {test}=require('node:test');const assert=require('node:assert/strict');const {estimar}=require('./estimador.js');
test('Bloque uniforme centrado y unidades SI',()=>{const r=estimar([{m:12,x:0,y:0,z:0,lx:1,ly:2,lz:3}]);assert.deepEqual(r.inercia,[13,10,5]);});
test('Invarianza frente a traslado y masas separadas',()=>{const piezas=[-1,1].map(x=>({m:1,x,y:0,z:0,lx:0,ly:0,lz:0}));const r=estimar(piezas);assert.deepEqual(r.inercia,[0,2,2]);assert.deepEqual(estimar(piezas.map(p=>({...p,x:p.x+10,y:20,z:30}))).tensor,r.tensor);});
test('Rechaza información incompleta',()=>{assert.throws(()=>estimar([]));assert.throws(()=>estimar([{m:1}]));});
