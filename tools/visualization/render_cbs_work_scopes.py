"""Plot retained CBS admission counts, never CPU timings or simulated work.

Input records contain nonoverlapping prepare/select/split work, root-exclusive
work and work outside scopes. Their sum must equal the original retained ledger.
"""
import argparse
import json
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def render(records, output):
    """Render a shared-scale stack after verifying exact ledger conservation."""
    series = [('Préparation', '#247b99'), ('Partition', '#8362a6'),
              ('Conflit', '#d99833'), ('Racine', '#648c67'), ('Hors scopes', '#8393a4')]
    columns, labels = [], []
    for record in records:
        phases = record['phases']
        values = [phases[name]['inclusive_work'] for name in ('prepare', 'split', 'select')]
        values += [record['root_exclusive_work'], record['outside_scopes_work']]
        if record['end']['dropped'] or min(values) < 0 or sum(values) != record['total_work']:
            raise ValueError('Incomplete or overlapping admission ledger')
        columns.append(values)
        labels.append(record['name'].replace('catalog-', '').replace('-volume-', ' / ')
                      .replace('False', 'aller').replace('True', 'retour')
                      .replace('-order', ' / ordre').replace('-transform', ' / repère'))
    figure, axis = plt.subplots(figsize=(12, 6), facecolor='#f4f7fa')
    positions, bottom = np.arange(len(records)), np.zeros(len(records))
    largest = max(record['total_work'] for record in records)
    for index, (name, color) in enumerate(series):
        values = [column[index] for column in columns]
        axis.bar(positions, values, width=.64, bottom=bottom, label=name, color=color)
        if index < 2:
            for x, low, height in zip(positions, bottom, values):
                axis.text(x, low + height / 2, f'{height:,}', ha='center', va='center',
                          color='white', fontsize=9)
        bottom += values
    for x, record in zip(positions, records):
        status = 'arrivée' if record['endpoint_contract_passed'] else 'quota'
        axis.text(x, record['total_work'] + largest * .02,
                  f"{record['total_work']:,}\n{status}", ha='center', fontsize=10)
    axis.set(ylim=(0, largest * 1.13), ylabel='Unités de travail admises',
             xticks=positions, xticklabels=labels)
    axis.ticklabel_format(axis='y', style='plain')
    axis.grid(axis='y', alpha=.2)
    axis.set_axisbelow(True)
    axis.legend(loc='upper center', bbox_to_anchor=(.5, -.12), ncol=5)
    figure.suptitle('CBS livré · travail par phase · facteur 1,25', fontsize=17)
    figure.text(.5, .91, 'Linux · Clang 22 Release · quota 1 000 000 · aucun verdict CPU',
                ha='center', fontsize=10)
    figure.subplots_adjust(top=.85, bottom=.23, left=.08, right=.98)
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
