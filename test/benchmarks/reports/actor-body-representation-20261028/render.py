"""Plot measured mesh/native vertical extents from the retained CTest output."""
import io
import json
import os
from pathlib import Path
import re
import tarfile
import tempfile
import xml.etree.ElementTree as ET

REPORT = Path(__file__).resolve().parent
with tarfile.open(REPORT / 'evidence.tar.xz') as archive:
    manifest = json.load(archive.extractfile('MANIFEST.json'))
    receipt = json.loads((REPORT / 'qualification.json').read_text())['windows_final_receipt']
    key = str(Path(receipt).with_name('tests.xml')).replace('\\', '/')
    data = archive.extractfile('blobs/' + manifest[key]['sha256']).read()
output = ET.parse(io.BytesIO(data)).find(".//testcase[@name='rgn.editor-actor-body']/system-out").text
rows = re.findall(r'compact_extents kind=(\d) native_z=([^,]+),([^ ]+) mesh_z=([^,]+),([^\n]+)', output)
assert len(rows) == 2
with tempfile.TemporaryDirectory(prefix='rgn-body-plot-') as temporary:
    os.environ['MPLCONFIGDIR'] = temporary
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    fig, axes = plt.subplots(1, 2, figsize=(6, 3.7), sharey=True)
    for ax, row in zip(axes, rows):
        kind, *values = row
        low, high, mesh_low, mesh_high = map(float, values)
        ax.plot([-.12, -.12], [low, high], linewidth=6, color='#2463a3',
                solid_capstyle='butt', label='Collision native')
        ax.plot([.12, .12], [mesh_low, mesh_high], linewidth=3, marker='_', markersize=16,
                color='#d47922', label='Maillage mesuré')
        ax.axhline(0, color='#555555', linestyle='--', linewidth=1, label='Ancre des pieds')
        ax.set(xlim=(-.4, .4), ylim=(-.22, .74), xticks=[],
               title='Capsule courte' if kind == '0' else 'Boîte courte')
        ax.text(.25, low, f'{low:.2f}', va='center', fontsize=9,
                bbox={'facecolor': 'white', 'edgecolor': 'none', 'pad': 1})
        ax.text(.25, high, f'{high:.2f}', va='center', fontsize=9)
        ax.grid(axis='y', alpha=.2)
    axes[0].set_ylabel('Étendue verticale (m)')
    fig.suptitle('Rayon 0,40 m · hauteur choisie 0,50 m', fontsize=11)
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc='lower center', ncol=3, fontsize=8)
    fig.tight_layout(rect=(0, .09, 1, .95))
    fig.savefig(REPORT / 'extents.png', dpi=160)
    plt.close(fig)
