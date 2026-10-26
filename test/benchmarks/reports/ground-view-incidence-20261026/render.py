from pathlib import Path
import json
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import numpy as np
r=Path(__file__).resolve().parent;q=json.loads((r/'visual-input.json').read_text())
fig=plt.figure(figsize=(11,7.5),layout='constrained');grid=fig.add_gridspec(2,2,height_ratios=[1.15,1])
a=fig.add_subplot(grid[0,:]);colors=['#238b45','#f0a12d','#c94747'];labels=['Arrivees','Refus de plan streame','Refus de controleur']
left=np.zeros(2)
for i,(color,label) in enumerate(zip(colors,labels)):
 values=np.array([q['before_actions'][i],q['after_actions'][i]])
 a.barh([1,0],values,left=left,color=color,label=label,height=.45)
 for y,v,l in zip([1,0],values,left):
  if v:a.text(l+v/2,y,str(v),ha='center',va='center',color='white',fontweight='bold')
 left+=values
a.set_yticks([1,0],['Avant (Linux)','Apres (Win/Linux)']);a.set_xlim(0,43);a.set_xticks([0,10,20,30,40,43]);a.set_xlabel('Routes avec actions, par campagne');a.legend(loc='lower center',bbox_to_anchor=(.5,1.01),ncol=3,frameon=False);a.spines[['top','right']].set_visible(False)
phase=q['trajectory_phase_medians'];timing=q['trajectory_timing']
for axis,values,title in [(fig.add_subplot(grid[1,0]),[phase['reference']['ground_mean_build_ms'],phase['candidate']['ground_mean_build_ms']],'Plan Ground : temps moyen (ms)'),(fig.add_subplot(grid[1,1]),[timing['reference_median_ms'],timing['candidate_median_ms']],'Processus trajectoire : mediane (ms)')]:
 axis.bar(['Reference','Candidat'],values,color=['#71859a','#238b45']);axis.set_ylim(0,max(values)*1.22);axis.set_title(title)
 for i,v in enumerate(values):axis.text(i,v+max(values)*.035,f'{v:.3f}',ha='center')
 axis.spines[['top','right']].set_visible(False)
fig.suptitle('Ground selectionne : incidence par vue et preuve directe',fontsize=15)
fig.savefig(r/'qualification.png',dpi=150);plt.close(fig)
