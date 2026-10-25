"""Draw native admission, seam ranges and the retained timing refusal."""
from pathlib import Path
import argparse,json,sys
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--campaign',type=Path,required=True)
parser.add_argument('--output',type=Path,required=True)
args=parser.parse_args();base=args.campaign
sys.path.insert(0,str(base));from analyze import parse
load=lambda p:json.loads((base/p).read_text())
fig,axes=plt.subplots(1,3,figsize=(14,4.5),constrained_layout=True)
ax=axes[0]
for i,host in enumerate(('windows','linux')):
 for phase,offset,label,color in (('before',-.18,'Avant','#bb584d'),('after',.18,'Corrigé','#22876b')):
  value=load('motion-all-'+phase+'/'+host+'/results.json')['summary']['admitted']
  ax.bar(i+offset,value,width=.34,color=color,label=label if i==0 else None)
  ax.text(i+offset,value+.2,str(value),ha='center')
ax.set(xticks=[0,1],xticklabels=['Windows','Linux'],ylim=(0,22),ylabel='Plans admis / 20 requêtes réussies',title='Admission native, mode linéaire')
ax.legend(fontsize=8);ax.grid(axis='y',alpha=.2)

ax=axes[1]
old=parse((base/'windows/capture.txt').read_bytes())[4]
new=parse((base/'motion-all-after/windows/capture.stdout').read_bytes())[4]
for case,color,y,label in ((old,'#bb584d',1,'Avant'),(new,'#22876b',0,'Corrigé')):
 end=case['spans'][19]['range'][1];start=case['spans'][20]['range'][0]
 gap=start-end
 ax.plot([-2,0],[y+.12,y+.12],color=color,lw=4)
 ax.plot([gap,2],[y-.12,y-.12],color=color,lw=4)
 ax.plot([0,gap],[y+.12,y-.12],':',color=color,lw=1)
 ax.scatter([0,gap],[y+.12,y-.12],color=color,s=30)
 ax.text(.5,y+.25,str(end)+' / '+str(start),ha='center',fontsize=9)
ax.axvline(0,color='#444d59',ls='--',lw=1)
ax.set(xlim=(-2.2,2.2),ylim=(-.5,1.7),xlabel='Index relatif au dernier point de A',yticks=[0,1],yticklabels=['Corrigé','Avant'],title='Deux plages A/B successives')
ax.grid(axis='x',alpha=.2)

ax=axes[2];entry=load('streaming-transition/regression.json')['entry']
for role,label,color,marker in (('reference','Référence','#c28e2c','o'),('candidate','Corrigé','#22876b','o'),('reference_control','Contrôle référence','#bb584d','^')):
 values=[float(r['query_total_ms']) for r in entry['samples'][role]]
 ax.plot(range(1,len(values)+1),values,color=color,marker=marker,label=label,ms=4)
ax.axhline(entry['internal_timer']['ceiling_ms'],color='#444d59',ls='--',label='Plafond 320 ms')
ax.set(xlabel='Triplet alterné',ylabel='32 requêtes (ms)',title='Pic de référence conservé',ylim=(0,470),xticks=range(1,9))
ax.legend(fontsize=7);ax.grid(alpha=.2)
fig.suptitle('Ground : conserver les ancres avant de composer les plans')
fig.supxlabel('C++ Release, mêmes requêtes avant/après ; timing Linux GCC13, observations brutes.\nAdmission ≠ arrivée physique ; audit XY ≠ certificat corporel. Le contrôle temporel global reste refusé.',fontsize=9)
args.output.parent.mkdir(parents=True,exist_ok=True)
fig.savefig(args.output,dpi=150);plt.close(fig)
