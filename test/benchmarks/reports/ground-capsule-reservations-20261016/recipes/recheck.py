from pathlib import Path
import hashlib
import json
import sys

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
sys.path.insert(0, str(ROOT / 'tools/editor/tests'))
from upright_capsule_audit import upright_capsule_audit
win = ROOT / 'build/Windows/editor/tools/editor/capsule-reservation-contracts/rgn-capsule-reservations-7p_nzy5a'
linux = next((OUT / 'linux').glob('rgn-capsule-reservations-*'))
rows = []
for role, folder in (('windows', win), ('linux', linux)):
    summaries = json.loads((folder / 'summary.json').read_text(encoding='utf-8'))
    assert len(summaries) == 37 and all(row['passed'] for row in summaries)
    for row in summaries:
        work = folder / row['case']
        scene = json.loads((work / 'scene.json').read_text(encoding='utf-8'))
        data = json.loads((work / 'report.json').read_text(encoding='utf-8'))
        final = upright_capsule_audit(data, scene)
        assert final['safety_passed'] and final['audit_supported'], (role, row['case'])
        assert not any(a['dynamics'].get('actionMotion') or a['dynamics'].get('modelName') for a in scene['actors'])
        assert hashlib.sha256((win / row['case'] / 'scene.json').read_bytes()).hexdigest() == hashlib.sha256((linux / row['case'] / 'scene.json').read_bytes()).hexdigest()
        rows.append({'role': role, 'case': row['case'], 'source_sha256': hashlib.sha256((work / 'scene.json').read_bytes()).hexdigest(),
                     'final_oracle': final, 'arrived': row['arrived'], 'simulation_s': row['simulation_s'],
                     'catalog': row['catalog']})
(OUT / 'oracle-recheck.json').write_text(json.dumps({'passed': True, 'cases': rows,
    'oracle_sha256': hashlib.sha256((ROOT / 'tools/editor/tests/upright_capsule_audit.py').read_bytes()).hexdigest(),
    'scope': 'Final capability guard rechecked against every retained observation; no native code changed.'}, indent=2) + '\n', encoding='utf-8')
print('74 final oracle rechecks passed; inputs identical across platforms', flush=True)
