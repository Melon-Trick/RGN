from pathlib import Path
import hashlib
import json
import shutil
import subprocess
import tarfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
REPORT = ROOT / 'test/benchmarks/reports/ground-capsule-reservations-20261016'
REPORT.mkdir(parents=True, exist_ok=True)
win = ROOT / 'build/Windows/editor/tools/editor/capsule-reservation-contracts/rgn-capsule-reservations-7p_nzy5a'
linux = next((OUT / 'linux').glob('rgn-capsule-reservations-*'))
qualification = next((OUT / 'qualification').glob('*/regression.json'))
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
assert json.loads(qualification.read_text())['passed']
assert json.loads((OUT / 'oracle-recheck.json').read_text())['passed']

def copy(source, relative):
    target = REPORT / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)

def archive(name, folders):
    expected = {}
    with tarfile.open(REPORT / name, 'w:xz', preset=3) as output:
        for folder, prefix in folders:
            for path in sorted(folder.rglob('*')):
                if path.is_file():
                    relative = (Path(prefix) / path.relative_to(folder)).as_posix()
                    expected[relative] = sha(path)
                    output.add(path, arcname=relative, recursive=False)
    with tarfile.open(REPORT / name, 'r:xz') as output:
        actual = {}
        for entry in output.getmembers():
            if entry.isfile():
                data = output.extractfile(entry).read()
                actual[entry.name] = hashlib.sha256(data).hexdigest()
                if entry.name.endswith('.json'):
                    json.loads(data.decode('utf-8-sig'))
    assert actual == expected
    print(name, len(actual), 'members readback verified', round((REPORT / name).stat().st_size / 1048576, 2), 'MiB', flush=True)

archive('campaigns.tar.xz', [(win, 'windows-37'), (linux, 'linux-37'),
        (OUT / 'campaign', 'historical-and-window5'), (OUT / 'campaign-10', 'window10-simulation30'),
        (OUT / 'windows', 'window-probes'), (OUT / 'windows60', 'long-replay')])
archive('validation.tar.xz', [(qualification.parent, 'qualification')])
for role, folder in (('windows', win), ('linux', linux)):
    copy(folder / 'summary.json', 'summaries/' + role + '-37.json')
for folder in ('campaign', 'campaign-10', 'windows', 'windows60'):
    copy(OUT / folder / 'summary.json', 'summaries/' + folder + '.json')
for name in ('oracle-recheck.json', 'oracle-windows.log', 'oracle-linux.log'):
    copy(OUT / name, 'receipts/' + name)
for path in OUT.glob('*.py'):
    copy(path, 'recipes/' + path.name)

owned = [name for name in subprocess.check_output(['git', 'diff', '--name-only'], cwd=ROOT, text=True).splitlines()
         if name.startswith('tools/')]
owned += ['tools/editor/tests/capsule_reservations.py', 'tools/editor/tests/upright_capsule_audit.py',
          'tools/editor/tests/upright_capsule_contracts.py']
native_identity = json.loads((ROOT / 'build/ground-departure-profile-20261015/candidate.json').read_text())
identity = {'parent': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip(),
            'native': native_identity, 'windows_runner_sha256': sha(ROOT / 'build/Windows/editor/tools/editor/rgn.editor-report.exe'),
            'owned_source_text_sha256': {name: hashlib.sha256((ROOT / name).read_text(encoding='utf-8').encode()).hexdigest() for name in owned},
            'windows_cases': 37, 'linux_cases': 37, 'arrivals_each': 296,
            'final_oracle_rechecks': 74, 'source_scenes_identical_across_platforms': True,
            'native_cpp_changes': False, 'inherited_native_evidence': '../assignment-zero-potentials-20261016/README.md'}
(REPORT / 'identity.json').write_text(json.dumps(identity, indent=2) + '\n', encoding='utf-8', newline='\n')
print('capsule identities retained', flush=True)
