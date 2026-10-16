from pathlib import Path
import json
import subprocess

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
config = {'Checks': '-*,readability-function-cognitive-complexity', 'WarningsAsErrors': '',
          'CheckOptions': {'readability-function-cognitive-complexity.Threshold': '0',
                           'readability-function-cognitive-complexity.DescribeBasicIncrements': 'false'}}
args = ['clang-tidy-22', str(ROOT / 'native/tests/framework_tests.cpp'), '--config=' + json.dumps(config),
        '--', '-std=c++20', '-I' + str(ROOT / 'native/internal'),
        '-I' + str(ROOT / 'native/include'), '-pthread']
result = subprocess.run(args, capture_output=True, timeout=120)
(OUT / 'complexity.log').write_bytes(result.stdout + result.stderr)
(OUT / 'complexity.json').write_text(json.dumps({'command': args, 'exit': result.returncode,
    'purpose': 'measurement only; threshold zero reports nonzero functions, not an acceptance gate'}, indent=2) + '\n')
assert result.returncode == 0
print('complexity measurement complete', flush=True)
