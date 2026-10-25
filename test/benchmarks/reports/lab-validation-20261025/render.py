"""Compare recorded Lab refusals without recomputing navigation or relaxing criteria."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use('Agg')
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('windows', type=Path)
    parser.add_argument('linux', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--configuration', required=True)
    args = parser.parse_args()
    runs = [{p.parent.name: json.loads(p.read_text(encoding='utf-8'))
             for p in folder.glob('artifacts/*/summary.json')}
            for folder in (args.windows, args.linux)]
    if not runs[0] or runs[0].keys() != runs[1].keys():
        raise ValueError('Expected matching nonempty native Lab summaries')
    contracts = {
        'clearance_meets_expectation': ('minimum_observed_clearance', 'minimum_observed_clearance', 'm'),
        'failed_replans_within_limit': ('failed_replans', 'maximum_failed_replans', 'refus'),
    }
    panels = []
    for name in sorted(runs[0]):
        records = [run[name] for run in runs]
        failures = [{key for key, passed in record['checks'].items() if not passed}
                    for record in records]
        if failures[0] != failures[1]:
            raise ValueError(f'Different failure causes: {name}')
        for key in sorted(failures[0]):
            if key not in contracts:
                raise ValueError(f'Unsupported diagnostic metric: {key}')
            metric, expectation, unit = contracts[key]
            threshold = records[0]['expectations'][expectation]
            if threshold != records[1]['expectations'][expectation]:
                raise ValueError(f'Different native criteria: {name}')
            panels.append((name, unit, threshold,
                           [record['metrics'][metric] for record in records]))
    if not panels:
        raise ValueError('No recorded refusal to render')
    limits = {unit: max([value for _, u, threshold, values in panels if u == unit
                        for value in [threshold, *values]]) for _, unit, _, _ in panels}
    figure, axes = plt.subplots(1, len(panels), figsize=(4 * len(panels), 3.7),
                               constrained_layout=True, squeeze=False)
    for axis, (name, unit, threshold, values) in zip(axes[0], panels):
        axis.bar(['Windows', 'Linux'], values, color=['#2878a4', '#29856b'])
        axis.axhline(threshold, color='#ae453e', linestyle='--', label=f'Seuil : {threshold:g}')
        for position, value in enumerate(values):
            axis.annotate(f'{value:.4g}', (position, value), xytext=(0, 4),
                          textcoords='offset points', ha='center', fontsize=9)
        axis.set(title=name.removeprefix('rgn.lab-'), ylabel=unit,
                 ylim=(0, max(limits[unit] * 1.2, 1e-9)))
        axis.grid(axis='y', alpha=.15)
        axis.legend(fontsize=8, loc='upper right')
    figure.suptitle('Lab optionnel : critères refusés conservés')
    figure.supxlabel(args.configuration + '\nBarres : mesure native · pointillés rouges : critère d’origine')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(args.output, dpi=150)
    plt.close(figure)


if __name__ == '__main__':
    main()
