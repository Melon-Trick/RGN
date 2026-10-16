from pathlib import Path
import hashlib
import json
import os
import re
import subprocess

if os.name=='nt':
    ROOT=Path(__file__).resolve().parents[2]
    role='windows'
else:
    ROOT=Path('/mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars')
    role='linux'
OUT=ROOT/'build/ground-capsule-parity-20261016'
WORK=OUT/'numerics'/role if role=='windows' else Path('/tmp/rgn-capsule-numerics-20261016')
WORK.mkdir(parents=True,exist_ok=True)
source=(ROOT/'native/tests/reservation_arrival_engine_tests.cpp').read_text()
source='#include <bit>\n'+source
source=re.sub(r'        execute\((?:false, 1|false|true)\);\n','',source)
source=source.replace('while (read_capsule_case(source.get(), &fixture) == 9) {',
                     'while (read_capsule_case(source.get(), &fixture) == 9) {\n                if (fixture.id < 12 || fixture.id > 15) continue;')
source=source.replace('cases == 48','cases == 4')
marker='            trace = capsule_trace_hash(trace, point.data());'
assert marker in source
source=source.replace(marker,marker+'''
            std::cout << "point " << frame << ' ' << i << ' '
                      << std::bit_cast<std::uint32_t>(point[0]) << ' '
                      << std::bit_cast<std::uint32_t>(point[1]) << ' '
                      << std::bit_cast<std::uint32_t>(point[2]) << '\\n';
''')
probe=WORK/'probe.cpp';probe.write_bytes(source.encode())
obj=WORK/'probe.o';binary=WORK/('probe.exe' if role=='windows' else 'probe')
if role=='windows':
    BUILD=ROOT/'build/Windows/editor'
    compiler='C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe'
    compile=[compiler,'-O3','-DNDEBUG','-std=gnu++20','-DRGN_HAS_GROUND=1','-DRGN_HAS_AVOIDANCE=1',
             '-I'+str(ROOT/'native/include'),'-I'+str(ROOT/'native/tests'),'-c',str(probe),'-o',str(obj)]
    link=[compiler,'-O3','-DNDEBUG','-static','-static-libgcc','-static-libstdc++',str(obj),'-o',str(binary),
          'native/librgn_native.a','native/tests/librgn_test_support.a','native/librgn_native.a',
          '-lkernel32','-luser32','-lgdi32','-lwinspool','-lshell32','-lole32','-loleaut32','-luuid','-lcomdlg32','-ladvapi32']
else:
    BUILD=Path('/home/riege/rgn-cbs-adaptive-budget-20261012/candidate/build')
    previous=json.loads((OUT/'linux-native/identity.json').read_text())['commands']
    compile=next(row['command'] for row in previous if row['label']=='compile-native').copy()
    compile[compile.index('-c')+1]=str(probe)
    compile[compile.index('-o')+1]=str(obj)
    compile[compile.index('-MF')+1]=str(obj)+'.d'
    compile.insert(1,'-I'+str(ROOT/'native/tests'))
    original=next(row['command'] for row in previous if row['label']=='link-native')
    link=[str(obj) if item.endswith('capsule-native.o') else item for item in original]
    link[link.index('-o')+1]=str(binary)
rows=[]
try:
    for label,args in [('compile',compile),('link',link),('observations',[str(binary),str(ROOT/'bindings/java/src/test/resources/reserved-capsules.csv')])]:
        result=subprocess.run(args,cwd=BUILD,capture_output=True,timeout=180)
        (WORK/(label+'.log')).write_bytes(result.stdout+result.stderr)
        rows.append({'label':label,'command':args,'exit':result.returncode})
        assert result.returncode==0,(label,result.stderr.decode(errors='replace')[-1200:])
        print(role,label,'passed',flush=True)
finally:
    (WORK/'commands.json').write_text(json.dumps(rows,indent=2)+'\n')
    (WORK/'identity.json').write_text(json.dumps({'probe_source_sha256':hashlib.sha256(probe.read_bytes()).hexdigest(),
       'input_sha256':hashlib.sha256((ROOT/'bindings/java/src/test/resources/reserved-capsules.csv').read_bytes()).hexdigest()},indent=2)+'\n')
    if role=='linux':
        import shutil
        shutil.copytree(WORK,OUT/'numerics/linux',dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns('probe','*.o','*.d'))
