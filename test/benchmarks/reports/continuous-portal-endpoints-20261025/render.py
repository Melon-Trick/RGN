"""Plot native strict-support counters; no inferred swept-body certificate."""
from pathlib import Path
import json,sys
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

base=Path(sys.argv[1]);out=Path(sys.argv[2])
comparison=json.loads((base/'windows-comparison.json').read_text())
audit=json.loads((base/'historical-linux/audit.json').read_text())
classification=json.loads((base/'classification.json').read_text())
names=['dungeon','undulating-walk','undulating-links']
counts=lambda role:[sum(int(r['unsupported_points']) for r in comparison[role][n]) for n in names]
rows=[r for c in classification['configurations'] for r in c['classifications']]
assert all(r['owned']=='1' for r in rows)
fig,axes=plt.subplots(1,2,figsize=(12,4.5),gridspec_kw={'width_ratios':[1.65,1]})
fig.patch.set_facecolor('#f8fafc')
for ax in axes:
    ax.set_facecolor('#f8fafc');ax.spines[['top','right']].set_visible(False)
x=list(range(3))
for shift,role,color,label in [(-.18,'before','#b74848','Avant'),(.18,'after','#25816a','Après')]:
    bars=axes[0].bar([i+shift for i in x],counts(role),.34,color=color,label=label)
    axes[0].bar_label(bars,padding=3)
axes[0].set_xticks(x,['Dungeon · 64 paires','Undulating · 14\nmarche','Undulating · 14\nliens'])
axes[0].set_ylabel('Points refusés par le support strict')
axes[0].set_ylim(0,170);axes[0].legend(frameon=False)
axes[0].set_title('Windows · mêmes 368 comparaisons')
values=[sum(r['owned']=='0' for r in rows),sum(r['entry']=='1' for r in rows),sum(r['exit']=='1' for r in rows)]
bars=axes[1].bar(['Orphelins','Départs\nd’action','Réceptions\nd’action'],values,color=['#25816a','#b74848','#b74848'])
axes[1].bar_label(bars,padding=3);axes[1].set_ylim(0,34)
axes[1].set_ylabel('Points refusés, classifiés un par un')
axes[1].set_title('Linux · 1 536 comparaisons')
points=sum(int(r['checked_points']) for c in audit['configurations'] for r in c['summaries'])
fig.suptitle('Portails continus : attribution réparée, actions encore ouvertes',fontsize=13)
fig.text(.5,.025,f'{points:,} points Linux contrôlés · 33 refus conservés · 20/20 admissions plates par OS\nSupport discret seulement ; cordes, corps et horloges restent à qualifier.',ha='center',fontsize=9)
fig.tight_layout(rect=(0,.12,1,.92));fig.savefig(out,dpi=160)
