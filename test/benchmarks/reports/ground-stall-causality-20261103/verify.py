"""Authenticate a bounded diagnosis, not delivery of the nine open cases."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
import zipfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
parser=argparse.ArgumentParser()
parser.add_argument('--current',action='store_true')
parser.add_argument('--audit',action='store_true')
args=parser.parse_args()
manifest=json.loads((HERE/'manifest.json').read_text(encoding='utf-8'))
assert hashlib.sha256((HERE/'evidence.zip').read_bytes()).hexdigest()==manifest['archive_sha256']
with zipfile.ZipFile(HERE/'evidence.zip') as archive:
    assert sorted(archive.namelist())==sorted(e['path'] for e in manifest['entries'])
    for e in manifest['entries']:
        raw=archive.read(e['path'])
        assert len(raw)==e['bytes'] and hashlib.sha256(raw).hexdigest()==e['sha256']
    def read(name):
        return json.loads(archive.read(name))
    sys.path[:0]=[str(ROOT/'modules/rgn-studio/tests'),str(ROOT/'modules/rgn-studio')]
    from gui_parity import behavior
    assert (ROOT/'modules/rgn-studio/tests/gui_parity.py').read_bytes()==archive.read('contract-source/gui_parity.py')
    audits=[]
    for case in ['identity','translation','z-only']:
        reference=read(case+'/reference-report.json')
        for role in ['traced','restored','detailed-traced','detailed-restored']:
            path=case+'/'+role+'-report.json'
            assert behavior(read(path))==behavior(reference)
            audits.append((path,case+'/scene.json'))
        audits.append((case+'/refinement-report.json',case+'/scene.json'))
        for prefix in ['monitor-diagnostic','observe-original']:
            audits.append((prefix+'/'+case+'/report.json',prefix+'/'+case+'/scene.json'))
        observed=read('observe-original/'+case+'/report.json')
        longer=read('monitor-diagnostic/'+case+'/report.json')
        assert observed['steps']==longer['steps']
        assert observed['avoidance_intent_runtime']==longer['avoidance_intent_runtime']
        assert all(a['trail']==b['trail'] for a,b in zip(observed['agents'],longer['agents']))
        assert all(a['terminal_observed'] for a in observed['agents'])
        assert observed['navigation']==('succeeded' if case=='identity' else 'failed')
        assert longer['navigation']=='succeeded'
        original=read(case+'/scene.json')
        assert archive.read(case+'/scene.json')==archive.read('observe-original/'+case+'/scene.json')
        altered=copy.deepcopy(original)
        for actor in altered['actors']:
            assert actor['controller']['progress']['stallTimeoutSeconds']==1.25
            actor['controller']['progress']['stallTimeoutSeconds']=5.0
        assert altered==read('monitor-diagnostic/'+case+'/scene.json')
        assert all(a['trail'][:len(b['trail'])]==b['trail'] for a,b in zip(observed['agents'],reference['agents']))
    for case in ['identity','translation','z-only','rotation-only','x-only','y-only','small-shift','binary-shift']:
        audits.append((case+'/global-report.json',case+'/scene.json'))
    rows=read('nine-observe/summary.json')
    assert len(rows)==9 and len({r['case'] for r in rows})==9
    for row in rows:
        case=row['case']; prefix='nine-observe/outputs/'+case+'/'
        original='nine-observe/inputs/'+case+'/'
        assert row['safety_passed'] and row['original_trail_prefix_exact'] and row['navigation']=='failed'
        assert archive.read(prefix+'scene.json')==archive.read(original+'scene.json')
        actual=read(prefix+'report.json'); previous=read(original+'report.json')
        assert actual['steps']==row['steps'] and actual['navigation']==row['navigation']
        assert all(a['trail'][:len(b['trail'])]==b['trail'] for a,b in zip(actual['agents'],previous['agents']))
        assert [a['first_failure'] for a in actual['agents'] if a.get('first_failure')]==row['failures']
        audits.append((prefix+'report.json',prefix+'scene.json'))
    assert len(audits)==38
    summaries=['traced-summary.json','restored-summary.json','detailed-traced-summary.json','detailed-restored-summary.json','refinement-summary.json','global-refinement/summary.json','monitor-diagnostic/summary.json','observe-original/summary.json','nine-observe/summary.json']
    records=[row for name in summaries for row in read(name)]
    assert len(records)==38 and all(row['safety_passed'] and not row['errors'] for row in records)
    runs=[n for n in archive.namelist() if n.endswith('/regression.json')]
    assert len(runs)==8
    for name in runs:
        result=read(name)
        assert result['passed'] and result['tests']==1 and result['selection']['tests']==['intent-progress']
        xml=ET.fromstring(archive.read(name.rsplit('/',1)[0]+'/tests.xml'))
        cases=xml.findall('.//testcase')
        assert len(cases)==1 and cases[0].attrib['name']=='rgn.intent-progress'
        assert cases[0].find('failure') is None and cases[0].find('error') is None
    restored=read('global-refinement/restoration.json')
    assert restored['restored'] and restored['before']==restored['after'] and len(restored['before'])==3
    assert read('before.json')['object_sha256']==read('restored.json')['object_sha256']==read('refinement-restoration.json')['object_sha256']
    if args.current:
        names=['modules/rgn-engine/src/motion/avoidance/intents/strategies/stopping_pair_improvement.cpp','modules/rgn-engine/src/motion/avoidance/intents/strategies/stopping_forecast.cpp','modules/rgn-engine/internal/rgn/motion/avoidance/intents/stopping_pair_improvement.h']
        for i,name in enumerate(names):
            assert (ROOT/name).read_bytes().replace(b'\r\n',b'\n')==archive.read('global-refinement/original-'+str(i)).replace(b'\r\n',b'\n')
    if args.audit:
        assert (ROOT/'modules/rgn-studio/tests/crowd_audit.py').read_bytes()==archive.read('contract-source/crowd_audit.py')
        from crowd_audit import audit
        for report,scene in audits:
            result=audit(read(report),read(scene))
            assert result['safety_passed'] and not result['errors'],(report,result)
print('Verified: original production restored;38 recorded safe audits;8 executions of one direct Windows CTest;no delivery closure.')
