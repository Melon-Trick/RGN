"""Check ABI append, scoped C/Java evidence and unchanged native algorithm archive."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(check_source):
    root = Path(__file__).resolve().parent
    q = json.loads((root / "qualification.json").read_text())
    assert sha((root / "evidence.zip").read_bytes()) == q["archive_sha256"]
    for name, digest in q["visual_sha256"].items():
        data = (root / name).read_bytes()
        assert sha(data.replace(b"\r\n", b"\n") if name.endswith(".csv") else data) == digest
    expected = {"rgn.c-api-ground-replacement", "rgn.c-api-ground-jump-journey", "rgn.java-abi-layout",
                "rgn.c-api-v1-7-layout", "rgn.c-api-v1-consumer", "rgn.c-api-exports"}
    c_output = "c_ground_replacement=12 budget_rollback=12 bounds_refusal=12 stream_refusal=12 stale_refusal=12 abi_prefix=1"
    j_output = "java_ground_replacement=12 budget_rollback=12 bounds_refusal=12 stream_refusal=12 stale_and_foreign_refusal=12"
    old_c = "opaque_c_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 cancelled=24"
    old_j = "java_generated_ground_arrivals=24 unsupported=24 unknown=24 wrong_landing=24 cancelled=24"
    with zipfile.ZipFile(root / "evidence.zip") as z:
        manifest = json.loads(z.read("MANIFEST.json"))
        assert set(z.namelist()) == set(manifest) | {"MANIFEST.json"}
        for name, entry in manifest.items():
            data = z.read(name)
            assert len(data) == entry["bytes"] and sha(data) == entry["sha256"], name
        for label, name in q["receipts"].items():
            r = json.loads(z.read(name)); prefix = str(Path(name).parent).replace("\\", "/")
            assert not r["selection"]["java"] and not r["selection"]["python"]
            cases = {c.get("name"): c for c in ET.fromstring(z.read(prefix + "/tests.xml")).iter("testcase")}
            assert set(cases) == set(r["selected_tests"]) == expected
            if label == "windows-initial":
                assert not r["passed"]
                assert {n for n,c in cases.items() if c.find("failure") is not None} == {"rgn.c-api-exports"}
                assert b"C ABI export drift detected" in z.read(prefix + "/tests.log")
                continue
            assert r["passed"] and all(s["passed"] for s in r["stages"])
            assert all(c.find("failure") is None for c in cases.values())
            assert cases["rgn.c-api-ground-replacement"].find("system-out").text.strip() == c_output
            assert cases["rgn.c-api-ground-jump-journey"].find("system-out").text.strip() == old_c
        for platform, result, log in [('windows','scratch/java-windows.json','scratch/java-windows.log'),('linux','scratch/java-linux-final/result.json','scratch/java-linux-final/java.log')]:
            r=json.loads(z.read(result)); assert r['exit_code']==0
            assert r['selected_main']=='fr.vriege.rgn.JavaGroundReplacementTest'
            assert 'nativeTest' in r['command'] and '-PnativeTestMain=fr.vriege.rgn.JavaGroundReplacementTest' in r['command']
            assert 'check' not in r['command'] and 'build' not in r['command']
            text=z.read(log).decode();assert j_output in text and old_j in text and 'BUILD SUCCESSFUL' in text
            parse=lambda s:dict(line.split('=',1) for line in s.splitlines() if '=' in line)
            before=parse(z.read('scratch/layout-before-'+platform+'.txt').decode())
            after=parse(z.read('scratch/layout-after-'+platform+'.txt').decode())
            delta={k:(before.get(k),after.get(k)) for k in before.keys()|after.keys() if before.get(k)!=after.get(k)}
            assert delta=={'RgnNativeApi.size':('4632','4640'),'RgnNativeApi.engine_replace_ground':(None,'4632')}
        assert json.loads(z.read('scratch/baseline-absent-api.json'))['exit_code'] != 0
        assert b'engine_replace_ground' in z.read('scratch/baseline-absent-api.log')
        assert json.loads(z.read('scratch/sdk-before.json'))==json.loads(z.read('scratch/sdk-after.json'))
        assert json.loads(z.read('scratch/disabled-ground-syntax.json'))['exit_code']==0
        assert not json.loads(z.read('scratch/java-imports-final.json'))['violations']
        memory=json.loads(z.read('scratch/memory/result.json'));assert memory['exit_code']==0
        log=z.read('scratch/memory/stderr.log');assert b'ERROR SUMMARY: 0 errors' in log and b'in use at exit: 0 bytes in 0 blocks' in log
        review=json.loads(z.read('scratch/review-final/result.json'))
        assert len(review['runs'])==12 and not review['passed']
        assert {r['name'] for r in review['runs'] if r['exit_code']}=={'cognitive-0','cognitive-3','baseline-cognitive-0','baseline-cognitive-3'}
        for i,wanted in [(0,('rgn_navigation_engine_build_ground_lod','33','25')),(3,('main','29','25'))]:
            for prefix in ['cognitive-','baseline-cognitive-']:
                log=z.read('scratch/review-final/'+prefix+str(i)+'.log').decode()
                assert re.findall(r"error: function '([^']+)' has cognitive complexity of (\d+) \(threshold (\d+)\)",log)==[wanted]
        old=z.read('before/native/abi/native_api_1.exports').decode().splitlines()
        new=z.read('after/native/abi/native_api_1.exports').decode().splitlines()
        assert set(new)-set(old)=={'rgn_navigation_engine_replace_ground'} and not set(old)-set(new)
        def body(data):
            text=data.decode().replace('\r\n','\n');start=text.index('typedef struct RgnNativeApi {');end=text.index('} RgnNativeApi;',start);return text[start:end]
        old=body(z.read('before/native/include/rgn/native_api.h')).strip()
        new=body(z.read('after/native/include/rgn/native_api.h')).split('/** ABI 1.140:')[0].strip()
        assert old==new
        assert z.read('before/config/navigation.schema.json').replace(b'\r\n',b'\n')==z.read('after/config/navigation.schema.json').replace(b'\r\n',b'\n')
        for name,digest in q['source_sha256'].items():
            assert sha(z.read('after/'+name).replace(b'\r\n',b'\n'))==digest
            if check_source:assert sha((root.parents[3]/name).read_bytes().replace(b'\r\n',b'\n'))==digest
    print('ground-replacement-ports: ABI append/prefixes, six C tests and selected Java main per OS, five categories/port, memory and unchanged C++ archives verified; inherited cognitive refusals retained')


if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');verify(parser.parse_args().check_source)
