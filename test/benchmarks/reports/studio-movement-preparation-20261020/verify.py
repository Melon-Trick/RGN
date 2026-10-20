"""Check the optional contract and preserve the negative large-cohort result."""
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
from zipfile import ZipFile


def verify(folder):
    proof=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
    path=folder/proof['archive']['file']
    assert path.stat().st_size == proof['archive']['bytes']
    assert hashlib.sha256(path.read_bytes()).hexdigest() == proof['archive']['sha256']
    with ZipFile(path) as archive:
        expected={row['name']:row for row in proof['manifest']}
        assert len(expected) == len(proof['manifest']) == len(archive.namelist())
        assert set(archive.namelist()) == set(expected)
        for name,row in expected.items():
            data=archive.read(name)
            assert len(data) == row['bytes']
            assert hashlib.sha256(data).hexdigest() == row['sha256']
        for name in proof['receipts'].values():
            cases=ET.fromstring(archive.read(name)).findall('.//testcase')
            assert len(cases) == proof['platform_tests']
            assert not any(case.find(tag) is not None for case in cases
                           for tag in ('failure','error','skipped'))
        for platform in ('external-windows','external-linux'):
            name=next(name for name in expected if name.startswith(platform+'/') and name.endswith('/tests.xml'))
            cases=ET.fromstring(archive.read(name)).findall('.//testcase')
            assert len(cases) == 3
            assert not any(case.find(tag) is not None for case in cases
                           for tag in ('failure','error','skipped'))
        memory=archive.read('memory/contracts.log').decode()
        assert '2,707 allocs, 2,707 frees' in memory
        assert 'in use at exit: 0 bytes in 0 blocks' in memory
        assert 'ERROR SUMMARY: 0 errors' in memory
        clang=json.loads(archive.read('clang/qualification.json'))
        assert len(clang['rows']) == 5 and all(row['exit'] == 0 for row in clang['rows'])
        comparison=json.loads(archive.read('outcome-comparison.json'))
        assert comparison['reference']['observed_terminals'] == 52
        assert comparison['candidate']['observed_terminals'] == 23
        assert not comparison['passed'] and not proof['large_delivery_qualified']
        for name in expected:
            if name.startswith('large-corrected-ordered-linux-final/') and name.endswith('/report.json'):
                report=json.loads(archive.read(name))
                guidance=report['stationary_guidance']
                if 'movement_preparation' in guidance:
                    assert guidance['braking_forecast_steps']+guidance['movement_preparation']['physical_steps'] <= 8192
                    assert guidance['publications'] == 0
        refused=archive.read('real-refusal/run.log').decode()
        assert 'pairs=100000 pair_limit=100000' in refused and 'broad=652127' in refused
    print('Optional contract verified: 12+3 tests per platform; large-cohort refusal remains unqualified')


if __name__ == '__main__':
    verify(Path(__file__).resolve().parent)
