from pathlib import Path
import csv
import hashlib
import json
import math
import re

OUT=Path(__file__).resolve().parent
ROOT=OUT.parents[1]
FINAL=OUT/'final/20261016-130356-ccd3d97b'
expression=re.compile(r'capsule-case (\d+) (native|C|Java) arrived=(\d+) trace=(\d+) frames=(\d+) gap=([^\s]+)')
rows={}
for port_log in (OUT/'windows-native.log',FINAL/'java.log'):
    for case,port,arrivals,trace,frames,gap in expression.findall(port_log.read_text()):
        assert port not in rows.setdefault(int(case),{}), (case,port)
        rows[int(case)][port]={'arrived':int(arrivals),'trace_fnv1a64':int(trace),
                             'frames':int(frames),'minimum_gap_metres':float(gap)}
assert set(rows)==set(range(48)),set(rows)
cases=[]
with (ROOT/'bindings/java/src/test/resources/reserved-capsules.csv').open() as source:
    fixtures=list(csv.reader(source))
assert len(fixtures)==48
for case,ports in sorted(rows.items()):
    assert set(ports)=={'native','C','Java'}, (case,ports)
    assert all(p['arrived']==4 and 0<p['frames']<=1920 and math.isfinite(p['minimum_gap_metres'])
               and p['minimum_gap_metres']>=-1e-6 for p in ports.values())
    identical=len({(p['trace_fnv1a64'],p['frames'],p['arrived']) for p in ports.values()})==1
    assert identical,case
    assert max(p['minimum_gap_metres'] for p in ports.values())-min(p['minimum_gap_metres'] for p in ports.values())<=1e-12
    cases.append({'id':case,'fixture_csv_fields':fixtures[case],'identical':identical,'ports':ports})
summary={'time_step_seconds':.03125,'maximum_observation_seconds':60,'cases':cases,
         'windows_cases_per_port':48,'windows_arrivals_per_port':192,
         'scope':'upright equal capsules, four participants, shared flat Ground mesh; enclosing sphere reservations',
         'native_changes':False,
         'windows_qualification':str(FINAL.relative_to(ROOT)),
         'input_sha256':hashlib.sha256((ROOT/'bindings/java/src/test/resources/reserved-capsules.csv').read_bytes()).hexdigest()}
linux=OUT/'linux-native/native-48.log'
if linux.exists():
    linux_rows=expression.findall(linux.read_text())
    assert len(linux_rows)==48
    summary['linux_native_trace_differences']=[]
    for case,port,arrivals,trace,frames,gap in linux_rows:
        expected=rows[int(case)]['native']
        same=(int(arrivals),int(trace),int(frames))==(expected['arrived'],expected['trace_fnv1a64'],expected['frames'])
        assert int(arrivals)==expected['arrived'] and int(frames)==expected['frames']
        assert float(gap)==expected['minimum_gap_metres']
        if not same:
            summary['linux_native_trace_differences'].append(int(case))
        cases[int(case)]['linux_native']={'arrived':int(arrivals),'trace_fnv1a64':int(trace),
                                        'frames':int(frames),'minimum_gap_metres':float(gap)}
        cases[int(case)]['cross_platform_trace_identical']=same
    summary['linux_native_cases']=48
    diagnostics=json.loads((OUT/'numeric-comparison.json').read_text())
    assert set(summary['linux_native_trace_differences'])=={c['case'] for c in diagnostics['cases']}
    summary['numeric_diagnostics']=diagnostics
(OUT/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print('48 cases, three Windows ports identical; minimum gap',
      min(v['minimum_gap_metres'] for p in rows.values() for v in p.values()),flush=True)
