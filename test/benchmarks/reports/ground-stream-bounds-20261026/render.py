"""Render failing assertion counts from native CTest output, not a geometric certificate."""
from pathlib import Path
from zipfile import ZipFile
import hashlib, json
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

base = Path(__file__).resolve().parent
q = json.loads((base / 'qualification.json').read_text())
counts = []
with ZipFile(base / 'evidence.zip') as z:
    for phase in ['red-windows', 'after-windows', 'after-linux']:
        path = q['feedback'][phase].rsplit('/', 1)[0]
        text = z.read('runs/' + path + '/tests.log')
        counts.append([text.count(message) for message in [
            b'changed raster bounds must invalidate cached tile identity',
            b'changed bounds must match a freshly built stream in both directions',
            b'partial bounds change must replace only the authoritative tile']])
fig, ax = plt.subplots(figsize=(9, 4.3), layout='constrained')
colors = ['#ad4242', '#257852', '#3272aa']
for i, (values, label, color) in enumerate(zip(counts, ['Avant / Windows', 'Après / Windows', 'Après / Linux'], colors)):
    x = [n + (i - 1) * .23 for n in range(3)]
    bars = ax.bar(x, values, width=.22, label=label, color=color)
    ax.bar_label(bars, padding=3)
ax.set_xticks(range(3), ['Identité des bornes', 'Équivalence neuf', 'Remplacement local'])
ax.set_ylim(0, 86)
ax.set_ylabel('Assertions en défaut (portées recouvrantes)')
ax.set_title('Cache Ground : 72 variantes de bornes + 24 variantes partielles par OS')
ax.legend(loc='upper right')
ax.spines[['top', 'right']].set_visible(False)
ax.set_axisbelow(True)
ax.grid(axis='y', alpha=.2)
fig.savefig(base / 'bounds.png', dpi=140)
q['image_sha256'] = hashlib.sha256((base / 'bounds.png').read_bytes()).hexdigest()
(base / 'qualification.json').write_text(json.dumps(q, indent=2) + '\n')
