"""Read-only verification of the Lab preparation extraction and its limits."""
from pathlib import Path
import argparse
import importlib.util
import json
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
sys.dont_write_bytecode=True
spec=importlib.util.spec_from_file_location('retained_readers',HERE.parent/'controller-intent-representation-20261029/verify.py')
h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
read,document,digest,opened=h.read,h.document,h.digest,h.open_archive


def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--check-source',action='store_true');args=parser.parse_args()
    q=json.loads((HERE/'qualification.json').read_text());data=(HERE/'evidence.tar.xz').read_bytes()
    assert len(data)==q['archive_bytes'] and digest(data)==q['archive_sha256']
    with opened(data) as a:
        manifest=h.verify_manifest(a)
        assert sum(v['bytes'] for v in manifest.values())==q['archive_raw_bytes']
        for name,expected in q['source_sha256_lf'].items():
            assert digest(read(a,'owner/source/'+name).replace(b'\r\n',b'\n'))==expected
            if args.check_source:assert digest((ROOT/name).read_bytes().replace(b'\r\n',b'\n'))==expected
        text=lambda n:read(a,n).decode().replace('\r\n','\n')
        old=text('owner/original-physics-world.h')
        current=text('owner/source/test/lab/include/rgn/test_lab/physics_world.h')
        step=text('owner/source/test/lab/include/rgn/test_lab/physics/step.h')
        assert old[old.index('struct PhysicsState'):old.index('class PhysicsWorld')].strip()==step[step.index('struct PhysicsState'):step.rindex('} // namespace')].strip()
        assert old[old.index('class PhysicsWorld'):]==current[current.index('class PhysicsWorld'):]
        assert document(a,q['receipts']['windows-final'])['passed']
        expected_tests={'lab-agent-body','lab-update-observation','lab-ground-physics','lab-procedural-hills','lab-physics-admission'}
        win=document(a,q['receipts']['windows-final'])
        assert set(win['selection']['tests'])==expected_tests
        pure=document(a,'owner/pure-harness.json')
        assert all(s['exit']==0 for s in pure.values())
        assert not any(s in pure['pure-link']['command'] for s in ['Jolt','rgn_lab_world','rgn_engine','librgn_native.a'])
        counts=[162,72,54,24,8]
        for log in [text('owner/pure-contracts.log'),text('owner/windows-final-LastTest.log'),text('owner/legacy-agent-body.log')]:
            for i,n in enumerate(counts):assert f'velocity_servo_category={i} cases={n} failures=0' in log
        legacy=document(a,'owner/legacy-replay.json')
        assert legacy['legacy-agent-body']['exit']==0
        for mode in [0,7,8]:
            entries=legacy['csv_comparison'][str(mode)];assert len(entries)==12
            for row in entries:
                before=read(a,f'owner/legacy-mode-{mode}/'+row['name'])
                after=read(a,f'owner/final-mode-{mode}/'+row['name'])
                assert before==after and digest(after)==row['sha256']
        compare=document(a,'owner/comparison.json')
        parent_data=(ROOT/compare['reference']).read_bytes();assert digest(parent_data)==compare['reference_sha256']
        with opened(read(a,'owner/linux-evidence.tar.xz')) as linux, opened(parent_data) as parent:
            h.verify_manifest(linux)
            candidates=[n for n in linux.getnames() if n.startswith('development/') and n.endswith('/regression.json')];assert len(candidates)==1
            lin=document(linux,candidates[0]);assert lin['passed'] and set(lin['selection']['tests'])==expected_tests
            meta=document(linux,'results.json');assert meta['metadata_restored'] and meta['tools_before']==meta['tools_after'] and meta['within_collection_limit']
            for stage in ['development','0-strict','0-cognitive','1-strict','1-cognitive']:assert meta['stages'][stage]['exit']==0
            for i,n in enumerate(counts):assert f'velocity_servo_category={i} cases={n} failures=0' in read(linux,'LastTest.log').decode()
            with opened(read(parent,'owner/linux-evidence.tar.xz')) as old_linux:
                for platform in ['windows','linux']:
                    for row in compare['platforms'][platform]['barrier_csv']:
                        prefix=f"owner/mode-{row['mode']}/" if platform=='windows' else f"outputs/mode-{row['mode']}/"
                        current_prefix=f"owner/final-mode-{row['mode']}/" if platform=='windows' else prefix
                        before=read(parent if platform=='windows' else old_linux,prefix+row['name'])
                        after=read(a if platform=='windows' else linux,current_prefix+row['name'])
                        assert before==after and digest(after)==row['sha256']
                    for row in compare['platforms'][platform]['flat_csv']:
                        prefix='windows-cache/test/lab/ground-physics-contracts/' if platform=='windows' else 'outputs/flat/'
                        before=read(parent if platform=='windows' else old_linux,prefix+row['name'])
                        after=read(a if platform=='windows' else linux,prefix+row['name'])
                        assert before==after and digest(after)==row['sha256']
                    prefix='windows-cache/test/lab/artifacts/procedural_hills/' if platform=='windows' else 'outputs/artifacts/procedural_hills/'
                    for row in compare['platforms'][platform]['procedural']:
                        before=read(parent if platform=='windows' else old_linux,prefix+row['name'])
                        after=read(a if platform=='windows' else linux,prefix+row['name'])
                        if row['name']=='summary.json':
                            first,last=json.loads(before),json.loads(after)
                            for record in [first,last]:
                                for key in ['initial_query_milliseconds','wall_clock_milliseconds']:del record['metrics'][key]
                            assert first==last
                        else:assert before==after
            for row in compare['edge_probe_reference']:
                assert read(a,'owner/outputs/edges-off/'+row['name'])==read(parent,'owner/outputs-final/gravity-1/'+row['name'])
        with opened(read(a,'owner/linux-include-findings.tar.xz')) as initial:
            h.verify_manifest(initial);m=document(initial,'results.json')
            assert m['stages']['development']['exit']==0 and m['stages']['0-strict']['exit']==m['stages']['1-strict']['exit']==1
        for mode,refusals,caps in [(0,7,5),(1,9,3)]:
            rows=[line for line in text('owner/observations.log').splitlines() if line.startswith(f'edge_case enhanced={mode} ')]
            assert len(rows)==12
            assert sum('journey refused:' in r for r in rows)==refusals
            assert sum('before the fixture limit' in r for r in rows)==caps
            assert not any('result=arrived' in r for r in rows)
        assert document(a,'owner/native-archive-identity.json')['unchanged']
        assert compare['step_types_and_world_declarations_unchanged']
    print('Verified:320pure cases,5Labcontracts/OS,48CSV/OS and procedural semantics unchanged; edge option not integrated, physics scope remains open.')


if __name__=='__main__':main()
