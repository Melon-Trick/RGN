from pathlib import Path
import hashlib
import json

root = Path.cwd()
out = root / 'build/cbs-refinement-ablation-20261009'
definition = (out / 'check_archives.py').read_text().split('baseline = members(')[0]
exec(definition)
baseline = members(root / 'build/Windows/editor/native/librgn_native.a')
checks = []
for folder in ('phase-profile-probe', 'dependency-rank-probe'):
    trial = members(out / folder / 'librgn_native.a')
    assert len(trial) == len(baseline)
    assert [n for n,_ in trial] == [n for n,_ in baseline]
    changed = [a[0] for a,b in zip(baseline,trial,strict=True) if a!=b]
    assert changed == ['navigation_cbs_reservations.cpp.obj'], changed
    checks.append({'probe':folder,'members':len(trial),'changed_payloads':changed,
                   'archive_sha256':hashlib.sha256((out/folder/'librgn_native.a').read_bytes()).hexdigest()})
(out / 'phase-archive-isolation.json').write_text(json.dumps(checks,indent=2)+'\n')
print(checks)
