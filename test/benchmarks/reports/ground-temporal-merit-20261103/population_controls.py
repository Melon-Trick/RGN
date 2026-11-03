"""Replay exact retained 2/8/16 controls against the already validated final image."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tarfile
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
OWNER = ROOT / 'build/ground-selection-ablation-20261103'
platform = 'windows' if os.name == 'nt' else 'linux'
out = OWNER / ('population-final-' + platform) if os.name == 'nt' else Path('/tmp/rgn-ground-population-final-20261103')
out.mkdir()
runner = ROOT / ('build/Windows/editor/tools/editor/rgn.editor-report.exe' if os.name == 'nt'
                 else 'build/Linux/editor-headless/tools/editor/rgn.editor-report')
image = hashlib.sha256(runner.read_bytes()).hexdigest()
identity = json.loads((OWNER / ('quality-final-' + platform) / 'identity.json').read_text())
assert image == identity['image_sha256']
sys.path[:0] = [str(ROOT / 'modules/rgn-studio/tests'), str(ROOT / 'modules/rgn-studio')]
from crowd_audit import audit
from campaign.outcomes import summarize_outcomes
env = os.environ.copy()
if os.name == 'nt':
    env['PATH'] = 'C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin;' + env['PATH']
scenes = {}
wanted = {f'capture/population/population-{n}-counterflow/linux/scene.json': n for n in (2, 8, 16)}
with tarfile.open(ROOT / 'test/benchmarks/reports/ground-historical-current-20261103/evidence.tar.xz', 'r|xz') as source:
    for entry in source:
        if entry.name in wanted:
            scenes[wanted[entry.name]] = source.extractfile(entry).read()
assert len(scenes) == 3
rows, entries = [], []
destination = out / ('population-controls-' + platform + '.zip')
with zipfile.ZipFile(destination, 'x', compression=zipfile.ZIP_LZMA) as archive:
    for count in (2, 8, 16):
        work = out / str(count)
        work.mkdir()
        raw = scenes[count]
        (work / 'scene.json').write_bytes(raw)
        command = [str(runner), str(work / 'scene.json'), str(work / 'report.json'), '1800']
        with (work / 'run.log').open('wb') as log:
            result = subprocess.run(command, cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=120)
        data = json.loads((work / 'report.json').read_text())
        row = dict(count=count, image_sha256=image, source_sha256=hashlib.sha256(raw).hexdigest(),
                   command=command, returncode=result.returncode, navigation=data['navigation'],
                   steps=data['steps'], **audit(data, json.loads(raw)), **summarize_outcomes(data['agents']))
        assert row['safety_passed'] and hashlib.sha256(runner.read_bytes()).hexdigest() == image
        if count == 2:
            assert result.returncode == 3 and row['arrived'] == 2 and data['navigation'] == 'succeeded'
        else:
            assert result.returncode == 1 and data['navigation'] == 'failed'
            assert {a['first_failure']['code'] for a in data['agents'] if a['first_failure']} == {'stalled'}
        (work / 'summary.json').write_text(json.dumps(row, indent=2), encoding='utf-8')
        for path in sorted(work.iterdir()):
            payload = path.read_bytes()
            name = str(count) + '/' + path.name
            archive.writestr(name, payload)
            entries.append(dict(path=name, bytes=len(payload), sha256=hashlib.sha256(payload).hexdigest()))
        rows.append(row)
        print(json.dumps(dict(count=count, navigation=row['navigation'], steps=row['steps'], safe=row['safety_passed'])), flush=True)
with zipfile.ZipFile(destination) as archive:
    for entry in entries:
        raw = archive.read(entry['path'])
        assert len(raw) == entry['bytes'] and hashlib.sha256(raw).hexdigest() == entry['sha256']
manifest = dict(image_sha256=image, archive_sha256=hashlib.sha256(destination.read_bytes()).hexdigest(),
                entries=entries, rows=rows)
manifest_path = out / ('population-controls-' + platform + '.json')
manifest_path.write_text(json.dumps(manifest, indent=2), encoding='utf-8')
shutil.copyfile(destination, HERE / destination.name)
shutil.copyfile(manifest_path, HERE / manifest_path.name)
assert out.resolve() == ((OWNER / ('population-final-' + platform)).resolve() if os.name == 'nt'
                         else Path('/tmp/rgn-ground-population-final-20261103'))
shutil.rmtree(out)
