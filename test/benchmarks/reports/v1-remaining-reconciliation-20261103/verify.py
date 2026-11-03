"""Verify explicit scope changes without treating withdrawals as solved work."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import subprocess

here=Path(__file__).resolve().parent
root=here.parents[3]
mapping=json.loads((here/'mapping.json').read_text(encoding='utf-8'))
parser=argparse.ArgumentParser()
parser.add_argument('--current',action='store_true')
args=parser.parse_args()
original=subprocess.check_output(['git','show',mapping['baseline_revision']+':'+mapping['baseline_path']],cwd=root).replace(b'\r\n',b'\n')
assert hashlib.sha256(original).hexdigest()==mapping['baseline_lf_sha256']
old=original.decode('utf-8').splitlines()
open_lines={i for i,line in enumerate(old,1) if line.strip().startswith('- [ ]')}
assert len(open_lines)==mapping['old_open']==94
assert sum(line.strip().startswith('- [x]') for line in old)==mapping['old_checked']==128
assert mapping['old_total']==222
rows=mapping['mapping']
assert len(rows)==94 and {r['old_line'] for r in rows}==open_lines
retired=[r for r in rows if r['disposition']=='withdrawn_by_user']
kept=[r for r in rows if r['disposition'] in ('retained_individual','rescoped_individual')]
assert len(retired)==mapping['withdrawn_open']==6
assert len(kept)==mapping['retained_or_rescoped_open']==88
introduced=subprocess.check_output(['git','log','--diff-filter=A','--format=%H','--',str(here.relative_to(root)/'mapping.json')],cwd=root,text=True).splitlines()
if introduced and not args.current:
    current=subprocess.check_output(['git','show',introduced[-1]+':remaining.md'],cwd=root).decode('utf-8')
else:
    current=(root/'remaining.md').read_text(encoding='utf-8')
actions=re.findall(r'^- \[ \] \*\*([A-Z][0-9]{2})\*\* — (.+)$',current,re.MULTILINE)
assert len(actions)==mapping['new_open']==95
assert len(dict(actions))==len(actions) and not re.search(r'^\s*- \[x\]',current,re.MULTILINE)
identities=dict(actions)
assert {r['action'] for r in kept}==set(identities)-{'R01','R02','R03','R04','R05','R06','R07'}
assert all(identities[r['action']]==r['requirement'] for r in kept)
assert mapping['new_retirement_actions']==7
assert '<a id="6-budget-mémoire-transversal-et-low-memory"></a>' in current
assert '<a id="planification-avancee"></a>' in current
print('Verified:94 old open requirements reconciled;6 withdrawn by user,88 individual;7 retirement gates;95 open,none falsely closed.')
