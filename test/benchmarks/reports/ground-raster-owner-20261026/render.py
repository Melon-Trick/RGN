from pathlib import Path
from zipfile import ZipFile
import hashlib, json
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

base=Path(__file__).resolve().parent
q=json.loads((base/'qualification.json').read_text())
with ZipFile(base/'evidence.zip') as z:
    first=json.loads(z.read('runs/bench-measure/regression.json'))['benchmarks']['ground-streaming']['timing']
    final=json.loads(z.read('runs/bench-measure-optimized/regression.json'))['benchmarks']['ground-streaming']['timing']
    for target,member in [('flame-before.svg','runs/profile/candidate/flamegraph.svg'),
                           ('flame-after.svg','runs/profile-optimized/candidate/flamegraph.svg')]:
        (base/target).write_bytes(z.read(member))
fig,ax=plt.subplots(figsize=(9,4.6),layout='constrained')
colors=['#727d88','#c75041','#3b8360']
for group,(record,title) in enumerate([(first,'Premier candidat refusé'),(final,'Capture corrigée')]):
    names=['reference','candidate','reference_control']
    values=[record['distributions'][n]['median_ms'] for n in names]
    x=[group*4+i for i in range(3)]
    bars=ax.bar(x,values,color=[colors[0],colors[group+1], '#8b73ad'],width=.7)
    ax.bar_label(bars,fmt='%.1f',padding=4)
    for xx,n,median in zip(x,names,values):
        d=record['distributions'][n]
        ax.errorbar(xx,median,yerr=[[median-d['min_ms']],[d['max_ms']-median]],fmt='none',color='#222',capsize=3)
    ax.hlines(record['maximum_allowed_median_ms'],group*4-.45,group*4+2.45,color='#a22',linestyle='--')
ax.set_xticks([0,1,2,4,5,6],['Réf.','Candidat','Contrôle','Réf.','Candidat','Contrôle'])
ax.set_ylim(0,640)
ax.set_ylabel('Workload complet (ms), 8 triplets par série')
ax.set_title('Même garde +10 % ; médiane, étendue min–max et limite de médiane')
for x,text in [(1,'Premier candidat refusé'),(5,'Capture corrigée')]:
    ax.text(x,620,text,ha='center',va='top',fontsize=10)
ax.spines[['top','right']].set_visible(False)
ax.set_axisbelow(True);ax.grid(axis='y',alpha=.2)
fig.savefig(base/'timing.png',dpi=145)
q['visuals']={name:hashlib.sha256((base/name).read_bytes()).hexdigest() for name in ['timing.png','flame-before.svg','flame-after.svg']}
(base/'qualification.json').write_text(json.dumps(q,indent=2)+'\n')
