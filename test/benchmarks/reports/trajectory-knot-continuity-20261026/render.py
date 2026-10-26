"""Plot retained native span presence and tangent-direction measurements."""
from pathlib import Path
import zipfile,json,shutil
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
folder=Path(__file__).parent
with zipfile.ZipFile(folder/'evidence.zip') as z:
 before=[json.loads(x) for x in z.read('fields-linux/reference.jsonl').decode().splitlines()]
 after=[json.loads(x) for x in z.read('fields-linux/candidate.jsonl').decode().splitlines()]
# IDs describe this recorded fixture catalog; they never select production behavior.
modes=[1,2,3,4,5,6,9,10,11]
values=[max(r['tangent_delta'] for r in after if r['mode']==m and r['fixture'] in ('unequal-turn','spatial')) for m in modes]
counts=[sum(r['missing_samples']>0 for r in rows) for rows in (before,after)]
fig,axes=plt.subplots(1,2,figsize=(11,4.5),layout='constrained')
bars=axes[0].bar(['Avant','Corrige'],counts,color=['#c66c33','#087e8b']);axes[0].bar_label(bars,padding=4)
axes[0].set(ylim=(0,85),ylabel='Courbes avec un span non echantillonnable',title='360 constructions natives / version')
axes[1].bar([str(m) for m in modes],values,color='#087e8b')
axes[1].set(xlabel='Mode de courbe (ID natif)',ylabel='Ecart entre tangentes unitaires',title='Jonctions regulieres non lineaires',ylim=(0,1.6e-7))
axes[1].ticklabel_format(axis='y',style='sci',scilimits=(0,0));axes[1].grid(axis='y',alpha=.15)
fig.suptitle('Preparation des courbes : intervalles nuls retires')
output=Path('/tmp/rgn-trajectory-knot-continuity.png');fig.savefig(output,dpi=150);plt.close(fig);shutil.copy2(output,folder/'qualification.png');output.unlink()
