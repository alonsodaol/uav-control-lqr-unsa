"""Evalúa fuera de línea la ley LQR sobre estados registrados; no acciona motores."""
import json
import math
import re
import statistics
from pathlib import Path

RAIZ = Path(__file__).resolve().parent
REPO = RAIZ.parent
cabecera = (RAIZ / 'firmware/components/lqr/include/lqr_ganancias.h').read_text(encoding='utf-8')
filas = re.findall(r'\{([^{}]+)\}', cabecera)
K = [[float(v.strip().rstrip('f')) for v in fila.split(',')] for fila in filas]
if len(K) != 3 or any(len(fila) != 6 for fila in K):
    raise ValueError('Se esperaba una matriz LQR de 3 por 6')

def torque(muestra):
    x, ref = muestra['x'], muestra['ref']
    error = [math.remainder(x[i] - ref[i], 2 * math.pi) for i in range(3)] + x[3:6]
    return [-sum(k * e for k, e in zip(fila, error)) for fila in K]

for nombre in ('registro_sin_helices.jsonl', 'registro_con_helices.jsonl'):
    archivo = REPO / 'Anexos' / nombre
    muestras = [json.loads(linea)['muestra'] for linea in archivo.read_text(encoding='utf-8').splitlines() if linea.strip()]
    validas = [m for m in muestras if m['imu'] and len(m['x']) == 6 and len(m['ref']) == 3]
    if not validas:
        print(f'{nombre}: sin muestras válidas'); continue
    ejemplo = max(validas, key=lambda m: abs(math.remainder(m['x'][1]-m['ref'][1], 2*math.pi)))
    print(f'\n{nombre}: {len(validas)} muestras IMU válidas de {len(muestras)}; '
          f'duración {(muestras[-1]["t_us"]-muestras[0]["t_us"])/1e6:.2f} s; '
          f'dt mediano {statistics.median(m["dt"] for m in validas)*1000:.2f} ms')
    print(f'CH3: {min(m["ch"][2] for m in validas)}–{max(m["ch"][2] for m in validas)} µs; '
          f'roll máximo absoluto {max(abs(m["x"][0]) for m in validas)*180/math.pi:.2f}°; '
          f'pitch máximo absoluto {max(abs(m["x"][1]) for m in validas)*180/math.pi:.2f}°')
    print('Ejemplo con mayor error absoluto de pitch:')
    print('  secuencia:', ejemplo['seq'], '| roll/pitch (°):',
          *(round(ejemplo['x'][i]*180/math.pi, 2) for i in (0, 1)))
    print('  referencia roll/pitch (°):', *(round(ejemplo['ref'][i]*180/math.pi, 2) for i in (0, 1)))
    print('  velocidad angular p/q (rad/s):', *(round(ejemplo['x'][i], 3) for i in (3, 4)))
    print('  torque LQR calculado fuera de línea (N·m nominal):', [round(t, 4) for t in torque(ejemplo)])
    print('  PWM registrados (µs):', ejemplo['pwm'])
print('\nEl torque es hipotético: no demuestra qué controlador generó los PWM registrados ni reproduce la dinámica de vuelo.')
