from pathlib import Path
import json
import subprocess

root = Path.cwd()
out = root / 'build/cbs-closed-departure-20261009'
old = out / 'reference/rgn/motion/control/cbs/relative_bands/delay_bands.h'
old.parent.mkdir(parents=True, exist_ok=True)
old.write_bytes(subprocess.check_output(['git', 'show',
    'HEAD:native/internal/rgn/motion/control/cbs/relative_bands/delay_bands.h']))
source = out / 'probe.cpp'
source.write_text('''#include "cbs_departure_propagation_fixture.h"
#include <exception>
#include <iostream>
int main() {
    try { cbs_test::departure_propagation::verify(); }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
'''.replace("<< '\n';", "<< '\\n';"))
compiler = 'C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe'
rows = []
for phase in ('reference', 'candidate'):
    binary = out / (phase + '.exe')
    args = [compiler, '-std=c++20', '-O2', '-Wall', '-Wextra', '-Werror']
    if phase == 'reference':
        args.extend(['-I', str(out / 'reference')])
    args.extend(['-I', 'native/include', '-I', 'native/internal', '-I', 'native/tests',
                 str(source), '-o', str(binary)])
    build = subprocess.run(args, cwd=root, text=True, capture_output=True)
    (out / (phase + '-build.log')).write_text(build.stdout + build.stderr)
    assert build.returncode == 0, build.stderr
    run = subprocess.run([str(binary)], text=True, capture_output=True)
    output = run.stdout + run.stderr
    (out / (phase + '.log')).write_text(output)
    assert run.returncode == (1 if phase == 'reference' else 0), output
    if phase == 'reference':
        assert 'only one charged sweep' in output
    rows.append({'phase': phase, 'compile': args, 'returncode': run.returncode, 'output': output})
(out / 'red-green.json').write_text(json.dumps(rows, indent=2) + '\n')
print('Reference fails redundant-sweep regression; candidate passes independent unary-hole oracle')
