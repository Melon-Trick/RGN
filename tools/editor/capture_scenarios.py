"""Exercise native editor imports, terrain edits and runner, then capture real GPU frames."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess


ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True, help='Directory containing both executables')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    suffix = '.exe' if os.name == 'nt' else ''
    editor = args.build.resolve() / ('beyond-the-stars.editor' + suffix)
    contracts = args.build.resolve() / ('beyond-the-stars.editor-tests' + suffix)
    fixture = ROOT / 'tools/editor/tests/fixtures/codec-roundtrip.btscase'
    entries = []

    def run(name, command):
        result = subprocess.run([str(value) for value in command], cwd=ROOT,
                                capture_output=True, timeout=180)
        (output / (name + '.log')).write_bytes(result.stdout + result.stderr)
        result.check_returncode()

    run('contracts', [contracts, ROOT / 'test/fixtures/recast-v1.6.0/dungeon.obj', fixture, output])
    run('input-contracts', [args.build.resolve() / ('beyond-the-stars.editor-input-tests' + suffix)])
    run('report-contracts', [args.build.resolve() / ('beyond-the-stars.editor-report-tests' + suffix),
                            ROOT / 'test/fixtures/recast-v1.6.0/dungeon.obj', output / 'reports'])
    for name, scene, steps, view in [('startup', None, 0, 'terrain'),
                               ('terrain', output / 'edited-terrain.json', 0, 'terrain'),
                               ('objects', output / 'object-gallery.json', 0, 'terrain'),
                               ('regions', output / 'recast-regions.json', 0, 'navigation'),
                               ('sculpted-regions', output / 'sculpted-regions.json', 0, 'navigation'),
                               ('sculpted-corridor', output / 'sculpted-corridor.json', 0, 'navigation'),
                               ('sculpted-mesh', output / 'sculpted-mesh.json', 0, 'navigation'),
                               ('avoidance', output / 'avoidance-crossing.json', 1200, 'navigation'),
                               ('minecraft', fixture, 0, 'navigation'),
                               ('agents', output / 'agent-gallery.json', 600, 'navigation'),
                               ('circle', output / 'agent-circle.json', 600, 'navigation'),
                               ('agent-properties', output / 'agent-gallery.json', 0, 'terrain'),
                               ('object-properties', output / 'object-gallery.json', 0, 'terrain'),
                               ('report-failure', output / 'reports/hill.json', 329, 'navigation'),
                               ('report-arrival', output / 'reports/flat.json', 1200, 'navigation'),
                               ('timeline-history', output / 'reports/hill.json', 329, 'navigation'),
                               ('capabilities', output / 'reports/jump-authorized.json', 0, 'terrain')]:
        image = output / (name + '.ppm')
        image.unlink(missing_ok=True)
        command = [editor] + ([scene] if scene else [])
        command.extend(['--steps', steps, '--view', view, '--capture', image])
        if name.endswith('-properties'):
            command.extend(['--inspect', name.split('-')[0]])
        if name == 'capabilities':
            command.extend(['--inspect', 'agent'])
        if name == 'timeline-history':
            command.extend(['--seek', 120])
        run(name, command)
        content = image.read_bytes()
        magic, dimensions, maximum, pixels = content.split(b'\n', 3)
        width, height = map(int, dimensions.split())
        if magic != b'P6' or maximum != b'255' or len(pixels) != width * height * 3:
            raise ValueError(f'{name}: malformed native framebuffer')
        colors = {pixels[index:index + 3] for index in range(0, len(pixels), 300)}
        if len(colors) < 8:
            raise ValueError(f'{name}: empty or uniform capture')
        entries.append({'case': name, 'steps': steps, 'width': width, 'height': height,
                        'sha256': hashlib.sha256(content).hexdigest()})
    report = {'platform': os.name, 'passed': True, 'captures': entries,
              'editor_sha256': hashlib.sha256(editor.read_bytes()).hexdigest(),
              'limit': 'Frame validity is automatic; visual correctness still requires image inspection.'}
    (output / 'capture-report.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
