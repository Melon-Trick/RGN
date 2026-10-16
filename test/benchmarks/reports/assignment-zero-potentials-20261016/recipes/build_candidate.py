from pathlib import Path
import hashlib
import json
import shlex
import shutil
import subprocess
import tempfile

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
BASE = Path('/home/riege/rgn-cbs-adaptive-budget-20261012/candidate')
BUILD = BASE / 'build'
DEST = Path('/home/riege/rgn-ground-departure-profile-20261015/final')
DEST.mkdir(parents=True, exist_ok=True)
LIVE = Path(tempfile.mkdtemp(prefix='rgn-zero-delta-build-'))
reference = json.loads((OUT / 'reference.json').read_text())
sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()
commands = subprocess.check_output(['ninja', '-C', str(BUILD), '-t', 'commands', 'rgn.editor-report'], text=True).splitlines()
source = 'native/src/motion/control/navigation_cbs_reservations.cpp'
command = shlex.split(next(c for c in commands if c.endswith(' -c ' + str(BASE / 'source' / source))))
args = [v.replace(str(BASE / 'source/native'), str(ROOT / 'native')) for v in command]
# Compile the integrated source, not the private prototype shadow.
obj = DEST / 'navigation_cbs_reservations.cpp.o'
args[args.index('-o') + 1] = str(obj)
args[args.index('-MF') + 1] = str(obj) + '.d'
result = subprocess.run(args, cwd=BUILD, capture_output=True, timeout=300)
(LIVE / 'compile.log').write_bytes(result.stdout + result.stderr)
assert result.returncode == 0, result.stderr.decode(errors='replace')[-2000:]
formation_source = 'native/src/planning/coordination/navigation_formation.cpp'
formation_template = shlex.split(next(c for c in commands if c.endswith(' -c ' + str(BASE / 'source' / formation_source))))
formation_args = [v.replace(str(BASE / 'source/native'), str(ROOT / 'native')) for v in formation_template]
formation_object = DEST / 'navigation_formation.cpp.o'
formation_args[formation_args.index('-o') + 1] = str(formation_object)
formation_args[formation_args.index('-MF') + 1] = str(formation_object) + '.d'
formation_result = subprocess.run(formation_args, cwd=BUILD, capture_output=True, timeout=240)
(LIVE / 'formation.log').write_bytes(formation_result.stdout + formation_result.stderr)
assert formation_result.returncode == 0, formation_result.stderr.decode(errors='replace')[-2000:]
archive = DEST / 'native.a'
shutil.copy2(reference['native_archive'], archive)
subprocess.run(['ar', 'r', str(archive), str(obj), str(formation_object)], check=True)
link = [str(archive) if a == reference['native_archive'] else a for a in reference['link_command']]
binary = DEST / 'report'
link[link.index('-o') + 1] = str(binary)
result = subprocess.run(link, cwd=BUILD, capture_output=True, timeout=240)
(LIVE / 'link.log').write_bytes(result.stdout + result.stderr)
assert result.returncode == 0
identity = {'path': str(binary), 'sha256': sha(binary), 'archive': str(archive), 'archive_sha256': sha(archive), 'reference': reference['sha256'], 'compile_command': args, 'formation_compile_command': formation_args, 'link_command': link, 'headers': {str(p.relative_to(ROOT)): sha(p) for p in (ROOT / 'native/internal/rgn/framework/assignment').glob('*.h')}}
(OUT / 'candidate.json').write_text(json.dumps(identity, indent=2) + '\n')
shutil.copytree(LIVE, OUT / 'candidate-build', dirs_exist_ok=True)
print('trial built', identity['sha256'], flush=True)
