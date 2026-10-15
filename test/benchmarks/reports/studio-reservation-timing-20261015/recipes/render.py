from pathlib import Path
import shutil,sys,tempfile
OUT=Path(__file__).resolve().parent;ROOT=OUT.parents[1];sys.path.insert(0,str(ROOT/'tools/visualization'))
from render_crowd_arrival_region import render
matrix=next(OUT.glob('timing-matrix-*'));live=Path(tempfile.mkdtemp(prefix='rgn-reservation-timing-visual-'))/'arrival-window.png'
render(matrix/'legacy-8-island64-identity-forward',matrix/'explicit-8-island64-identity-forward',live,title='Studio · fenêtre configurée : 1,67 s / 5 s',after_label='Choix explicite : 0,05 s × 100')
dest=ROOT/'test/benchmarks/reports/studio-reservation-timing-20261015';dest.mkdir(parents=True,exist_ok=True);shutil.copy2(live,dest/live.name)
print(dest/live.name)
