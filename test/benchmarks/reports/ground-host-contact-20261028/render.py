import argparse, csv, tempfile, os
from pathlib import Path
parser=argparse.ArgumentParser();parser.add_argument('--owner',type=Path,required=True);parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
with tempfile.TemporaryDirectory(prefix='rgn-ground-plot-') as scratch:
    os.environ['MPLCONFIGDIR']=scratch
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.patches import Rectangle
    def rows(path):
        with path.open() as source:return list(csv.DictReader(source))
    old=rows(args.owner/'first-failure/trace/0.500000-0-0.csv')
    new=rows(args.owner/'windows-qualified-outputs/ground-traces/0.500000-0-0-0.csv')
    blocked=rows(args.owner/'blocked-corner/trace/0.500000-0-0-1.csv')
    fig,axes=plt.subplots(1,2,figsize=(10,3.8),layout='constrained')
    for data,label,color in [(old,'Sommeil interdit','#cf5c36'),([r for r in new if r['leg']=='0'],'Repos autorisé','#267a52')]:
        t=[float(r['tick'])/64 for r in data]
        speed=[sum(float(r['v'+a])**2 for a in 'xyz')**.5 for r in data]
        axes[0].plot(t,speed,label=label,color=color,linewidth=1.6)
    axes[0].set(xlabel='Temps physique (s)',ylabel='Vitesse observée (m/s)',title='Sol libre : vitesse résiduelle puis repos')
    axes[0].set_yscale('symlog',linthresh=1e-8);axes[0].set_xlim(0,32)
    axes[0].legend(fontsize=8);axes[0].grid(alpha=.2)
    axes[1].add_patch(Rectangle((-1,-1),2,2,facecolor='#bec5ce',edgecolor='#4e5967',label='Obstacle partagé'))
    axes[1].plot([float(r['px'])/.5 for r in blocked],[float(r['py'])/.5 for r in blocked],color='#cf5c36',label='Parcours bloqué')
    axes[1].scatter([-4,4],[0,0],marker='x',color='#20242a',s=35,label='Départ / but')
    axes[1].set(xlabel='X / échelle',ylabel='Y / échelle',title='Obstacle : témoin encore non résolu',xlim=(-4.5,4.5),ylim=(-2.5,2.5))
    axes[1].set_aspect('equal',adjustable='box');axes[1].legend(fontsize=8,loc='lower right');axes[1].grid(alpha=.2)
    fig.savefig(args.output,dpi=170)
