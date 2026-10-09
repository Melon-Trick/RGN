import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
source = ROOT / 'test/benchmarks/reports/cbs-ees-removal-20261009/source-fingerprints.json'
baseline = json.loads(source.read_text(encoding='utf-8'))
names = ('native/librgn_native.a', 'native/librgn_c.dll', 'tools/editor/rgn.editor-report.exe')
before = {name: baseline['build/Windows/editor/' + name] for name in names}
after = {name: hashlib.sha256((ROOT / 'build/Windows/editor' / name).read_bytes()).hexdigest()
         for name in names}
assert before == after
(OUT / 'binary-identity.json').write_text(json.dumps({
    'before': before, 'after': after, 'passed': True,
    'baseline_report': str(source.relative_to(ROOT))}, indent=2), encoding='utf-8')
