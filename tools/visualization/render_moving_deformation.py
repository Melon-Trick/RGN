"""Render measured native formation deformations; no generated motion."""
import argparse
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle
import numpy as np
from render_moving_formations import native_evidence
from render_moving_formation_capacity import load_json, trace, geometry


def mesh(path):
    vertices=[];triangles=[]
    for line in path.read_text().splitlines():
        parts=line.split()
        if not parts:continue
        if parts[0]=='v':
            x,y,z=map(float,parts[1:4]);vertices.append((x,z,y))
        elif parts[0]=='f':
            indices=[int(p.split('/')[0])-1 for p in parts[1:]]
            for i in range(1,len(indices)-1):triangles.append([vertices[indices[0]],vertices[indices[i+1]],vertices[indices[i]]])
    return triangles


def render(source,output,count,domain,triangles,directions=('out','return')):
    fig,axes=plt.subplots(3,len(directions),figsize=(max(10,7*len(directions)),13),squeeze=False,height_ratios=(1.5,1,1),facecolor='#f4f7fa')
    traces={direction:trace(source/f'{count}-{domain}-edited-{direction}.csv') for direction in directions}
    left=min(v['x'].min() for v in traces.values())-.5;right=max(v['x'].max() for v in traces.values())+.5
    duration=max(42,max(load_json(source/f'{count}-{domain}-edited-{direction}-report.json')['simulation_s']
                       for direction in directions)*1.03)
    colors=plt.cm.viridis(np.linspace(.05,.9,count))
    for column,direction in enumerate(directions):
        name=f'{count}-{domain}-edited-{direction}'
        report=load_json(source/(name+'-report.json'));scene=load_json(source/(name+'.json'));v=traces[direction]
        if report['navigation']!='succeeded':raise ValueError(name+' unsuccessful')
        spatial,speed,shape=axes[:,column];center=np.mean([f['origin'] for f in report['moving_formation']['frames']],axis=0)
        view_center=center.copy();view_center[0]=(left+right)/2
        geometry(spatial,triangles,view_center,max(8,(right-left)/2),4)
        for obj in scene['objects']:
            t=obj['transform'];spatial.add_patch(Rectangle((t[12]-t[0]/2,t[13]-t[5]/2),t[0],t[5],facecolor='#7e8b98',edgecolor='#364758',alpha=.8))
        t=v['time'][v['member']==0];states={key:np.stack([v[key][v['member']==i] for i in range(count)]) for key in ('x','y','speed','acceleration','jerk')}
        # Snapshot near the central gate uses actual mean member position, not nominal guide time.
        snap=int(np.argmin(abs(states['x'].mean(axis=0)-center[0])))
        for i in range(count):
            spatial.plot(states['x'][i],states['y'][i],color=colors[i],alpha=.6,lw=.9)
            spatial.add_patch(Circle((states['x'][i,snap],states['y'][i,snap]),.15,facecolor=colors[i],edgecolor='#263746',lw=.6))
        label='Aller' if direction=='out' else 'Retour'
        spatial.set_title(f'{label} : {report["simulation_s"]:.2f} s simulees | corps a {t[snap]:.2f} s',fontsize=12)
        speed.plot(t,states['speed'][0],color='#d07720',label='Membre 0 (plafond 2,5)')
        speed.plot(t,states['speed'][1:].max(axis=0),color='#087f93',label='Maximum autres (plafond 1,5)')
        speed.axhline(1.5,color='#087f93',ls=':',lw=.8);speed.axhline(2.5,color='#d07720',ls=':',lw=.8)
        speed.set(xlim=(0,duration),ylim=(0,2.65),xlabel='Temps simule (s)',ylabel='Vitesse appliquee (m/s)')
        speed.set_title(f'a max {states["acceleration"].max():.3f} / 8 ; jerk max {states["jerk"].max():.3f} / 64',fontsize=11)
        speed.legend(fontsize=9,loc='upper right')
        first=v['member']==0
        shape.plot(t,v['body_width'][first],color='#087f93',label='Largeur totale des corps')
        shape.plot(t,v['separation'][first],color='#8857ad',label='Distance minimale entre centres')
        shape.axhline(1.6,color='#546474',ls='--',lw=1,label='Ouverture physique 1,60 m')
        shape.axhline(.3,color='#8857ad',ls=':',lw=.8,label='Diametre des corps 0,30 m')
        shape.set(xlim=(0,duration),ylim=(0,3.5),xlabel='Temps simule (s)',ylabel='Metres')
        m=report['moving_formation'];shape.set_title(f'{m["checks"]:,} checks | {m["steps"]:,} pas | {report["retained_routing_memory"]["used_bytes"]/1048576:.2f} MiB retenus',fontsize=11)
        shape.legend(fontsize=9,loc='upper right')
        for ax in (spatial,speed,shape):ax.grid(alpha=.13)
    resolution='capture voxel 0,15 m' if domain=='volume' else 'surface Recast, cellule 0,10 m'
    fig.suptitle(f'{domain.title()} : {count} identites conservees — grille 4 colonnes, passage 1,60 m\n{resolution}',fontsize=16,y=.98)
    fig.text(.5,.035,'Lignes : trajectoires executees | Disques : corps au passage | Couleurs : agents | Gris : terrain',ha='center',fontsize=11)
    fig.tight_layout(rect=(.01,.065,.99,.94),h_pad=2.5)
    output.parent.mkdir(parents=True,exist_ok=True);fig.savefig(output,dpi=160,facecolor=fig.get_facecolor());plt.close(fig)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--mesh',type=Path,default=Path('test/fixtures/recast-v1.6.0/dungeon.obj'))
    p.add_argument('--counts',type=int,nargs='+',default=[8,16]);p.add_argument('--domains',choices=['ground','volume'],nargs='+',default=['ground','volume'])
    p.add_argument('--directions',choices=['out','return'],nargs='+',default=['out','return']);a=p.parse_args()
    triangles=mesh(a.mesh)
    with native_evidence(a.source,'moving_deformation_corpus') as source:
        for n in a.counts:
            for d in a.domains:render(source,a.output/f'{n}-{d}.png',n,d,triangles,a.directions)
