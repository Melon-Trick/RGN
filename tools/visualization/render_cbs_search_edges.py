"""Render copied native CBS parent/child measurements; no simulation or verdict.

Input is a list of analysis records produced from CBS_SEARCH_EDGE events.
Only successfully prepared children are included, before canonical admission.
Each record contains name, prepared_edge_measurements and trace_end. Dropped
suffixes are refused; this plot cannot represent unseen/interrupted children.
"""
import argparse
import json
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def render(records, output):
    """Plot measured edge proportions on a shared 0–100 percent scale."""
    labels = []
    floor_rises, conflict_drops, counts = [], [], []
    for record in records:
        if record['trace_end']['dropped']:
            raise ValueError('A truncated trace cannot support this figure')
        measured = record['prepared_edge_measurements']
        floor = measured['floor_delta']
        count = floor['count']
        if not count or floor['negative']:
            raise ValueError('Expected nonempty monotone inherited floors')
        labels.append(record['name'].replace('catalog-', '').replace('-volume-', ' / ')
                      .replace('False', 'aller').replace('True', 'retour')
                      .replace('-transform', ' / repère').replace('-order', ' / ordre'))
        counts.append(count)
        floor_rises.append(100 * floor['positive'] / count)
        conflict_drops.append(100 * measured['conflict_reduced'] / count)
    figure, axis = plt.subplots(figsize=(12, 5.5), facecolor='#f4f7fa')
    positions = np.arange(len(labels))
    first = axis.bar(positions - .18, floor_rises, .34, color='#247b99',
                     label='Plancher augmenté')
    second = axis.bar(positions + .18, conflict_drops, .34, color='#8362a6',
                      label='Conflits courants réduits')
    axis.set(ylim=(0, 110), ylabel='Enfants préparés (%)', xticks=positions,
             xticklabels=[f'{label}\n{count} enfants' for label, count in zip(labels, counts)])
    axis.grid(axis='y', alpha=.2)
    axis.set_axisbelow(True)
    for bars in (first, second):
        for bar in bars:
            axis.text(bar.get_x() + bar.get_width() / 2, bar.get_height() + 1.5,
                      f'{bar.get_height():.1f} %', ha='center', fontsize=9)
    axis.legend(loc='upper right')
    figure.suptitle('CBS · transitions observées · facteur 1,25', fontsize=17)
    figure.text(.5, .90, 'Linux · Clang 22 Release · relevé complet payé · quotas inchangés',
                ha='center', fontsize=10)
    figure.text(.5, .035, 'Enfants préparés avant admission · refus/interruption exclus · aucune preuve de distance',
                ha='center', fontsize=10)
    figure.subplots_adjust(top=.84, bottom=.20, left=.08, right=.98)
    figure.savefig(output, dpi=140, facecolor=figure.get_facecolor())
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding='utf-8')), args.output)


if __name__ == '__main__':
    main()
