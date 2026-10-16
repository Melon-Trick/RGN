from pathlib import Path
import hashlib
import json
import shutil
import subprocess
import zipfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
REPORT = ROOT / 'test/benchmarks/reports/assignment-zero-potentials-20261016'
REPORT.mkdir(parents=True, exist_ok=True)
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()

def copy(source, relative):
    target = REPORT / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)

def archive(name, folders=(), files=()):
    target = REPORT / name
    with zipfile.ZipFile(target, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as output:
        for folder, prefix in folders:
            for source in sorted(folder.rglob('*')):
                if source.is_file():
                    output.write(source, str(Path(prefix) / source.relative_to(folder)))
        for source, relative in files:
            output.write(source, relative)
    with zipfile.ZipFile(target) as output:
        assert output.testzip() is None, name
        for entry in output.infolist():
            if entry.filename.endswith('.json'):
                json.loads(output.read(entry).decode('utf-8-sig'))
    print(name, round(target.stat().st_size / 1048576, 2), 'MiB CRC/JSON verified', flush=True)

for name in ('reference.json', 'candidate.json', 'bench-runners.json', 'bench-build-commands.json',
             'strict-lint.json', 'strict-lint.log', 'complexity.json', 'complexity.log',
             'matrix-comparison.json', 'bounded-results.json',
             'rgn-zero-delta-clang-san.log', 'rgn-zero-delta-gcc-san.log'):
    copy(OUT / name, Path('receipts') / name)
for name in ('reference-campaign', 'final-campaign', 'profiles', 'profiles-final', 'matrix-final'):
    copy(OUT / name / 'summary.json', Path('summaries') / (name + '.json'))
for name in ('controlled-final', 'non-cbs-benchmarks'):
    data = json.loads((OUT / name / 'regression.json').read_text(encoding='utf-8'))
    copy(OUT / name / 'regression.json', Path('summaries') / (name + '.json'))
    assert data['passed'], name
archive('validation.zip', folders=[(OUT / name, name) for name in
        ('red', 'green', 'bounds', 'qualification', 'reference-build', 'candidate-build',
         'controlled-final', 'non-cbs-benchmarks') if (OUT / name).is_dir()],
        files=[(OUT / 'sanitizer_driver.cpp', 'sanitizer_driver.cpp')])
archive('ground-replays.zip', folders=[(OUT / name, name) for name in
        ('reference-campaign', 'final-campaign', 'matrix-final', 'bounded-campaign')])
for role, name in (('reference', 'profiles'), ('candidate', 'profiles-final')):
    archive('profiles-' + role + '.zip', folders=[(OUT / name, name)])

selected = []
for folder in ('arrival-subregion-contracts', 'reservation-timing-replays'):
    source = max((ROOT / 'build/Windows/editor/tools/editor' / folder).glob('run-*'), key=lambda path: path.stat().st_mtime)
    selected.append((source, folder))
archive('studio-replays.zip', folders=selected)
campaign = max((ROOT / 'build/Windows/editor/tools/editor/campaign-contracts').glob('*.zip'), key=lambda path: path.stat().st_mtime)
copy(campaign, 'studio-campaign-24.zip')
with zipfile.ZipFile(REPORT / 'studio-campaign-24.zip') as output:
    assert output.testzip() is None

recipes = REPORT / 'recipes'
recipes.mkdir(exist_ok=True)
for source in OUT.glob('*.py'):
    if source.name not in ('probe_trial.py', 'controlled.py', 'build_trial.py'):
        copy(source, Path('recipes') / source.name)
copy(OUT / 'policy.json', 'recipes/policy.json')
copy(OUT / 'qualify.ps1', 'recipes/qualify.ps1')

owned = subprocess.check_output(['git', 'diff', '--name-only'], cwd=ROOT, text=True).splitlines()
owned += ['native/tests/zero_delta_assignment_fixture.h']
identity = {'parent': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip(),
            'owned_source_sha256': {name: sha(ROOT / name) for name in owned if name.startswith('native/')},
            'studio_inputs': [{'path': str(source), 'summary_sha256': sha(source / 'summary.json')}
                              for source, _ in selected],
            'studio_campaign': {'path': str(campaign), 'sha256': sha(campaign)},
            'interruption': 'The first final controlled run on October 15 was interrupted without a complete retained report; not counted as a pass. The complete final control was rerun on October 16.'}
(REPORT / 'identity.json').write_text(json.dumps(identity, indent=2) + '\n', encoding='utf-8')
manifest = {path.relative_to(REPORT).as_posix(): sha(path) for path in sorted(REPORT.rglob('*'))
            if path.is_file() and path.name not in ('manifest.json', 'README.md')}
(REPORT / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
