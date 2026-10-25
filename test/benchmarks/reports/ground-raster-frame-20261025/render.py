from pathlib import Path
import sys,json
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap
base=Path(sys.argv[1]);a=json.loads((base/'sweep.json').read_text());s=json.loads((base/'synthetic.json').read_text())
fig,axes=plt.subplots(1,2,figsize=(10,4),layout='constrained');colors=ListedColormap(['#b6564a','#469873'])
real=[[int(next(r for r in a['rows'] if r['kind']=='query' and r['phase']==0 and r['partition']==0 and r['request']==0 and r['reverse']==0 and r['x']==x and r['y']==y)['status']==0) for y in range(4)] for x in range(4)]
widths=sorted({r['width'] for r in s['rows']})
synthetic=[[int(next(r for r in s['rows'] if r['width']==w and r['partition']==0 and r['phase']==p)['status']==0) for p in range(4)] for w in widths]
axes[0].imshow(real,cmap=colors,vmin=0,vmax=1,aspect='auto',origin='lower');axes[0].set_title('Dungeon / original geometry');axes[0].set_yticks(range(4),['0','0.075','0.150','0.225']);axes[0].set_ylabel('X origin shift / m')
axes[1].imshow(synthetic,cmap=colors,vmin=0,vmax=1,aspect='auto',origin='lower');axes[1].set_title('Six triangles / neck width');axes[1].set_yticks(range(len(widths)),[f'{w:.2f}' for w in widths]);axes[1].set_ylabel('Neck width / m')
for ax in axes:ax.set_xticks(range(4),['0','0.075','0.150','0.225']);ax.set_xlabel('Y origin shift / m')
fig.suptitle('Same geometry and budgets / red: no path, green: path\nBoth OS and all three region partitions agree',fontsize=11)
fig.savefig(base/'frame.png',dpi=150)
