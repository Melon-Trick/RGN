from pathlib import Path
import hashlib
import json
import shlex
import subprocess

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
BASE = Path('/home/riege/rgn-cbs-adaptive-budget-20261012/candidate')
BUILD = BASE / 'build'
CACHE = Path('/home/riege/rgn-ground-arrival-subregions-20261015/benchmarks')
DEST = Path('/home/riege/rgn-ground-departure-profile-20261015/benchmarks')
DEST.mkdir(parents=True, exist_ok=True)
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
previous = json.loads((ROOT / 'build/ground-arrival-approach-20261015/bench-runners.json').read_text())
for name, value in previous['protected'].items():
    assert sha(ROOT / name) == value, name
ref = json.loads((OUT / 'reference.json').read_text())
final = json.loads((OUT / 'candidate.json').read_text())
archives = {'reference': {'path': ref['native_archive'], 'sha256': ref['native_sha256']},
            'candidate': {'path': final['archive'], 'sha256': final['archive_sha256']}}
for value in archives.values():
    assert sha(Path(value['path'])) == value['sha256']
identity = {'scope': '21 historical contracts; identical retained harness objects and protected inputs',
            'archives': archives, 'protected': previous['protected'], 'objects': {}, 'binaries': {}}
commands = subprocess.check_output(['ninja', '-C', str(BUILD), '-t', 'commands'], text=True).splitlines()
objects = {}
receipts = []
entries = [line.split('|') for line in (BUILD / 'native/benchmarks/benchmark-manifest-Release.txt').read_text().splitlines()]
assert len(entries) == 20
for name, executable in entries:
    target = Path(executable).name
    link = shlex.split(next(c for c in commands if ' -o native/benchmarks/' + target + ' ' in c))[2:-2]
    for obj in [arg for arg in link if arg.endswith('.o')]:
        if obj not in objects:
            cached = CACHE / (name + '-' + Path(obj).name)
            assert cached.is_file(), cached
            objects[obj] = str(cached)
            identity['objects'][obj] = {'path': str(cached), 'sha256': sha(cached)}
    identity['binaries'][name] = {}
    for role, archive in archives.items():
        runner = DEST / (role + '-' + target)
        args = [archive['path'] if a == 'native/librgn_native.a' else objects.get(a, a) for a in link]
        args[args.index('-o') + 1] = str(runner)
        result = subprocess.run(args, cwd=BUILD, capture_output=True, timeout=120)
        (OUT / ('link-' + name + '-' + role + '.log')).write_bytes(result.stdout + result.stderr)
        receipts.append({'name': name, 'role': role, 'command': args, 'exit': result.returncode})
        assert result.returncode == 0
        identity['binaries'][name][role] = {'path': str(runner), 'sha256': sha(runner), 'arguments': []}
    print(name, 'linked', flush=True)
identity['binaries']['link-publication'] = {
    role: {**value, 'arguments': ['--link-publication']}
    for role, value in identity['binaries']['multi-domain'].items()}
(OUT / 'bench-runners.json').write_text(json.dumps(identity, indent=2) + '\n')
(OUT / 'bench-build-commands.json').write_text(json.dumps(receipts, indent=2) + '\n')
