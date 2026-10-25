"""Render only measured native refresh CSVs; no navigation recomputation."""
import argparse
import csv
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

def read(path):
    with path.open(encoding='utf-8',newline='') as stream:
        rows=list(csv.DictReader(stream))
    groups={}
    for row in rows:
        key=tuple(row[k] for k in ('edited','reverse','request'))
        groups.setdefault(key,[]).append(row)
    return groups

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('windows',type=Path);parser.add_argument('linux',type=Path)
    parser.add_argument('output',type=Path);parser.add_argument('--configuration',required=True)
    args=parser.parse_args();figure,axes=plt.subplots(2,2,figsize=(10,6.3),constrained_layout=True);extent=0
    for column,scene in enumerate(('dungeon','undulating')):
        data={host:{version:read(folder/(version+'-'+scene+'.csv')) for version in ('reference','candidate')}
              for host,folder in (('Windows',args.windows),('Linux',args.linux))}
        counts=[]
        for host,versions in data.items():
            assert versions['reference'].keys()==versions['candidate'].keys()
            errors=[sum(float(rows[0]['terminal_error'])!=0 for rows in versions[v].values()) for v in ('reference','candidate')]
            assert errors==[len(versions['reference']),0]
            assert all(int(r['searched'])==0 for rows in versions['candidate'].values() for r in rows)
            counts.append(errors)
        assert counts[0]==counts[1]
        axis=axes[0,column];axis.bar(['Ancien SDK','Corrigé'],counts[0],color=['#b54d40','#24876a'])
        for i,count in enumerate(counts[0]):axis.text(i,count+1,str(count),ha='center')
        axis.set(title=scene+' · Windows = Linux',ylabel='Buts perdus',ylim=(0,55));axis.grid(axis='y',alpha=.15)
        versions=data['Windows'];key=sorted(versions['candidate'])[0]
        old=versions['reference'][key];new=versions['candidate'][key]
        positions=lambda rows,kind:[[float(r[k]) for k in ('x','y','z')] for r in rows if r['kind']==kind]
        observed=positions(new,'observed')[0];goal=positions(new,'goal')[0]
        dimensions=sorted(range(3),key=lambda i:abs(goal[i]-observed[i]),reverse=True)[:2]
        extent=max(extent,*(abs(goal[i]-observed[i]) for i in dimensions))
        project=lambda point,index:point[dimensions[index]]-observed[dimensions[index]]
        axis=axes[1,column]
        points=positions(new,'refreshed');axis.plot([project(p,0) for p in points],[project(p,1) for p in points],'-o',color='#24876a',label='Route corrigée')
        oldpoints=positions(old,'refreshed');axis.scatter(project(oldpoints[-1],0),project(oldpoints[-1],1),marker='x',s=100,color='#b54d40',label='Arrêt ancien')
        axis.scatter(project(goal,0),project(goal,1),marker='*',s=130,color='#bb871b',label='But demandé',zorder=4)
        axis.set(title='Dernier segment · cas '+ '/'.join(key),xlabel='Δ'+'XYZ'[dimensions[0]]+' (m)',ylabel='Δ'+'XYZ'[dimensions[1]]+' (m)')
        axis.set_aspect('equal',adjustable='box');axis.grid(alpha=.15);axis.legend(fontsize=8)
    for axis in axes[1]:axis.set_xlim(-extent*1.3,extent*1.3);axis.set_ylim(-extent*1.3,extent*1.3)
    figure.suptitle('Rafraîchir une route conserve sa destination')
    figure.supxlabel(args.configuration+'\n92 routes par OS · cartes éditées + aller/retour · zéro recherche au rafraîchissement\nBas : origine = observation, mêmes échelles · refus de recherche hors des routes affichées.',fontsize=9)
    args.output.parent.mkdir(parents=True,exist_ok=True);figure.savefig(args.output,dpi=150);plt.close(figure)

if __name__=='__main__':main()
