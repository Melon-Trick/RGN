"""Verify the retained driven-body extraction, direct contracts and unchanged native outputs."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile
import xml.etree.ElementTree as ET


TESTS={'rgn.driven-motion','rgn.driven-motion-api','rgn.engine-driven',
       'rgn.engine-driven-interruption','rgn.engine-composite-traffic','rgn.lab-agent-body'}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def check_manifest(read):
    manifest=json.loads(read('MANIFEST.json'))
    for name,expected in manifest.items():
        value=read(name)
        assert len(value)==expected['bytes'] and sha(value)==expected['sha256'],name
    return manifest


def outputs(data):
    text=data.decode().replace('\r\n','\n')
    result=dict(re.findall(r'^\d+/\d+ Testing: (.*?)\n.*?Output:\n-+\n(.*?)<end of output>',text,re.M|re.S))
    assert set(result)==TESTS
    return result


def check_run(read,names,phase):
    receipts=[name for name in names if name.startswith('development/') and name.endswith('/regression.json')]
    assert len(receipts)==1
    report=json.loads(read(receipts[0]))
    assert report['passed'] and set(report['selected_tests'])==TESTS
    assert set(report['selection']['tests'])=={name.removeprefix('rgn.') for name in TESTS}
    assert not report['selection']['java']
    assert report['python_tests']==(['test_development.py'] if phase=='baseline' else None)
    xml=ET.fromstring(read(receipts[0].rsplit('/',1)[0]+'/tests.xml'))
    tests=xml.findall('.//testcase')
    assert len(tests)==6 and {t.attrib['name'] for t in tests}==TESTS
    assert all(t.find('failure') is None and t.find('skipped') is None for t in tests)
    if phase=='baseline':
        log=read(receipts[0].rsplit('/',1)[0]+'/python-test_development.log').decode()
        assert 'Ran 22 tests in' in log and log.rstrip().endswith('OK')
    native=outputs(read('last-test.log'))
    assert 'physical_parking_disabled=18 captures=18 retained_control_counterexamples=18 resting=18 tiny_wakes=18 compensated_awake=18' in native['rgn.lab-agent-body']
    assert len(re.findall(r'^flight=.*model_calls=',native['rgn.driven-motion'],re.M))==4
    stages=json.loads(read('receipts.json'))['stages']
    assert stages[0]['stage']=='development' and all(s['returncode']==0 for s in stages)
    return native


def verify(check_source=False):
    report=Path(__file__).resolve().parent
    root=report.parents[3]
    q=json.loads((report/'qualification.json').read_text())
    packed=report/'evidence.tar.xz'
    assert packed.stat().st_size==q['archive_bytes'] and sha(packed.read_bytes())==q['archive_sha256']
    with tarfile.open(packed) as archive:
        read=lambda name:archive.extractfile(name).read()
        manifest=check_manifest(read)
        for name,expected in q['sources_lf_sha256'].items():
            assert sha(read('source/'+name))==expected
            if check_source:
                assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==expected,name
        comparison={}
        before={}
        for phase in ['baseline','after','formatted']:
            prefix='owner/windows-'+phase+'/'
            wr=lambda name:read(prefix+name)
            result=check_run(wr,[n.removeprefix(prefix) for n in manifest if n.startswith(prefix)],phase)
            if phase=='baseline':before=result
            else:
                assert result==before
                comparison['windows']={'identical_test_outputs':len(result),'tests':sorted(result)}
        before={}
        for phase in ['baseline','after','formatted']:
            with tarfile.open(fileobj=io.BytesIO(read('owner/linux-'+phase+'-evidence.tar.xz'))) as linux:
                lr=lambda name:linux.extractfile(name).read()
                check_manifest(lr)
                result=check_run(lr,linux.getnames(),phase)
                if phase=='baseline':before=result
                else:
                    assert result==before
                    stages=json.loads(lr('receipts.json'))['stages']
                    assert [(s['stage'],s['returncode']) for s in stages]==[('development',0),('strict',0),('cognitive',0)]
                    assert 'error:' not in lr('strict.log').decode()
                    comparison['linux']={'identical_test_outputs':len(result),'tests':sorted(result)}
        assert comparison==json.loads(read('owner/comparison.json'))
        render=json.loads(read('owner/render-receipt.json'))
        assert render['returncode']==0 and sha((report/'outcomes.png').read_bytes())==render['sha256']
        parent=report.parent/'physical-parking-20261030'
        pq=json.loads((parent/'qualification.json').read_text())
        old=read('owner/original_driven_motion.cpp').replace(b'\r\n',b'\n')
        assert sha(old)==pq['sources_lf_sha256']['native/src/motion/control/navigation_driven_motion.cpp']
        public='native/include/rgn/motion/control/navigation_driven_motion.h'
        assert q['sources_lf_sha256'][public]==pq['sources_lf_sha256'][public]
    print('Verified driven body extraction:6direct CTests/OS before/after;6identical native stdout streams/OS;22exact Python module tests/OS onlyatbaseline;final strict/cognitive clean. Public driven header unchanged;no new physical capability/global qualification.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source',action='store_true')
    verify(parser.parse_args().check_source)
