from pathlib import Path
import hashlib
import json
import shutil
import subprocess
import tarfile

OUT=Path(__file__).resolve().parent
ROOT=OUT.parents[1]
DEST=ROOT/'test/benchmarks/reports/ground-capsule-binding-parity-20261016'
DEST.mkdir(parents=True,exist_ok=True)
def text(path, content):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(content.replace('\r\n','\n').encode('utf-8'))
text(DEST/'.gitattributes','* -text\n.gitattributes text eol=lf\nREADME.md text eol=lf\n')
for name in ('summary.json','numeric-comparison.json'):
    text(DEST/name,(OUT/name).read_text(encoding='utf-8'))
for name in ('collect.py','linux_native.py','oracle_sanitizers.py','numeric_probe.py','analyze_numerics.py','review.py','retain.py'):
    text(DEST/'recipes'/name,(OUT/name).read_text(encoding='utf-8'))
shutil.copy2(OUT/'binding-parity.png',DEST/'binding-parity.png')
files={}
for directory in ('qualification','final','linux-native','linux-attempts','oracle-sanitizers','numerics','review'):
    for path in (OUT/directory).rglob('*'):
        if path.is_file() and path.suffix not in ('.o','.obj','.exe','.d') and path.name not in ('probe','capsule-native'):
            files[path.relative_to(OUT).as_posix()]=path
for name in ('windows-native.log','windows-input-original.csv','initial-parity.json'):
    files[name]=OUT/name
archive_members={}
archive=DEST/'validation.tar.xz'
with tarfile.open(archive,'w:xz') as target:
    for name,path in sorted(files.items()):
        content=path.read_bytes()
        archive_members[name]=hashlib.sha256(content).hexdigest()
        target.add(path,arcname=name,recursive=False)
with tarfile.open(archive,'r:xz') as target:
    assert set(target.getnames())==set(archive_members)
    for member in target:
        assert hashlib.sha256(target.extractfile(member).read()).hexdigest()==archive_members[member.name]
text(DEST/'archive-members.json',json.dumps(archive_members,indent=2)+'\n')
sources=['.gitattributes','bindings/java/src/test/java/fr/vriege/rgn/JavaBindingTestSuite.java',
         'bindings/java/src/test/java/fr/vriege/rgn/JavaCapsuleReservationsTest.java',
         'bindings/java/src/test/resources/reserved-capsules.csv',
         'native/tests/CMakeLists.txt','native/tests/reservation_arrival_engine_tests.cpp',
         'native/tests/c_api_capsule_reservations_tests.c','native/tests/reserved_capsule_cases.h',
         'tools/test/development.json','tools/test/DEVELOPMENT.md',
         'tools/visualization/render_capsule_binding_parity.py']
identity={'base_head':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
          'source_text_sha256':{name:hashlib.sha256((ROOT/name).read_text(encoding='utf-8').replace('\r\n','\n').encode()).hexdigest() for name in sources},
          'production_source_diff':subprocess.check_output(['git','diff','--name-only','--','native/src','native/include','native/internal','config','bindings/java/src/main','tools/editor/src'],cwd=ROOT,text=True).splitlines(),
          'windows_native_archive_sha256':hashlib.sha256((ROOT/'build/Windows/editor/native/librgn_native.a').read_bytes()).hexdigest(),
          'linux_native':json.loads((OUT/'linux-native/identity.json').read_text()),
          'qualification':'final/20261016-130356-ccd3d97b',
          'review':json.loads((OUT/'review/review.json').read_text())}
assert not identity['production_source_diff']
text(DEST/'identity.json',json.dumps(identity,indent=2)+'\n')
print('retained',len(archive_members),'verified archive members;',archive.stat().st_size,'bytes',flush=True)
