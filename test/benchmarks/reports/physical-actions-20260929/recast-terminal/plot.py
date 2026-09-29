from pathlib import Path
import csv,math
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
root=Path(__file__).parent;fig,axes=plt.subplots(2,1,figsize=(10,6),sharex=True)
for name,label,color in [('before','Avant','#b44e42'),('zero-pair1','Arrêt terminal certifié','#1a7792')]:
 rows=[r for r in csv.DictReader((root/(name+'.csv')).open()) if int(r['tick'])>=1740]
 t=[(int(r['tick'])+1)/60 for r in rows]
 norm=lambda r,keys:math.sqrt(sum(float(r[k])**2 for k in keys))
 axes[0].plot(t,[norm(r,['vx','vy','vz']) for r in rows],label=label,color=color)
 axes[1].plot(t,[math.sqrt(sum((float(r[k])-float(rows[-1][q]))**2 for k,q in [('x','tx'),('y','ty'),('z','tz')])) for r in rows],color=color)
axes[0].set_ylabel('Vitesse (m/s)');axes[0].legend();axes[0].set_ylim(bottom=0)
axes[1].set_ylabel('Distance au but (m)');axes[1].set_xlabel('Temps simulé (s)');axes[1].axhline(.25,color='#777777',linestyle='--',label='Tolérance : 0,25 m');axes[1].legend()
for ax in axes:ax.grid(alpha=.2);ax.set_xlim(29,30)
fig.suptitle('Recast · paire 1, sens direct · limites et durée inchangées')
fig.text(.5,.01,'À 30 s : avant v = 0,243 m/s ; après v = a = 0 dès 29,967 s, dernier jerk = 28,76 ≤ 64 m/s³.\nDiagnostic natif isolé ; 22 arrivées historiques restaurées, 6 refus et 4 incomplets conservés.',ha='center',fontsize=9)
fig.tight_layout(rect=[0,.065,1,.97]);fig.savefig(root/'final-arrival.png',dpi=150)
