from pathlib import Path
import hashlib
import json
import re
import shutil

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
REPORT = ROOT / 'test/benchmarks/reports/ground-capsule-reservations-20261016'
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
for path in OUT.glob('*.py'):
    shutil.copy2(path, REPORT / 'recipes' / path.name)
shutil.copy2(OUT / 'workspace_abi.cpp', REPORT / 'recipes/workspace_abi.cpp')
for path in OUT.glob('workspace-abi-*.log'):
    shutil.copy2(path, REPORT / 'receipts' / path.name)
notes = {'standalone_probe': 'The first Windows compiler invocation lacked the MinGW runtime PATH and failed before diagnostics; the successful invocation set that PATH. No native product source or test configuration changed.',
         'inspected_images': [path.name for path in (REPORT / 'images').glob('*.png')]}
(REPORT / 'receipts/review-notes.json').write_text(json.dumps(notes, indent=2), encoding='utf-8', newline='\n')
for path in REPORT.rglob('*'):
    if path.is_file() and path.suffix in ('.py', '.cpp', '.json', '.log', '.md'):
        path.write_bytes(path.read_bytes().replace(b'\r\n', b'\n'))
manifest = {path.relative_to(REPORT).as_posix(): sha(path) for path in sorted(REPORT.rglob('*'))
            if path.is_file() and path.name != 'manifest.json'}
(REPORT / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8', newline='\n')
for target in re.findall(r'\]\(([^)]+)\)', (REPORT / 'README.md').read_text(encoding='utf-8')):
    if not target.startswith(('https:', 'http:')):
        assert (REPORT / target.split('#')[0]).exists(), target
assert all(sha(REPORT / name) == value for name, value in manifest.items())
print(len(manifest), 'retained files; hashes and links verified', flush=True)
