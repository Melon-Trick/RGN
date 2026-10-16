from pathlib import Path
import sys

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
sys.path.insert(0, str(ROOT / 'tools/visualization'))
from render_crowd_arrival_region import render
linux = next((OUT / 'linux').glob('rgn-capsule-reservations-*'))
dest = ROOT / 'test/benchmarks/reports/ground-capsule-reservations-20261016/images'
dest.mkdir(parents=True, exist_ok=True)
render(OUT / 'campaign/local/original-identity-forward',
       linux / 'height-1.2-original-identity-forward', dest / 'capsule-coordination.png',
       'Réactif → placement réservé · capsules de hauteur 1,2 m\nCas réservé : fenêtre 10 s, recherche 1 s/64 Mio',
       'Placement réservé natif')
render(OUT / 'windows/400', OUT / 'windows60/400', dest / 'simulation-horizon.png',
       'Même plan · fenêtre 20 s · recherche 1 s/64 Mio\nObservation initiale de 30 s, prolongée jusqu’à 60 s',
       'Observation prolongée')
print('two native capsule images rendered', flush=True)
