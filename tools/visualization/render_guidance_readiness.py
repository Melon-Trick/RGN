"""Render native progress observations and distinguish observed terminal states from verdicts."""
import argparse
import csv
import json
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt


def render(observations: Path, output: Path, case_suffix: str = ''):
    cases = json.loads((observations / 'summary.json').read_text(encoding='utf-8'))
    cases = [case for case in cases if case['case'].endswith(case_suffix)]
    if not cases:
        raise ValueError('No native progress observations')
    fig, grid = plt.subplots(1, len(cases), figsize=(15, 4.5), sharex=True, sharey=True, squeeze=False)
    axes = grid[0]
    counts, verdicts = set(), set()
    maximum_seconds = 0.
    for ax, case in zip(axes, cases):
        folder = observations / case['case']
        report = json.loads((folder / 'report.json').read_text(encoding='utf-8'))
        counts.add(len(report['agents']))
        verdicts.add(report['navigation'])
        with (folder / 'progress.csv').open(encoding='utf-8') as stream:
            rows = [{key: int(value) for key, value in row.items()} for row in csv.DictReader(stream)]
        seconds = [row['step'] * report['time_step_s'] for row in rows]
        maximum_seconds = max(maximum_seconds, report['time_step_s'], max(seconds))
        for row in rows:
            if 'progressing' not in row:
                row['progressing'] = row['active'] - row['stalled']
        for key, label, color in [('fixed', 'Arrives/gares', '#168875'),
                                  ('stalled', 'Actifs stalled', '#d98224'),
                                  ('progressing', 'Actifs progressing', '#748596')]:
            ax.plot(seconds, [row[key] for row in rows], label=label, color=color)
        if all('moving' in row for row in rows):
            ax.plot(seconds, [row['moving'] for row in rows], linestyle='--',
                    color='#5363a1', label='Vitesse/accel. non nulles')
        event = 'attempts' if 'attempts' in rows[0] else 'publications'
        first = next((row for row in rows if row[event]), None)
        if first:
            ax.axvline(first['step'] * report['time_step_s'], color='#333333', linestyle=':',
                       label='Tentative' if event == 'attempts' else 'Publication')
        ax.set_title(case['case'].replace('-counterflow64-placement-guide', ''))
        ax.set_xlabel('Temps simule (s)')
        ax.set_ylim(0, len(report['agents']))
        ax.grid(alpha=.15)
    # Shared axes must cover every observed duration, including when the final
    # listed case terminates earlier. This affects presentation only.
    axes[0].set_xlim(0, maximum_seconds)
    axes[0].set_ylabel('Agents')
    legend = {}
    for ax in axes:
        handles, labels = ax.get_legend_handles_labels()
        legend.update(zip(labels, handles))
    fig.legend(legend.values(), legend.keys(), loc='lower center', ncol=min(5, len(legend)), frameon=False)
    fig.suptitle(', '.join(map(str, sorted(counts))) + ' agents / progression observee / verdicts ' + ', '.join(sorted(verdicts)))
    fig.tight_layout(rect=(0, .1, 1, .94))
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160)
    plt.close(fig)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--observations', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--case-suffix', default='')
    args = parser.parse_args()
    render(args.observations, args.output, args.case_suffix)
