"""Verify retained native parking/wake contracts without rebuilding or simulating."""
import argparse
import hashlib
import io
import itertools
import json
from pathlib import Path
import re
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def parse(log):
    grid=[tuple(map(float,row)) for row in re.findall(r'^parking_case scale=(\S+) half_height=(\S+) dt=(\S+)',log,re.M)]
    assert len(grid)==18 and set(grid)==set(itertools.product([.5,1,2],[0,.5],[1/128,1/64,1/32]))
    line=next(line for line in log.splitlines() if line.startswith('physical_parking_disabled='))
    metrics={key:int(value) for key,value in re.findall(r'(\w+)=(\d+)',line)}
    assert metrics=={'physical_parking_disabled':18,'captures':18,'retained_control_counterexamples':18,
                     'resting':18,'tiny_wakes':18,'compensated_awake':18}
    assert 'physical_body_variants=18 holds=576 invalid_step_refusals=72' in log
    return grid,metrics


def check_run(read,names,prefix,log_name):
    receipts=[name for name in names if name.startswith(prefix) and name.endswith('/regression.json')]
    assert len(receipts)==1
    report=json.loads(read(receipts[0]))
    assert report['passed'] and report['selection']['tests']==['lab-agent-body']
    assert not report['selection']['java'] and not report['selection']['python'] and not report['python_tests']
    xml=ET.fromstring(read(receipts[0].rsplit('/',1)[0]+'/tests.xml'))
    cases=xml.findall('.//testcase')
    assert len(cases)==1 and cases[0].attrib['name']=='rgn.lab-agent-body'
    assert cases[0].find('failure') is None and cases[0].find('skipped') is None
    return parse(read(log_name).decode())


def check_manifest(read):
    manifest=json.loads(read('MANIFEST.json'))
    for name,expected in manifest.items():
        value=read(name)
        assert len(value)==expected['bytes'] and sha(value)==expected['sha256'],name
    return manifest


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
        current=check_run(read,manifest,'owner/windows-final/','owner/windows-last-test.log')
        initial=check_run(read,manifest,'owner/windows/','owner/windows-initial-last-test.log')
        assert current==initial
        assert current[1]==json.loads(read('owner/metrics.json'))['Windows']
        initial_source=read('owner/initial-source/physical_parking_contract.h').replace(b'\r\n',b'\n')
        assert initial_source.replace(b'parkingCaptureCase(Scenario source,',b'parkingCaptureCase(const Scenario& source,')==read('source/test/lab/tests/support/physical_parking_contract.h')
        assert read('owner/initial-source/agent_body_tests.cpp').replace(b'\r\n',b'\n')==read('source/test/lab/tests/agent_body_tests.cpp')
        for member,strict_code in [('owner/linux-initial-evidence.tar.xz',1),('owner/linux-evidence.tar.xz',0)]:
            with tarfile.open(fileobj=io.BytesIO(read(member))) as linux:
                lr=lambda name:linux.extractfile(name).read()
                check_manifest(lr)
                assert check_run(lr,linux.getnames(),'development/','last-test.log')==current
                stages=json.loads(lr('receipts.json'))['stages']
                assert [(s['stage'],s['returncode']) for s in stages]==[('development',0),('strict',strict_code),('cognitive',0)]
                strict=lr('strict.log').decode()
                if strict_code:
                    assert 'performance-unnecessary-value-param' in strict and "parameter 'source'" in strict
                else:
                    assert 'error:' not in strict
        render=json.loads(read('owner/render-receipt.json'))
        assert render['returncode']==0 and sha((report/'outcomes.png').read_bytes())==render['sha256']
        parent=report.parent/'lab-step-preparation-20261030'
        pq=json.loads((parent/'qualification.json').read_text())
        assert q['sources_lf_sha256']['test/lab/src/physics_world.cpp']==pq['sources_lf_sha256']['test/lab/src/physics_world.cpp']
    print('Verified five parking/wake categories18/18 perOS;one targeted Lab CTest/cohort,initial ownership warning retained,final strict/cognitive clean. No production change or full navigation/parking capability claimed.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source',action='store_true')
    verify(parser.parse_args().check_source)
