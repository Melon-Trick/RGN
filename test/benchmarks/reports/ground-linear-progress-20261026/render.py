from pathlib import Path
import json,sys
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
base=Path(__file__).resolve().parent
d=json.loads((base/'visual-input.json').read_text())
fig,axes=plt.subplots(1,2,figsize=(10,4),layout='constrained')
labels=['Avant','Actuel']; colors=['#00866d','#8795a6','#cc761e']; bottoms=[0,0]
for key,title,color in zip(['arrived','refused','limits'],['Arrivees','Refus retenus','Limite atteinte'],colors):
 values=[d[k][key] for k in ['before','after']]
 axes[0].bar(labels,values,bottom=bottoms,color=color,label=title)
 for i,v in enumerate(values):
  if v:axes[0].text(i,bottoms[i]+v/2,str(v),ha='center',va='center',color='white',weight='bold')
 bottoms=[a+b for a,b in zip(bottoms,values)]
axes[0].set_ylim(0,64);axes[0].set_ylabel('Essais');axes[0].set_title('64 parcours / OS');axes[0].legend(loc='lower center',bbox_to_anchor=(.5,-.35),ncol=3,fontsize=8)
values=[d[k]['steps'] for k in ['before','after']]
axes[1].barh(labels,values,color=['#cc761e','#00866d']);axes[1].set_xlim(0,17500);axes[1].set_xlabel('Pas / limite de fixture inchangee');axes[1].set_title('Corridor natif capture')
for i,v in enumerate(values):axes[1].text(v+200,i,str(v)+(' : non arrive' if i==0 else ' : arrive'),va='center',fontsize=9)
axes[1].set_xlim(0,22000)
for ax in axes:ax.spines[['top','right']].set_visible(False)
fig.suptitle('Progression Ground : jonction et replanification',weight='bold')
fig.savefig(base/'progress.png',dpi=160,bbox_inches='tight')
