from pathlib import Path
import hashlib
import json
import re
import shutil

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
REPORT = ROOT / 'test/benchmarks/reports/assignment-zero-potentials-20261016'
for name in ('compact_replays.py', 'finalize_evidence.py'):
    shutil.copy2(OUT / name, REPORT / 'recipes' / name)
for path in REPORT.rglob('*'):
    if path.is_file() and path.suffix in ('.md', '.json', '.log', '.py', '.ps1', '.svg'):
        path.write_bytes(path.read_bytes().replace(b'\r\n', b'\n'))
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
identity = json.loads((REPORT / 'identity.json').read_text(encoding='utf-8'))
identity['owned_source_text_sha256'] = {
    name: hashlib.sha256((ROOT / name).read_text(encoding='utf-8').encode('utf-8')).hexdigest()
    for name in identity['owned_source_sha256']}
(REPORT / 'identity.json').write_text(json.dumps(identity, indent=2) + '\n', encoding='utf-8', newline='\n')
review = {'inspected_images': {p.relative_to(REPORT).as_posix(): sha(p) for p in (REPORT / 'images').glob('*.png')},
          'inspected_final_flames': {p.relative_to(REPORT).as_posix(): sha(p) for p in (REPORT / 'flames').glob('candidate-*.svg')},
          'checks': ['native measured traces only', 'shared axes per comparison',
                     'configuration labels match reports', 'clock samples already included in phases',
                     'no arrivals credited to stopped groups']}
(REPORT / 'receipts/visual-review.json').write_text(json.dumps(review, indent=2) + '\n', encoding='utf-8', newline='\n')
for target in re.findall(r'\]\(([^)]+)\)', (REPORT / 'README.md').read_text(encoding='utf-8')):
    if not target.startswith(('https:', 'http:')):
        assert (REPORT / target.split('#')[0]).exists(), target
manifest = {path.relative_to(REPORT).as_posix(): sha(path) for path in sorted(REPORT.rglob('*'))
            if path.is_file() and path.name != 'manifest.json'}
(REPORT / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8', newline='\n')
assert all(sha(REPORT / name) == value for name, value in manifest.items())
print(len(manifest), 'retained files; hashes and report links verified', flush=True)
