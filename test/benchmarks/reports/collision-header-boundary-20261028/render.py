"""Render dependency counts measured from the selected cached Ninja object sets."""
import json
import os
from pathlib import Path
import tempfile

report = Path(__file__).resolve().parent
data = json.loads((report / 'qualification.json').read_text())['comparison']
with tempfile.TemporaryDirectory(prefix='rgn-header-plot-') as temporary:
    os.environ['MPLCONFIGDIR'] = temporary
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    figure, axes = plt.subplots(1, 2, figsize=(6.5, 3.8), sharey=True)
    for axis, platform in zip(axes, ['windows', 'linux']):
        item = data[platform]
        bars = axis.bar(['Avant', 'Après'], [item['dependent_before'], item['dependent_after']],
                        color=['#cc7a29', '#27669c'], width=.58)
        axis.bar_label(bars, padding=4)
        axis.set(ylim=(0, 72), title=platform.title() + f" · {item['selected_objects']} objets suivis")
        axis.set_axisbelow(True)
        axis.grid(axis='y', alpha=.2)
    axes[0].set_ylabel('Objets dépendants de body_audit.h')
    figure.suptitle('Propagation du contrat de collision · cibles sélectionnées', fontsize=11)
    figure.text(.5, .025, 'Windows : contacts, support, ImGui · Linux : contacts, support',
                ha='center', fontsize=8)
    figure.tight_layout(rect=(0, .06, 1, .95))
    figure.savefig(report / 'dependencies.png', dpi=160)
    plt.close(figure)
