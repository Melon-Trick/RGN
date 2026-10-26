"""Render the retained native measurements as a static comparison."""
from pathlib import Path
import json
import shutil
import tempfile
import zipfile
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

folder = Path(__file__).parent
with zipfile.ZipFile(folder / 'evidence.zip') as z:
    before = [json.loads(x) for x in z.read('before-rows.jsonl').decode().splitlines()]
    after = [json.loads(x) for x in z.read('rows.jsonl').decode().splitlines()]
    analytic = [[json.loads(x) for x in z.read('curvature-linux/' + n + '.jsonl').decode().splitlines()]
                for n in ('reference', 'candidate')]
fig, axes = plt.subplots(1, 2, figsize=(10, 4.5), layout='constrained')
x = [0, 1]
for i, (rows, label, color) in enumerate([(before, 'Avant', '#c66c33'), (after, 'Corrige', '#087e8b')]):
    bars = axes[0].bar([v + (i - .5) * .32 for v in x],
                       [sum(r[k] for r in rows) for k in ('missing_span', 'missing_arc')],
                       .32, label=label, color=color)
    axes[0].bar_label(bars, padding=3)
axes[0].set(xticks=x, xticklabels=['Par span', 'Par distance'], ylim=(0, 7200),
            ylabel='Lectures manquantes / 7200', title='1440 courbes natives Windows')
axes[0].legend()
bars = axes[1].bar(['Avant', 'Corrige'], [sum(r['passed'] for r in rows) for rows in analytic],
                   color=['#c66c33', '#087e8b'])
axes[1].bar_label(bars, padding=3)
axes[1].set(ylim=(0, 35), ylabel='Contrats analytiques passants / 30',
            title='Direction et courbure Linux')
fig.suptitle('Spans positifs : petite echelle conservee')
with tempfile.NamedTemporaryFile(suffix='.png', delete=False) as temporary:
    output = Path(temporary.name)
try:
    fig.savefig(output, dpi=150)
    shutil.copy2(output, folder / 'qualification.png')
finally:
    output.unlink()
plt.close(fig)
