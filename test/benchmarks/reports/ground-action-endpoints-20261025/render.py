"""Render the retained native endpoint regression and strict corpus counters."""
from pathlib import Path
import json,sys
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
base=Path(sys.argv[1]);output=Path(sys.argv[2])
audit=json.loads((base/'historical-linux/audit.json').read_text())
assert audit['passed']
points=sum(int(r['checked_points']) for c in audit['configurations'] for r in c['summaries'])
after=sum(int(r['unsupported_points']) for c in audit['configurations'] for r in c['summaries'])
assert after==0
fig,axes=plt.subplots(1,2,figsize=(11,4.3));fig.patch.set_facecolor('#f8fafc')
for ax in axes:
    ax.set_facecolor('#f8fafc');ax.spines[['top','right']].set_visible(False)
for ax,counts,title,limit in [(axes[0],[512,0],'Noyau · 2 triangles + 1 lien',600),(axes[1],[33,after],'Corpus Linux · 6 configurations',40)]:
    bars=ax.bar(['Avant','Après'],counts,color=['#bd4e4b','#267f6c'],width=.5)
    ax.bar_label(bars,padding=5);ax.set_ylim(0,limit);ax.set_ylabel('Endpoints refusés par le support')
    ax.set_title(title)
fig.suptitle('Actions Ground : endpoints corrigés avant publication',fontsize=13)
fig.text(.5,.035,f'2 304 contrôles du noyau · 1 536 comparaisons / {points:,} points du corpus\nTolérances et rayons conservés ; les corps, cordes et différences de routes restent distincts.',ha='center',fontsize=9)
fig.tight_layout(rect=(0,.13,1,.92));fig.savefig(output,dpi=160)
