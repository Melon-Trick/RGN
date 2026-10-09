import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
header = Path('rgn/motion/control/cbs/pairs/pair_estimate_slots.h')
baseline = (ROOT / 'native/internal' / header).read_text(encoding='utf-8')
needle = 'if (!maximum)\n'
assert baseline.count(needle) == 1
shadow = OUT / 'warm-zero-mutant' / header
shadow.parent.mkdir(parents=True, exist_ok=True)
shadow.write_text(baseline.replace(needle, 'if (!maximum && entries_.empty())\n'), encoding='utf-8')
flags = ['-O3', '-DNDEBUG', '-std=c++20', '-Wall', '-Wextra', '-Wpedantic', '-Wconversion',
         '-Wshadow', '-Wformat=2', '-Wundef', '-Wsign-conversion', '-Wnon-virtual-dtor',
         '-Woverloaded-virtual', '-Wold-style-cast', '-Wnull-dereference', '-Wdouble-promotion', '-Werror']
compiler = 'C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin/g++.exe'
rows = []
for label, includes, expected in (
    ('current', [], 0), ('warm-zero-mutant', [OUT / 'warm-zero-mutant'], 1)):
    target = OUT / (label + '.exe')
    command = [compiler, *flags, *(f'-I{path}' for path in includes),
               *(f'-I{ROOT / path}' for path in ('native/internal', 'native/include', 'native/tests')),
               str(OUT / 'cache_probe.cpp'), '-o', str(target)]
    build = subprocess.run(command, capture_output=True, text=True, encoding='utf-8')
    (OUT / (label + '-build.log')).write_text(build.stdout + build.stderr, encoding='utf-8')
    assert build.returncode == 0, build.stderr
    result = subprocess.run([str(target)], capture_output=True, text=True, encoding='utf-8')
    (OUT / (label + '.log')).write_text(result.stdout + result.stderr, encoding='utf-8')
    assert result.returncode == expected, result
    rows.append({'name': label, 'expected_exit': expected, 'exit': result.returncode,
                 'build_command': command, 'passed': True})
(OUT / 'cache-probe-receipt.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
print(json.dumps(rows, indent=2))
