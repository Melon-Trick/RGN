from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import collections
import hashlib
import json
import re
import shlex
import shutil
import subprocess
import tempfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
BASE = Path('/home/riege/rgn-cbs-adaptive-budget-20261012/candidate')
BUILD = BASE / 'build'
DEST = Path('/home/riege/rgn-ground-departure-profile-20261015/reference')
DEST.mkdir(parents=True, exist_ok=True)
LIVE = Path(tempfile.mkdtemp(prefix='rgn-departure-build-'))
old = json.loads((ROOT / 'build/ground-arrival-approach-20261015/identity.json').read_text())
sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()
assert sha(old['path']) == old['sha256']
assert sha(old['candidate_archive']) == old['candidate_archive_sha256']
commit = subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], text=True).strip()
assert commit.startswith('509f1a0d')
commands = subprocess.check_output(['ninja', '-C', str(BUILD), '-t', 'commands', 'rgn.editor-report'], text=True).splitlines()
changed = set(json.loads((OUT / 'changed.json').read_text()))
headers = {str(BASE / 'source' / p) for p in changed if p.endswith('.h')}
deps = subprocess.check_output(['ninja', '-C', str(BUILD), '-t', 'deps'], text=True)
dependent = set()
for block in re.split(r'\n\n', deps):
    lines = block.splitlines()
    if lines and any(line.strip() in headers for line in lines[1:]):
        dependent.add(lines[0].split(': #deps')[0])
link = shlex.split(next(c for c in commands if ' -o tools/editor/rgn.editor-report ' in c))[2:-2]
archives = [a for a in link if a.startswith('tools/editor/') and a.endswith('.a')]
replacements = {'native/librgn_native.a': old['candidate_archive']}
starting = {'tools/editor/librgn_editor_simulation.a': old['editor_archive']}
starting.update({name: value['path'] for name, value in old['additional_editor_archives'].items()})
members = {a: collections.Counter(subprocess.check_output(['ar', 't', starting.get(a, str(BUILD / a))], text=True).splitlines()) for a in archives}
jobs = []
records = []

def compile_job(job):
    obj, source, archive, output, args = job
    result = subprocess.run(args, cwd=BUILD, capture_output=True, timeout=240)
    (LIVE / (output.parent.name + '-' + output.name + '.log')).write_bytes(result.stdout + result.stderr)
    row = {'source': source, 'object': obj, 'archive': archive, 'output': str(output), 'command': args, 'exit': result.returncode, 'source_sha256': sha(ROOT / source)}
    print(source, result.returncode, flush=True)
    assert result.returncode == 0, result.stderr.decode(errors='replace')[-2000:]
    return row

def compile_arguments(template, source, output):
    args = [v.replace(str(BASE / 'source/native'), str(ROOT / 'native')).replace(str(BASE / 'source/tools/editor'), str(ROOT / 'tools/editor')).replace(str(BASE / 'source/test/lab'), str(ROOT / 'test/lab')) for v in template]
    output.parent.mkdir(parents=True, exist_ok=True)
    args[args.index('-c') + 1] = str(ROOT / source)
    args[args.index('-o') + 1] = str(output)
    args[args.index('-MF') + 1] = str(output) + '.d'
    return args

try:
    for command in commands:
        args = shlex.split(command)
        if '-c' not in args or '-o' not in args:
            continue
        obj = args[args.index('-o') + 1]
        source_path = Path(args[args.index('-c') + 1])
        if not source_path.is_relative_to(BASE / 'source'):
            continue
        source = source_path.relative_to(BASE / 'source').as_posix()
        if obj not in dependent and source not in changed:
            continue
        owner = next((a for a in archives if Path(obj).name in members[a]), None)
        if owner is None and obj not in link:
            continue
        if owner:
            assert members[owner][Path(obj).name] == 1
        output = DEST / (Path(owner).stem if owner else 'main') / Path(obj).name
        jobs.append((obj, source, owner, output, compile_arguments(args, source, output)))
    template = shlex.split(next(c for c in commands if c.endswith(' -c ' + str(BASE / 'source/tools/editor/src/scene/document.cpp'))))
    source = 'tools/editor/src/scene/reservation_settings.cpp'
    output = DEST / 'librgn_editor_scene' / 'reservation_settings.cpp.o'
    jobs.append(('new', source, 'tools/editor/librgn_editor_scene.a', output, compile_arguments(template, source, output)))
    print('objects to rebuild', len(jobs), flush=True)
    with ThreadPoolExecutor(max_workers=2) as pool:
        records = list(pool.map(compile_job, jobs))
    archive_records = {}
    for archive in archives:
        selected = [r for r in records if r['archive'] == archive]
        if not selected:
            replacements[archive] = starting.get(archive, str(BUILD / archive))
            continue
        target = DEST / Path(archive).name
        shutil.copy2(starting.get(archive, str(BUILD / archive)), target)
        subprocess.run(['ar', 'r', str(target), *[r['output'] for r in selected]], check=True)
        replacements[archive] = str(target)
        archive_records[archive] = {'path': str(target), 'sha256': sha(target), 'objects': [r['output'] for r in selected]}
    replacements.update({r['object']: r['output'] for r in records if r['archive'] is None})
    args = [replacements.get(a, a) for a in link]
    binary = DEST / 'report'
    args[args.index('-o') + 1] = str(binary)
    result = subprocess.run(args, cwd=BUILD, capture_output=True, timeout=240)
    (LIVE / 'link.log').write_bytes(result.stdout + result.stderr)
    assert result.returncode == 0, result.stderr.decode(errors='replace')[-3000:]
    identity = {'commit': commit, 'path': str(binary), 'sha256': sha(binary), 'native_archive': old['candidate_archive'], 'native_sha256': sha(old['candidate_archive']), 'previous_runner': old['path'], 'previous_sha256': old['sha256'], 'archives': archive_records, 'objects': records, 'link_command': args}
    (OUT / 'reference.json').write_text(json.dumps(identity, indent=2) + '\n')
finally:
    (LIVE / 'objects.json').write_text(json.dumps(records, indent=2) + '\n')
    shutil.copytree(LIVE, OUT / 'reference-build', dirs_exist_ok=True)
