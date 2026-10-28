import csv
import lzma
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
p=Path(__file__).resolve().parent
with lzma.open(p/'profile.csv.xz', 'rt', newline='') as stream:rows=list(csv.DictReader(stream))
fig,axes=plt.subplots(2,1,figsize=(10,7),sharex=True)
labels={'conserve':'Comportement conserve','cap_filtre_rejete':'Cap filtre (rejete)','preference_filtree_rejetee':'Cap et vitesse filtres (rejete)'}
base=[r for r in rows if r['variant']=='conserve'];x=[float(r['seconds']) for r in base]
axes[0].plot(x,[float(r['command_speed']) for r in base],label='Commande',color='#ea7a22')
axes[0].plot(x,[float(r['observed_speed']) for r in base],label='Observation identique',color='#24557a',linestyle=':')
axes[0].set_ylabel('Vitesse (m/s)');axes[0].legend();axes[0].set_ylim(0,3.2)
for key,label in labels.items():
 data=[r for r in rows if r['variant']==key]
 axes[1].plot([float(r['seconds']) for r in data],[float(r['distance']) for r in data],label=label)
axes[1].set_ylabel('Distance parcourue (m)');axes[1].set_xlabel('Temps simule (s)');axes[1].legend()
for axis in axes:axis.grid(alpha=.2);axis.set_xlim(0,30)
fig.suptitle('Recast : commande et observation ; variantes non livrees')
fig.text(.5,.015,'Les trois parcours restent incomplets a 1 800 pas ; plafond et controles inchanges, physique non qualifiee.',ha='center',fontsize=9)
fig.tight_layout(rect=(0,.035,1,.96));fig.savefig(p/'profile.png',dpi=150);plt.close(fig)
