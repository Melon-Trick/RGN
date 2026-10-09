from pathlib import Path
import csv, hashlib, json, subprocess, sys
root=Path.cwd();folder=root/'build/cbs-ees-removal-20261009'
sys.path.insert(0,str(root/'tools/test'))
from regression.core import compare_metrics
binary=root/'build/Windows/editor/native/tests/rgn.cbs-minimal-composition.exe'
before=root/'build/cbs-contact-band-guard-20261009/configured.csv'
reference_alias=json.loads((root/'test/benchmarks/reports/cbs-contact-band-guard-20261009/corpus-aliases.json').read_text())[0]
digest=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
if not before.exists():
    # Restore the retained Windows receipt without changing any measured value.
    reference=root/reference_alias['retained_reference']
    with reference.open() as stream:
        reader=csv.DictReader(stream);fields=reader.fieldnames;rows=list(reader)
    deltas=json.loads((root/'test/benchmarks/reports/cbs-contact-band-guard-20261009/corpus-work-deltas.json').read_text())[0]
    assert deltas['mode']=='configured'
    for delta in deltas['deltas']:
        row=rows[delta['row']]
        assert all(row[k]==v for k,v in delta['key'].items())
        for key,value in delta['fields'].items():
            assert row[key]==value['before'];row[key]=value['after']
    lines=[','.join(fields),*(','.join(row[k] for k in fields) for row in rows)]
    for newline in ('\n','\r\n'):
        restored=(newline.join(lines)+newline).encode()
        if hashlib.sha256(restored).hexdigest()==reference_alias['current_sha256']:
            before.parent.mkdir(parents=True,exist_ok=True);before.write_bytes(restored);break
assert reference_alias['mode']=='configured' and digest(before)==reference_alias['current_sha256']
after=folder/'configured.csv'
run=subprocess.run([str(binary),str(after)],capture_output=True,text=True,check=True)
(folder/'configured-corpus.log').write_text(run.stdout+run.stderr)
with before.open() as stream:expected=list(csv.DictReader(stream))
with after.open() as stream:actual=list(csv.DictReader(stream))
assert len(expected)==len(actual)==3456
checked=sum(compare_metrics(a,b,{'timing_pattern':'$^','resource_pattern':'$^'}) for a,b in zip(expected,actual,strict=True))
assert before.read_bytes()==after.read_bytes()
(folder/'corpus-receipt.json').write_text(json.dumps({'passed':True,'reference_sha':'269d7c3c0db8fc36c3112ca6813b517a0ee78e0c','reference_csv_sha256':digest(before),'candidate_csv_sha256':digest(after),'binary_sha256':digest(binary),'rows':3456,'checked':checked,'all_fields_exact':True,'CPU_qualification':False},indent=2)+'\n')
print('exact',checked,'fields',len(actual),'pairs')
