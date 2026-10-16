from pathlib import Path
import json
import subprocess

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
args = ['clang-tidy-22', str(ROOT / 'native/tests/framework_tests.cpp'),
        '--config-file=' + str(ROOT / '.clang-tidy'), '--', '-std=c++20',
        '-I' + str(ROOT / 'native/internal'), '-I' + str(ROOT / 'native/include'), '-pthread']
result = subprocess.run(args, capture_output=True, timeout=240)
(OUT / 'strict-lint.log').write_bytes(result.stdout + result.stderr)
(OUT / 'strict-lint.json').write_text(json.dumps({'command': args, 'exit': result.returncode}, indent=2) + '\n')
print(result.returncode, (result.stdout + result.stderr).decode(errors='replace')[-5000:], flush=True)
raise SystemExit(result.returncode)
