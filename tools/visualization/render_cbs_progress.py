"""Render retained CBS work counts at factor 1.25; these are not CPU timings."""
import argparse
import json
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def render(records, output, policies=None,
           title='CBS · priorités ordinales privées · facteur 1,25'):
    """Compare original budgets and private priorities on the same scenes."""
    policies = policies or [('baseline', 'Livré', '#8495a7'),
                            ('floor', 'Plancher', '#8b64ac'),
                            ('axes', 'Axes', '#247b99'), ('choices', 'Choix', '#c69b40')]
    first_policy = next(policy for policy, _, _ in policies if policy != 'baseline')
    names = [r['name'] for r in records if r['policy'] == first_policy]
    figure, axis = plt.subplots(figsize=(12, 6))
    positions = np.arange(len(names))
    for index, (policy, label, color) in enumerate(policies):
        rows = [next(r for r in records if r['name'] == name and
                     r['policy'] == (first_policy if policy == 'baseline' else policy))
                for name in names]
        values = [(r['baseline'] if policy == 'baseline' else r['candidate'])
                  ['catalog']['expansions'] for r in rows]
        width = .72 / len(policies)
        axis.bar(positions + (index - (len(policies) - 1) / 2) * width,
                 values, width=width * .94,
                 label=label, color=color)
    axis.set(xticks=positions, xticklabels=['12 aller', '12 retour', '24 retour',
                                          '24 ordre', '24 repère'],
             ylabel='Unités de travail admises', ylim=(0, 1150000))
    for x in positions:
        axis.text(x, 1050000, 'arrivées' if x < 2 else 'quota', ha='center')
    axis.ticklabel_format(axis='y', style='plain')
    axis.grid(axis='y', alpha=.2)
    axis.set_axisbelow(True)
    axis.legend(ncol=len(policies), loc='upper center', bbox_to_anchor=(.5, -.12))
    figure.suptitle(title, fontsize=16)
    figure.text(.5, .91, 'Linux / Clang 22 Release · mêmes plafonds · aucun verdict CPU',
                ha='center', fontsize=10)
    figure.subplots_adjust(top=.85, bottom=.23)
    figure.savefig(output, dpi=140)
    plt.close(figure)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    data = json.loads(args.source.read_text(encoding='utf-8'))
    render(data['runs'], args.output, **data.get('visual', {}))
