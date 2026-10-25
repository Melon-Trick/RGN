"""Verify actual configured coverage/outcomes, unchanged policy and dated gaps."""
from pathlib import Path
from collections import Counter
import argparse
import hashlib
import json
import lzma
import re
import shlex
from zipfile import ZipFile

parser=argparse.ArgumentParser();parser.add_argument('--check-source',action='store_true');parser.add_argument('--check-build',action='store_true')
args=parser.parse_args();folder=Path(__file__).resolve().parent;root=folder.parents[3]
digest=lambda data:hashlib.sha256(data).hexdigest()
q=json.loads((folder/'qualification.json').read_text(encoding='utf-8'))
assert q['inventory_complete'] and len(q['categories'])==5
assert digest((folder/'evidence.zip').read_bytes())==q['evidence_sha256']
with ZipFile(folder/'evidence.zip') as archive:
    records=json.loads(archive.read('archive-manifest.json'))
    assert len(archive.namelist())==len(records)+1 and set(archive.namelist())==set(records)|{'archive-manifest.json'}
    raw={n:archive.read(n) for n in archive.namelist()}
for name,row in records.items():assert len(raw[name])==row['bytes'] and digest(raw[name])==row['sha256']
before=json.loads(raw['before.json']);m=json.loads(raw['scan/manifest.json']);s=json.loads(raw['scan/summary.json'])
rows=[json.loads(line) for line in raw['scan/results.jsonl'].decode().splitlines()]
assert before['head']==m['head']==s['head']==q['head']
assert len(rows)==len({r['source'] for r in rows})==len(m['sources'])==q['total']==814
assert set(m['sources'])=={r['source'] for r in rows} and sum(r['commands'] for r in m['sources'].values())==q['commands']==843
assert sum(r['exit_code']==0 for r in rows)==q['passed_files']==s['passed']
assert sum(r['exit_code']!=0 for r in rows)==q['failed_files']==s['failed']
assert not s['changed_sources'] and not q['source_changes'] and not any(r['timeout'] for r in rows) and q['timeouts']==0
assert digest(raw['scan/config.yaml'])==m['config_sha256']==before['root_policy_sha256']
assert digest(raw['scan/compile_commands.json'])==m['database_sha256']==before['database_sha256']
unique={};visited=0
for row in rows:
    data=raw['scan/logs/%04d.txt'%row['index']];text=data.decode(errors='replace')
    absolute=row['command'][1];prefix=absolute[:-len(row['source'])];observed=[]
    for line in text.splitlines():
        match=re.match(r'(.+):(\d+):(\d+): (warning|error): (.+)',line)
        if match:observed.append(dict(file=match[1].removeprefix(prefix),line=int(match[2]),column=int(match[3]),severity=match[4],message=match[5]))
    assert observed==row['diagnostics']
    unique.update({json.dumps(d,sort_keys=True):d for d in observed})
    count=m['sources'][row['source']]['commands'];assert count>=1
    if count>1:
        expression=rb'^\[1/1\] \(([0-9]+)/'+str(count).encode()+rb'\) Processing file '+re.escape(absolute.encode())+rb'\.$'
        assert sorted(map(int,re.findall(expression,data,re.M)))==list(range(1,count+1))
    visited+=count
assert visited==q['observed_recipes']==843
assert q['recipe_multiplicity']=={'1':810,'2':1,'5':2,'21':1}
assert len(unique)==q['unique_diagnostics'] and set(unique)=={json.dumps(d,sort_keys=True) for d in s['unique_diagnostics']}
assert q['lint_passed']==(q['failed_files']==0 and not unique)
assert dict(Counter(d['message'].rsplit('[',1)[-1].rstrip(']') for d in unique.values()))==q['diagnostics_by_rule']
findings=json.loads(raw['findings.json']);assert {r['source'] for r in findings}=={r['source'] for r in rows if r['exit_code']!=0}
recipes=json.loads(raw['scan/compile_commands.json']);policies=json.loads(raw['recipe-policies.json'])
assert len(policies)==814 and {p['source'] for p in policies}==set(m['sources']) and sum(p['recipe_count'] for p in policies)==843
for policy in policies:
    selected=[r for r in recipes if r['file'].endswith('/'+policy['source'])];assert len(selected)==policy['recipe_count']
    flags=[shlex.split(r['command']) if 'command' in r else r['arguments'] for r in selected]
    assert policy['numeric_warning_exceptions']==sorted({a for f in flags for a in f if a.startswith('-Wno-error=')})
    assert policy['system_include_paths']==sorted({f[i+1] for f in flags for i,a in enumerate(f[:-1]) if a=='-isystem'})
with ZipFile(folder.parent/'native-static-inventory-20261025/evidence.zip') as archive:
    oldm=json.loads(archive.read('manifest.json'));oldrows=[json.loads(line) for line in archive.read('results.jsonl').decode().splitlines()]
    oldpolicies=json.loads(archive.read('recipe-policies.json'));oldhistorical=json.loads(archive.read('historical-reconciliation.json'))
assert oldm['config_sha256']==m['config_sha256'] and oldm['database_sha256']==m['database_sha256'] and oldm['tool']==m['tool'] and oldpolicies==policies
assert q['same_root_policy'] and q['same_raw_database'] and q['same_analyzer'] and q['same_recipe_policies']
old={r['source']:r for r in oldrows};current={r['source']:r for r in rows};assert set(old)==set(current)
comparison=json.loads(raw['reconciliation.json']);assert comparison['old_head']==oldm['head'] and comparison['new_head']==m['head'] and not comparison['added'] and not comparison['removed']
assert len(comparison['sources'])==814
for item in comparison['sources']:
    name=item['source'];assert item['before_exit']==old[name]['exit_code'] and item['after_exit']==current[name]['exit_code']
    assert item['before_diagnostics']==len(old[name]['diagnostics']) and item['after_diagnostics']==len(current[name]['diagnostics'])
    assert item['source_unchanged']==(oldm['fingerprints'].get(name)==m['fingerprints'].get(name))
common=dict(files=814,oldfail_nowpass=sum(r['before_exit']!=0 and r['after_exit']==0 for r in comparison['sources']),
            oldfail_stillfail=sum(r['before_exit']!=0 and r['after_exit']!=0 for r in comparison['sources']),
            oldpass_stillpass=sum(r['before_exit']==0 and r['after_exit']==0 for r in comparison['sources']),
            oldpass_nowfail=sum(r['before_exit']==0 and r['after_exit']!=0 for r in comparison['sources']))
assert common==q['common_scope']
historical=json.loads(raw['historical-reconciliation.json']);assert len(historical)==len(oldhistorical)==21
for oldentry,newentry in zip(oldhistorical,historical,strict=True):
    assert oldentry['current_path']==newentry['current_path'] and oldentry['status']==newentry['previous_status']
    if oldentry['status'] in {'different_platform_and_toolchain_not_requalified','system_header_policy_not_requalified'}:assert oldentry['status']==newentry['status']
assert dict(Counter(r['status'] for r in historical))==q['historical_statuses']
owners=json.loads(raw['unconfigured-owners.json']);assert len(owners)==11 and {r['source'] for r in owners}==set(m['not_configured'])==set(q['not_configured'])==set(oldm['not_configured'])
assert not any(r['qualified'] for r in owners)
controls=json.loads(raw[q['controls_report']]);prefix=str(Path(q['controls_report']).parent).replace('\\','/')+'/'
assert controls['passed'] and len(controls['rows'])==3 and {r['name'] for r in controls['rows']}=={'all-good','good-bad','bad-good'}
for row in controls['rows']:
    data=raw[prefix+row['name']+'/diagnostics.log'];db=json.loads(raw[prefix+row['name']+'/compile_commands.json']);assert len(db)==row['recipes']==2
    expression=rb'^\[1/1\] \(([12])/2\) Processing file '+re.escape(db[0]['file'].encode())+rb'\.$'
    assert sorted(re.findall(expression,data,re.M))==[b'1',b'2']
    errors=re.findall(rb'error:[^\n]+',data)
    if row['name']=='all-good':assert row['exit']==0 and not errors
    else:assert row['exit']!=0 and len(errors)==1 and b'RGN_RECIPE_MUST_BE_OBSERVED' in errors[0]
assert controls['max_recipes_controlled']==21 and len(controls['wide_rows'])==4
for row in controls['wide_rows']:
    data=raw[prefix+row['name']+'/diagnostics.log'];db=json.loads(raw[prefix+row['name']+'/compile_commands.json']);assert len(db)==row['recipes']==21
    expression=rb'^\[1/1\] \(([0-9]+)/21\) Processing file '+re.escape(db[0]['file'].encode())+rb'\.$'
    assert sorted(map(int,re.findall(expression,data,re.M)))==list(range(1,22))
    errors=re.findall(rb'error:[^\n]+',data)
    if row['name']=='wide-all-good':assert row['exit']==0 and not errors
    else:assert row['exit']!=0 and len(errors)==1 and b'RGN_RECIPE_MUST_BE_OBSERVED' in errors[0]
assert len(q['failed_controls_reports'])==1
failed=json.loads(raw[q['failed_controls_reports'][0]]);assert not failed['passed'] and not failed['rows']
stem=str(Path(q['failed_controls_reports'][0]).parent).replace('\\','/')+'/'
assert b'error:' not in raw[stem+'all-good/diagnostics.log'] and b'(1/2) Processing file' in raw[stem+'all-good/diagnostics.log'] and b'(2/2) Processing file' in raw[stem+'all-good/diagnostics.log']
assert len(before['libraries'])==4 and q['current_inputs_verified']==len(m['fingerprints'])
if args.check_source:
    for name,sha in m['fingerprints'].items():assert digest((root/name).read_bytes())==sha
    assert digest((root/'.clang-tidy').read_bytes())==m['config_sha256'] and digest((root/'build/Linux/editor-headless/compile_commands.json').read_bytes())==m['database_sha256']
    for row in owners:assert digest((root/row['owner']).read_bytes())==row['owner_sha256']
if args.check_build:
    for row in before['libraries']:assert digest((root/row['path']).read_bytes())==row['sha256']
assert q['remaining']==dict(checked=120,open=102,active_tickets=11,closed_by_this_unit=0)
feedback=(folder/q['documentation_feedback']['file']).read_bytes()
assert digest(feedback)==q['documentation_feedback']['sha256'] and q['documentation_feedback']['passed']
documentation=json.loads(feedback)
assert documentation['passed'] and documentation['scopes']==['docs'] and {r['name'] for r in documentation['stages']}=={'diff','revision'}
assert all(r['passed'] and r['exit_code']==0 for r in documentation['stages'])
assert set(q['retirement'])=={'windows','linux'}
if 'retirement' in q:
    assert set(q['retirement'])=={'windows','linux'}
    for host,item in q['retirement'].items():
        packed=(folder/item['file']).read_bytes();assert digest(packed)==item['sha256'];receipt=json.loads(lzma.decompress(packed));assert receipt['removed']
        assert receipt['bytes']==item['bytes']==sum(r['bytes'] for r in receipt['files']) and len(receipt['files'])==item['files']
        for row in receipt['files']:
            data=raw[row['archive_member']];assert len(data)==row['bytes'] and digest(data)==row['sha256']
print(f"Verified configured inventory:{q['passed_files']}/{q['total']}pass,{q['failed_files']}fail,{q['unique_diagnostics']}diagnostics;843recipes,same analyzer/policy/database,dated gaps retained,no global architecture/runtime qualification.")
