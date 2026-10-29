"""Verify retained numeric/host evidence, never qualify the entire project."""
from pathlib import Path
import argparse
import csv
import importlib.util
import io
import json
import math
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
PARENT=HERE.parent/'controller-intent-representation-20261029'
sys.dont_write_bytecode=True
spec=importlib.util.spec_from_file_location('retained_readers',PARENT/'verify.py')
helpers=importlib.util.module_from_spec(spec)
spec.loader.exec_module(helpers)
read,document,digest=helpers.read,helpers.document,helpers.digest
open_archive,verify_manifest=helpers.open_archive,helpers.verify_manifest


def receipt(archive,prefix):
    matches=[n for n in archive.getnames() if n.startswith(prefix) and n.endswith('/regression.json')]
    assert len(matches)==1
    return document(archive,matches[0])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-source',action='store_true')
    args=parser.parse_args()
    q=json.loads((HERE/'qualification.json').read_text())
    data=(HERE/'evidence.tar.xz').read_bytes()
    assert len(data)==q['archive_bytes'] and digest(data)==q['archive_sha256']
    assert digest((HERE/'norm-speed.png').read_bytes())==q['image_sha256']
    with open_archive(data) as a:
        manifest=verify_manifest(a)
        assert sum(v['bytes'] for v in manifest.values())==q['archive_raw_bytes']
        for name,expected in q['source_sha256_lf'].items():
            assert digest(read(a,'owner/source/'+name).replace(b'\r\n',b'\n'))==expected
            if args.check_source:assert digest((ROOT/name).read_bytes().replace(b'\r\n',b'\n'))==expected
        old=read(a,'owner/original-public-header.h').decode().splitlines()
        new=read(a,'owner/source/native/include/rgn/navigation/foundation/navigation_types.h').decode().splitlines()
        assert [s for s in old if not s.strip().startswith('///')]==[s for s in new if not s.strip().startswith('///')]
        red=document(a,q['receipts']['red-fixed-fixture'])
        assert not red['passed'] and next(s for s in red['stages'] if s['name']=='build')['passed']
        red_log=read(a,q['receipts']['red-fixed-fixture'].replace('regression.json','tests.log')).decode()
        expected=[(1662,834),(96,48),(2,2),(11,4),(4096,0)]
        for i,(cases,failures) in enumerate(expected):
            assert f'vector_norm_category={i} cases={cases} failures={failures}' in red_log
        win=document(a,q['receipts']['windows-direct'])
        assert win['passed'] and len(win['selection']['tests'])==13
        assert document(a,q['receipts']['green'])['passed']
        assert document(a,q['receipts']['scope-review-owned-temp'])['passed']
        scope_log=read(a,q['receipts']['scope-review-owned-temp'].replace('regression.json','python-test_development_scopes.log')).decode(errors='replace')
        assert 'Ran 9 tests' in scope_log and '\nOK' in scope_log
        with open_archive(read(a,'owner/linux-evidence.tar.xz')) as linux:
            verify_manifest(linux)
            lin=receipt(linux,'development/')
            assert lin['passed'] and set(lin['selection']['tests'])==set(win['selection']['tests'])
            metadata=document(linux,'results.json')
            assert metadata['tools_before']==metadata['tools_after'] and metadata['metadata_restored']
            assert metadata['within_collection_limit']
            for name in ['development','0-strict','0-cognitive','1-strict','1-cognitive']:
                assert metadata['stages'][name]['exit']==0
            for text in [read(a,'owner/windows-direct-LastTest.log').decode(),read(linux,'LastTest.log').decode()]:
                for i,(cases,_) in enumerate(expected):
                    assert f'vector_norm_category={i} cases={cases} failures=0' in text
            comparison=document(a,'owner/recast-comparison.json')
            parent_data=(ROOT/comparison['parent_archive']).read_bytes()
            assert digest(parent_data)==comparison['parent_sha256']
            with open_archive(parent_data) as parent:
                with open_archive(read(parent,'owner/linux-evidence.tar.xz')) as old_linux:
                    for platform in ['windows','linux']:
                        records=comparison['platforms'][platform]['cases']
                        assert len(records)==32
                        arrivals=0
                        for row in records:
                            name=row['case']
                            source=a if platform=='windows' else linux
                            previous=parent if platform=='windows' else old_linux
                            prefix='windows-cache/tools/editor/route-trace-contracts/' if platform=='windows' else 'outputs/recast/'
                            before=document(previous,prefix+name)
                            after=document(source,prefix+name)
                            assert before['scene']==after['scene'] and before['agents'][0]['route']==after['agents'][0]['route']
                            assert before['agents'][0]['navigation']==after['agents'][0]['navigation']==row['after']
                            assert before['steps']==after['steps']
                            assert not after['agents'][0]['body_failed'] and not after['error']
                            assert helpers.audit_trace(read(source,prefix+name.replace('.json','.csv')),after)==row['trace']['frames']
                            arrivals+=row['after']=='succeeded'
                        assert arrivals==24
                host=document(a,'owner/host-comparison.json')
                for name,expected_hash in host['original_traces'].items():
                    original=read(a,'owner/outputs/gravity-1/'+name)
                    assert digest(original)==expected_hash
                    assert original==read(parent,'owner/mode-0/'+name)==read(a,'owner/outputs-final/gravity-1/'+name)
            for platform in ['windows','linux']:
                for mode in [0,7,8]:
                    text=read(a,f'owner/physical-{mode}.log').decode() if platform=='windows' else read(linux,f'physical-{mode}.log').decode()
                    assert ('ground_physics_walks=0 barrier_failures=12' if mode==0 else 'ground_physics_walks=24 barrier_failures=0') in text
                    if mode==0:
                        assert text.count('error=physical Ground journey refused:')==7
                        assert text.count('error=physical Ground journey did not reach')==5
                seam=read(a,'owner/seam-open.log').decode() if platform=='windows' else read(linux,'seam-open.log').decode()
                assert seam.count('Seam remains unconsumed:')==36 and 'observed_seam_cases=72 all_crossed=0' in seam
        with open_archive(read(a,'owner/linux-initial-failure.tar.xz')) as initial:
            verify_manifest(initial)
            initial_state=document(initial,'results.json')
            assert initial_state['stages']['configure']['exit']==0 and 'development' not in initial_state['stages']
        with open_archive(read(a,'owner/wide-experiment.tar.xz')) as wide:
            verify_manifest(wide)
        host=document(a,'owner/host-comparison.json')
        assert host['normal_final_traces_identical'] and host['normal_wide_traces_identical']
        assert host['variants']['original/gravity-0']['summary']=={'arrivals':3,'refusals':1,'caps':3,'goal_assertions':5}
        assert host['variants']['final/gravity-0']['summary']=={'arrivals':4,'refusals':1,'caps':1,'goal_assertions':6}
        for gravity in [0,1]:
            for case in host['variants'][f'final/gravity-{gravity}']['cases']:
                base=f'owner/outputs-final/gravity-{gravity}/'+case['label']
                rows=list(csv.DictReader(io.StringIO(read(a,base+'-support.csv').decode())))
                assert all(row['predicted_permitted']=='1' for row in rows if row['valid']=='1')
                if 'arrival is observed,' in case['result']:
                    assert case['projected_goal_distance']<=case['fixture_tolerance']<case['original_goal_distance']
        render=document(a,'owner/render.json')
        assert render['image_sha256']==q['image_sha256']
        assert digest(read(a,'owner/speed.csv'))==render['source_sha256']
    print('Verified:888to0/5867cases,13directcontracts per OS,64Recasttraces, unchanged physical refusals; initial tooling timeout is not a pass.')


if __name__=='__main__':main()
