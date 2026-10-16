from pathlib import Path
import json
import subprocess

ROOT = Path('/mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars')
OUT = ROOT / 'build/ground-capsule-parity-20261016/review'
OUT.mkdir(exist_ok=True)
config = {'Checks': '-*,readability-function-cognitive-complexity', 'WarningsAsErrors': '',
          'CheckOptions': {'readability-function-cognitive-complexity.Threshold': '0',
                           'readability-function-cognitive-complexity.DescribeBasicIncrements': 'false'}}
rows=[]
for name, standard in [('reservation_arrival_engine_tests.cpp', 'c++20'),
                       ('c_api_capsule_reservations_tests.c', 'c11')]:
    suffix=['--', '-std='+standard, '-DRGN_HAS_GROUND=1', '-DRGN_HAS_AVOIDANCE=1',
            '-I'+str(ROOT/'native/include'), '-I'+str(ROOT/'native/tests/include')]
    for kind, options in [('strict', ['--config-file='+str(ROOT/'.clang-tidy')]),
                           ('complexity', ['--config='+json.dumps(config)])]:
        args=['clang-tidy-22', str(ROOT/'native/tests'/name), *options, *suffix]
        run=subprocess.run(args, capture_output=True, timeout=180)
        (OUT/(name+'.'+kind+'.log')).write_bytes(run.stdout+run.stderr)
        rows.append({'file':name,'kind':kind,'command':args,'exit':run.returncode})
        print(name,kind,run.returncode,flush=True)
(OUT/'review.json').write_text(json.dumps(rows,indent=2)+'\n')
