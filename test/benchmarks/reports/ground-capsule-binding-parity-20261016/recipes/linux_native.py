from pathlib import Path
import hashlib
import json
import shlex
import shutil
import subprocess
import tempfile

ROOT=Path('/mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars')
OUT=ROOT/'build/ground-capsule-parity-20261016'
BASE=Path('/home/riege/rgn-cbs-adaptive-budget-20261012/candidate')
BUILD=BASE/'build'
LIVE=Path(tempfile.mkdtemp(prefix='rgn-capsule-binding-native-'))
identity=json.loads((ROOT/'build/ground-departure-profile-20261015/candidate.json').read_text())
sha=lambda path: hashlib.sha256(Path(path).read_bytes()).hexdigest()
assert sha(identity['archive'])==identity['archive_sha256']
head=subprocess.check_output(['git','-C',str(ROOT),'rev-parse','HEAD'],text=True).strip()
commands=subprocess.check_output(['ninja','-C',str(BUILD),'-t','commands','rgn.cbs-catalog-engine'],text=True).splitlines()
compile_template=shlex.split(next(c for c in commands if c.endswith(' -c '+str(BASE/'source/native/tests/cbs_catalog_engine_tests.cpp'))))
link_template=shlex.split(next(c for c in commands if ' -o native/tests/rgn.cbs-catalog-engine ' in c))[2:-2]
rows=[]
def run(args,label,timeout=180):
    result=subprocess.run(args,cwd=BUILD,capture_output=True,timeout=timeout)
    (LIVE/(label+'.log')).write_bytes(result.stdout+result.stderr)
    rows.append({'label':label,'command':args,'exit':result.returncode})
    assert result.returncode==0,(label,result.stderr.decode(errors='replace')[-2000:])
    print(label,'passed',flush=True)
    return result
try:
    obj=LIVE/'capsule-native.o'
    args=[v.replace(str(BASE/'source/native'),str(ROOT/'native')) for v in compile_template]
    args[args.index('-c')+1]=str(ROOT/'native/tests/reservation_arrival_engine_tests.cpp')
    args[args.index('-o')+1]=str(obj)
    args[args.index('-MF')+1]=str(obj)+'.d'
    run(args,'compile-native')
    binary=LIVE/'capsule-native'
    args=[identity['archive'] if v=='native/librgn_native.a' else str(obj) if v.endswith('cbs_catalog_engine_tests.cpp.o') else v for v in link_template]
    args[args.index('-o')+1]=str(binary)
    run(args,'link-native')
    run([str(binary),str(ROOT/'bindings/java/src/test/resources/reserved-capsules.csv')],'native-48')
    (LIVE/'identity.json').write_text(json.dumps({'head':head,'native_archive':identity,
       'binary_sha256':sha(binary),'source_sha256':sha(ROOT/'native/tests/reservation_arrival_engine_tests.cpp'),
       'fixture_sha256':sha(ROOT/'bindings/java/src/test/resources/reserved-capsules.csv'),
       'commands':rows},indent=2)+'\n')
finally:
    (LIVE/'commands.json').write_text(json.dumps(rows,indent=2)+'\n')
    shutil.copytree(LIVE,OUT/'linux-native',dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns('capsule-native','*.o','*.d'))
