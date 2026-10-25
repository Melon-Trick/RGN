"""Plot native diagnostic captures at one common XY scale; no inferred motion."""
from pathlib import Path
import json,sys
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D

base=Path(sys.argv[1])
items=[('dungeon-walk','dungeon-walk-phase0-query49.json','Dungeon / before edit / extra'),('dungeon-walk','dungeon-walk-phase1-query57.json','Dungeon / after edit / projection'),('nav_test-links','nav_test-links-phase0-query31.json','Nav Test / before edit / actions 2 vs 0'),('undulating-links','undulating-links-phase0-query26.json','Undulating / before edit / actions 2 vs 1')]
data=[json.loads((base/'runs'/folder/name).read_bytes()) for folder,name,title in items]
extent=0;centers=[]
for d in data:
 points=d['reference']['points']+d['streamed']['points']+d['requested_endpoints']
 minimum=[min(p[i] for p in points) for i in (0,1)];maximum=[max(p[i] for p in points) for i in (0,1)]
 centers.append([(a+b)/2 for a,b in zip(minimum,maximum)])
 extent=max(extent,max(b-a for a,b in zip(minimum,maximum))/2*1.08)
fig,axes=plt.subplots(2,2,figsize=(11,10),layout='constrained')
for ax,d,center,(_,_,title) in zip(axes.flat,data,centers,items):
 for key,color in [('reference','#3776b6'),('streamed','#d07420')]:
  route=d[key];p=route['points']
  if not p:continue
  ax.plot([v[0]-center[0] for v in p],[v[1]-center[1] for v in p],color=color,lw=1.5,alpha=.85)
  for action in route['actions']:
   a,b=p[action['entry']],p[action['exit']]
   ax.plot([a[0]-center[0],b[0]-center[0]],[a[1]-center[1],b[1]-center[1]],color=color,lw=3,linestyle=':')
 for v in d['requested_endpoints']:ax.scatter(v[0]-center[0],v[1]-center[1],s=30,c='#333333',marker='x',zorder=5)
 ax.set_title(title,fontsize=10);ax.set_aspect('equal');ax.set_xlim(-extent,extent);ax.set_ylim(-extent,extent)
 ax.set_xlabel(f'X offset / m (origin {center[0]:.2f})');ax.set_ylabel(f'Y offset / m (origin {center[1]:.2f})');ax.grid(alpha=.15)
fig.suptitle('Native route comparison / common XY scale\nPoints and action endpoints only; no body or physics certificate',fontsize=13)
fig.legend(handles=[Line2D([],[],color='#3776b6',label='Monolithic'),Line2D([],[],color='#d07420',label='Streamed'),Line2D([],[],color='#444444',ls=':',label='Explicit action'),Line2D([],[],color='#333333',marker='x',ls='',label='Requested endpoint')],loc='lower center',bbox_to_anchor=(.5,-.025),ncol=4)
fig.savefig(base/'routes.png',dpi=150,bbox_inches='tight')
