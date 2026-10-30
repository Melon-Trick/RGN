"""Verify the retained private preparation/application extraction and direct contracts."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile
import xml.etree.ElementTree as ET


def sha(data):
    return hashlib.sha256(data).hexdigest()


def without_timings(data):
    value=json.loads(data)
    for name in ['wall_clock_milliseconds','initial_query_milliseconds']:
        del value['metrics'][name]
    return value


def check_suite(read,names):
    receipts=[name for name in names if name.startswith('development/') and name.endswith('/regression.json')]
    assert len(receipts)==1
    receipt=json.loads(read(receipts[0]))
    expected={'lab-agent-body','lab-update-observation','lab-ground-physics','lab-procedural-hills','lab-physics-admission'}
    assert receipt['passed'] and set(receipt['selection']['tests'])==expected
    assert not receipt['selection']['java'] and not receipt['selection']['python']
    assert not receipt['python_tests']
    xml=ET.fromstring(read(receipts[0].rsplit('/',1)[0]+'/tests.xml'))
    tests=xml.findall('.//testcase')
    assert len(tests)==5 and {t.attrib['name'] for t in tests}=={'rgn.'+name for name in expected}
    assert all(t.find('failure') is None and t.find('skipped') is None for t in tests)
    log=read('last-test.log').decode()
    for metric in [
        'actuation_settings_defaults=3 selected_worlds=18 free_steps=72 refusals=15 response_refusals=5 owned_inputs=15 mismatches=0',
        'update_variants=288 late_failures=252 observation_mismatches=0 preflight_refusals=576',
        'composed_success=1 updates=591',
        'composed_failure_cases=14 finite_mismatches=0 clock_mismatches=0 frame_mismatches=0 event_mismatches=0',
        'configured_composed_success=2 zero_clamp_incomplete=1 response_refused_before_backend=1']:
        assert metric in log,metric
    receipts=json.loads(read('receipts.json'))
    assert receipts['metadata_restored'] and receipts['development']['returncode']==0
    assert [(r['mode'],r['returncode']) for r in receipts['barrier']]==[(0,1),(7,0),(8,0)]
    for mode,failures in [(0,12),(7,0),(8,0)]:
        output=read(f'barrier-{mode}.log').decode()
        assert f'barrier_failures={failures}' in output
        assert f'ground_physics_walks={24 if mode else 0}' in output


def verify(check_source=False):
    report=Path(__file__).resolve().parent
    root=report.parents[3]
    q=json.loads((report/'qualification.json').read_text())
    packed=report/'evidence.tar.xz'
    assert packed.stat().st_size==q['archive_bytes'] and sha(packed.read_bytes())==q['archive_sha256']
    with tarfile.open(packed) as archive:
        read=lambda name:archive.extractfile(name).read()
        manifest=json.loads(read('MANIFEST.json'))
        for name,expected in manifest.items():
            value=read(name)
            assert len(value)==expected['bytes'] and sha(value)==expected['sha256'],name
        for name,expected in q['sources_lf_sha256'].items():
            assert sha(read('source/'+name))==expected
            if check_source:
                assert sha((root/name).read_bytes().replace(b'\r\n',b'\n'))==expected,name
        render=json.loads(read('owner/render-receipt.json'))
        assert render['returncode']==0 and sha((report/'outcomes.png').read_bytes())==render['sha256']
        parent=report.parent/'lab-actuation-config-20261030'
        pq=json.loads((parent/'qualification.json').read_text())
        assert sha((parent/'evidence.tar.xz').read_bytes())==pq['archive_sha256']
        assert sha(read('owner/original_world.cpp').replace(b'\r\n',b'\n'))==pq['sources_lf_sha256']['test/lab/src/physics_world.cpp']
        check_suite(lambda name:read('owner/'+name),[n.removeprefix('owner/') for n in manifest if n.startswith('owner/')])
        with tarfile.open(fileobj=io.BytesIO(read('owner/linux-evidence.tar.xz'))) as linux, tarfile.open(parent/'evidence.tar.xz') as previous:
            lr=lambda name:linux.extractfile(name).read()
            for name,expected in json.loads(lr('MANIFEST.json')).items():
                value=lr(name)
                assert len(value)==expected['bytes'] and sha(value)==expected['sha256'],name
            check_suite(lr,linux.getnames())
            reviews=json.loads(lr('receipts.json'))['reviews']
            assert [(r['name'],r['returncode']) for r in reviews]==[('strict',0),('cognitive',0)]
            assert 'error:' not in lr('strict.log').decode()
            old=lambda name:previous.extractfile(name).read()
            with tarfile.open(fileobj=io.BytesIO(old('owner/linux-replay-evidence.tar.xz'))) as replay, \
                 tarfile.open(fileobj=io.BytesIO(old('owner/linux-final-evidence.tar.xz'))) as final:
                counts={'windows':{'barrier_csv':0,'ordinary_captures':0},'linux':{'barrier_csv':0,'ordinary_captures':0}}
                for mode in [0,7,8]:
                    names=[n for n in manifest if n.startswith(f'owner/barrier-{mode}/') and n.endswith('.csv')]
                    assert len(names)==12
                    for name in names:
                        label=name.rsplit('/',1)[1]
                        assert read(name)==old(f'owner/mode-{mode}/{label}')
                        assert lr(f'barrier-{mode}/{label}')==replay.extractfile(f'mode-{mode}/{label}').read()
                        for host in counts:
                            counts[host]['barrier_csv']+=1
                flat=[n for n in manifest if n.startswith('owner/outputs/ground-physics-contracts/') and n.endswith('.csv')]
                assert len(flat)==12
                for name in flat:
                    label=name.rsplit('/',1)[1]
                    key='build/Windows/editor/test/lab/ground-physics-contracts/'+label
                    assert read(name)==old(pq['cache_files'][key]['archive_name'])
                    assert lr('outputs/ground-physics-contracts/'+label)==final.extractfile('outputs/flat/'+label).read()
                    for host in counts:
                        counts[host]['ordinary_captures']+=1
                captures=[n for n in manifest if n.startswith('owner/outputs/artifacts/procedural_hills/')]
                assert len(captures)==5
                for name in captures:
                    label=name.rsplit('/',1)[1]
                    key='build/Windows/editor/test/lab/artifacts/procedural_hills/'+label
                    before=old(pq['cache_files'][key]['archive_name'])
                    prior=final.extractfile('outputs/artifacts/procedural_hills/'+label).read()
                    after=lr('outputs/artifacts/procedural_hills/'+label)
                    if label=='summary.json':
                        assert without_timings(read(name))==without_timings(before)
                        assert without_timings(after)==without_timings(prior)
                    else:
                        assert read(name)==before and after==prior,label
                    for host in counts:
                        counts[host]['ordinary_captures']+=1
                assert counts==json.loads(read('owner/comparison.json'))
                assert counts=={host:{'barrier_csv':36,'ordinary_captures':17} for host in ['windows','linux']}
    print('Verified one World extraction:five direct Lab CTests/OS;48 identical CSV and5 ordinary files/OS except2 CPU fields;strict/cognitive clean;original linear refusals retained. No global/contact-model qualification.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source',action='store_true')
    verify(parser.parse_args().check_source)
