"""Native observed height-band diagnostic; not a physics or collision certificate."""
from pathlib import Path
import json,re,sys,zipfile,shutil
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np
root=Path(__file__).resolve().parents[4]
sys.path.insert(0,str(root/'tools/visualization'))
from render_ground_surface_error import support
folder=Path(__file__).parent
with zipfile.ZipFile(folder/'evidence.zip') as z:
 leaf=json.loads(z.read('diagnosis/leaf-phase0.json'))['reference']
 def rows(name):
  result=[]
  for line in z.read('diagnosis/'+name).decode().splitlines():
   m=re.search(r'^step=(\d+) phase=0 .*? position=([^ ]+)',line)
   if m and 1380<=int(m[1])<=1399:
    p=np.array([float(n) for n in m[2].split(',')]);err=min(support(leaf,p),key=lambda x:x[0])[0]*1000
    result.append((int(m[1])+1,err))
  return np.array(result)
 before=rows('stderr.log');after=rows('stderr-after.log')
q=json.loads((folder/'qualification.json').read_text())
fig,axes=plt.subplots(1,2,figsize=(11,4.4),layout='constrained')
for a,label,color in [(before,'Avant','#c36b32'),(after,'Corrige','#087e8b')]:
 axes[0].plot(a[:,0],a[:,1],label=label,color=color,marker='.',linewidth=1.4)
axes[0].axhline(300,color='#657484',linestyle='--',label='Bande retenue : 300 mm')
axes[0].set(xlabel='Appel du controleur',ylabel='Ecart vertical au support (mm)',title='Observation encore supportee au refus',ylim=(180,310))
axes[0].legend(loc='lower right');axes[0].grid(alpha=.15)
values=[sum(x['state']==5 for x in q['windows'][key]) for key in ['before','after']]
bars=axes[1].bar(['Avant','Corrige'],values,color=['#c36b32','#087e8b']);axes[1].bar_label(bars,padding=4)
axes[1].set(ylim=(0,2.5),yticks=[0,1,2],ylabel='Parcours arrives',title='Deux cas : avant / apres edition')
axes[1].text(.5,.3,'2 actions executees et acquittees apres correction',transform=axes[1].transAxes,ha='center',fontsize=9)
fig.suptitle('Ground discret - prevision partagee, horizon 32 conserve')
out=Path('/tmp/rgn-ground-controller-figure.png');fig.savefig(out,dpi=150);plt.close(fig);shutil.copy2(out,folder/'qualification.png');out.unlink()
