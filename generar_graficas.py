import numpy as np
from scipy.linalg import solve_discrete_are
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from pathlib import Path
D=Path(r'C:\ALONSO\dron control avanzado\SIMULACION_UAV\LQR_INTERACTIVO');dt=.05;A=np.array([[1.,dt],[0.,1.]]);B=np.array([[dt**2/2],[dt]]);I=.0221
K=lambda B,Q,R:np.linalg.solve(R+B.T@solve_discrete_are(A,B,Q,R)@B,B.T@solve_discrete_are(A,B,Q,R)@A)
kz=K(B,np.diag([4.,2.]),np.array([[1.]])); kr=K(B/I,np.diag([1.,.2]),np.array([[4.]]))
t=np.arange(0,22+dt/2,dt); z=np.zeros(2); roll=np.zeros(2);pitch=np.zeros(2); rows=[]
for tt in t:
 w=.015 if 5<=tt<9 else 0; h=.025 if 13<=tt<17 else 0
 az=float(np.clip((-kz@np.array([z[0]-1,z[1]]))[0],-4,4));ur=float(np.clip((-kr@roll)[0],-.12,.12));up=float(np.clip((-kr@pitch)[0],-.12,.12));rows.append([tt,z[0],roll[0],pitch[0],w,h,az,ur,up]); z=A@z+B[:,0]*az;roll=A@roll+B[:,0]*(ur+w+h)/I;pitch=A@pitch+B[:,0]*(up+.35*w)/I
v=np.array(rows);np.savetxt(D/'respuesta_lqr.csv',v,delimiter=',',header='tiempo_s,altura_m,roll_rad,pitch_rad,viento_Nm,manguera_Nm,aceleracion_m_s2,torque_roll_Nm,torque_pitch_Nm',comments='')
fig,ax=plt.subplots(3,1,figsize=(10,8),sharex=True,layout='constrained');ax[0].plot(t,v[:,1],label='Altura');ax[0].axhline(1,ls='--',color='black',label='Referencia 1 m');ax[0].set_ylabel('Altura (m)');ax[1].plot(t,np.degrees(v[:,2]),label='Roll');ax[1].plot(t,np.degrees(v[:,3]),label='Pitch');ax[1].set_ylabel('Ángulo (°)');ax[2].step(t,v[:,4],where='post',label='Viento hipotético');ax[2].step(t,v[:,5],where='post',label='Manguera hipotética');ax[2].set_ylabel('Torque (N·m)');ax[2].set_xlabel('Tiempo simulado (s)')
for a in ax:a.grid(True,alpha=.3);a.legend(loc='best')
fig.suptitle('Respuesta simulada LQR discreto — parámetros parcialmente supuestos');fig.savefig(D/'graficas_respuesta_lqr.png',dpi=150);print('ganancias',kz,kr,'final',v[-1,:4])
