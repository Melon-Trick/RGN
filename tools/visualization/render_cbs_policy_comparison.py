"""Render native catalog work/arrivals for isolated CBS policy experiments.

Input: [{"name": label, "runs": [{"name": id, "baseline": summary,
"candidate": summary}]}]. No simulation or performance verdict is produced.
"""
import argparse
import json
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def render(experiments, output, *,
           title='CBS · essais isolés à objectif et quotas conservés',
           comparison_labels=('Livré', 'Essai'),
           configuration_label='Linux · Clang 22 Release · CPU · comptes natifs, sans verdict temporel'):
    cases = [row['name'] for row in experiments[0]['runs']]
    if not cases or any([row['name'] for row in item['runs']] != cases for item in experiments):
        raise ValueError('Experiments must compare the same ordered cases')
    figure, axes = plt.subplots(len(experiments), len(cases), squeeze=False,
                                figsize=(3.6 * len(cases), max(4., 3.1 * len(experiments))),
                                facecolor='#f4f7fa')
    largest = max(summary['catalog']['expansions'] for item in experiments
                  for row in item['runs'] for summary in (row['baseline'], row['candidate']))
    for index, experiment in enumerate(experiments):
        for column, row in enumerate(experiment['runs']):
            axis = axes[index, column]
            summaries = (row['baseline'], row['candidate'])
            work = [summary['catalog']['expansions'] for summary in summaries]
            colors = ['#247b99' if summary['navigation'] == 'succeeded' else '#bd4558'
                      for summary in summaries]
            bars = axis.bar(np.arange(2), work, color=colors, width=.55)
            axis.set(ylim=(0, largest * 1.23), xticks=(0, 1),
                     xticklabels=comparison_labels, ylabel='Contrôles' if column == 0 else '')
            axis.ticklabel_format(axis='y', style='plain')
            axis.grid(axis='y', alpha=.15)
            axis.set_axisbelow(True)
            if index == 0:
                axis.set_title(row.get('label', row['name']), fontsize=10)
            for bar, summary in zip(bars, summaries):
                axis.text(bar.get_x() + bar.get_width() / 2, bar.get_height() + largest * .02,
                          f"{summary['catalog']['expansions']:,}\n"
                          f"{summary['arrived']} arrivées",
                          ha='center', va='bottom', fontsize=9)
    height_pixels = figure.get_figheight() * 140
    figure.suptitle(title, fontsize=17,
                   y=1 - 10 / height_pixels, va='top')
    figure.text(.5, 1 - 55 / height_pixels,
                configuration_label,
                ha='center', fontsize=10)
    figure.text(.5, 16 / height_pixels,
                'Bleu : arrivée vérifiée · rouge : refus au quota · échelle commune',
                ha='center', va='bottom', fontsize=10)
    figure.subplots_adjust(top=1 - 105 / height_pixels, bottom=80 / height_pixels,
                           left=.11, right=.98, hspace=.32, wspace=.36)
    for index, experiment in enumerate(experiments):
        box = axes[index, 0].get_position()
        figure.text(.024, box.y0 + box.height / 2, experiment['name'], rotation=90,
                    va='center', ha='center', fontsize=11)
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
