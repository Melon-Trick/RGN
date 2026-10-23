"""Check the retained documentary review; --current pins its reviewed inputs."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
sha=lambda b:hashlib.sha256(b).hexdigest()
def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--current',action='store_true');args=parser.parse_args()
 proof=json.loads((HERE/'qualification.json').read_text(encoding='utf-8'));assert proof['passed']
 for name,digest in proof['artifacts'].items():assert sha((HERE/name).read_bytes())==digest,name
 review=json.loads((HERE/'review.json').read_text(encoding='utf-8'));assert review['passed'] and not review['link_errors'] and not review['orphan_ticket_references']
 before=subprocess.check_output(['git','-C',str(ROOT),'show',proof['baseline']+':remaining.md']).decode('utf-8')
 assert sha(before.encode())==proof['remaining_before_sha256']
 states=lambda text:re.findall(r'^\s*- \[([x ])\]',text,re.M)
 assert states(before).count('x')==119 and states(before).count(' ')==103
 assert review['checkboxes']=={'checked':119,'open':103,'ordered_states_preserved':True}
 assert len(review['checked_entries'])==119 and len(review['active_tickets'])==11
 assert review['all_original_reference_targets_preserved'] and review['production_unchanged']
 assert len(review['links'])==273 and review['incoming_references']==15
 for stage in proof['stages']:assert stage['passed'] and stage['exit_code']==0 and sha((HERE/stage['log']).read_bytes())==stage['sha256']
 docs=json.loads((HERE/'development.json').read_text(encoding='utf-8'));assert docs['passed'] and docs['scope']=='docs' and 'tests' not in docs and {s['name'] for s in docs['stages']}=={'diff','revision'}
 if args.current:
  current=(ROOT/'remaining.md').read_text(encoding='utf-8');assert sha(current.encode())==proof['remaining_after_sha256'];assert states(before)==states(current)
  for name,digest in proof['inputs'].items():assert sha((ROOT/name).read_text(encoding='utf-8').encode())==digest,name
 print('Verified documentary scope: 119 checked / 103 open unchanged; 273 links/anchors, 15 incoming references, 11 active tickets; retained proofs and docs feedback passed.')
if __name__=='__main__':main()
