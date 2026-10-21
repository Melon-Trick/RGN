"""Verify initial braking composition, refusals and bounded scope; --current checks source text."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def require(condition,message):
    if not condition:raise ValueError(message)


def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--current',action='store_true')
    args=parser.parse_args();folder=Path(__file__).resolve().parent;root=folder.parents[3]
    manifest=json.loads((folder/'manifest.json').read_text(encoding='utf-8'))
    digest=lambda raw:hashlib.sha256(raw).hexdigest()
    require(digest((folder/'evidence.zip').read_bytes())==manifest['evidence_zip_sha256'],'archive hash')
    require(digest((folder/'braking-pipeline.png').read_bytes())==manifest['visual_sha256'],'visual hash')
    if args.current:
        for name,sha in manifest['source_text_sha256'].items():
            require(digest((root/name).read_text(encoding='utf-8').encode())==sha,'changed source: '+name)
    with zipfile.ZipFile(folder/'evidence.zip') as archive:
        require(set(archive.namelist())==set(manifest['entries']),'inventory')
        for name,sha in manifest['entries'].items():require(digest(archive.read(name))==sha,'entry: '+name)
        data=lambda name:json.loads(archive.read(name))
        audit=data('audit.json');require(audit['passed'] and len(audit['rows'])==12,'matrix audit')
        require((audit['positive_publications'],audit['moving_groups_stopped'],audit['late_refusals'])==(9,6,3),'scope counts')
        receipt=data('observed-3k6ixuqz/receipt.json')
        require(receipt['observations_complete'] and not receipt['native_object_substitution'],'complete SDK probe')
        require(digest(archive.read('observed-3k6ixuqz/client.cpp'))==receipt['client_sha256'],'frozen producer')
        for order in ['forward','reverse','shuffle-19']:
            require(digest(archive.read('inputs/'+order+'.json'))==receipt[order+'_input_sha256'],'original input: '+order)
        for row in audit['rows']:
            native=data(row['relative_path']);require(native['source_physical_bit_identity'],'live source mutation')
            if row['frame']==272:
                require(native['refused_phase']=='braking_publication' and native['phases'][0]['status']==2,'late refusal')
                require('all_at_rest' not in native and len(native['phases'])==1,'no late playback')
                continue
            require(native['all_at_rest'] and native['forecast_terminal_bit_identity'] and not native['cohort_success'],'stopping scope')
            require(native['braking_frames']==(0 if row['frame']==0 else 33),'native frame count')
            require(len(native['stopped'])==64 and len(native['playback'])==64,'complete cohort')
            require(all(all(v==0 for v in a['state']['velocity']+a['state']['acceleration']) for a in native['stopped']),'rest states')
            require(native['braking_and_cohort_steps']<=native['physical_step_cap']==16384,'private work ceiling')
            trace=native['diagnostic_replay'];last=trace['rows'][-1];public=native['phases'][-1]
            require(trace['budget_exceeded'] and public['status']==3,'replan refusal remains')
            require((trace['candidates'],trace['physical_steps'],trace['certificate_checks'])==
                    (public['candidates'],public['physical_steps'],public['certificate_checks']),'shared-kernel control')
            if last['budget_exceeded']:
                require(last['total_forecast_steps']==native['grant']['physical_steps'],'physical work cause')
            else:
                require(last['status']==2 and native['grant']['maximum_orders']==1,'ordering cause')
                before=trace['rows'][-2]['total_forecast_steps'] if len(trace['rows'])>1 else 0
                require(before==last['total_forecast_steps'],'no added physical forecast after rejection')
        for name in ['windows/development/20261021-215019-de9942ab/regression.json',
                     'rgn-braking-pipeline-e75gg84f/development/20261021-215020-cfe5bcd6/regression.json']:
            report=data(name);require(report['passed'] and report['tests']==4,'host contracts: '+name)
            cases=ET.fromstring(archive.read(name.replace('regression.json','tests.xml'))).findall('.//testcase')
            require(len(cases)==4 and not any(c.find(t) is not None for c in cases for t in ['failure','error','skipped']),'JUnit')
            require('initial_braking_pipeline_variants=12' in archive.read(name.replace('regression.json','tests.log')).decode(errors='replace')
                    or any('initial_braking_pipeline_variants=12' in (c.findtext('system-out') or '') for c in cases),'permanent variants')
        review=data('rgn-braking-pipeline-review-utsqboqh/qualification.json')
        require(review['passed'] and review['strict_tidy_passed'] and len(review['stages'])==6,'strict review')
        require(all(s['exit_code']==0 for s in review['stages']) and all(f['value']<=25 for f in review['new_functions']),'review diagnostics')
        require(data('rgn-braking-memory-io6c82ty/qualification.json')['passed'],'Memcheck')
        memory=archive.read('rgn-braking-memory-io6c82ty/memory.log').decode()
        require('ERROR SUMMARY: 0 errors' in memory and 'All heap blocks were freed' in memory,'memory retirement')
        require(data('renderer-compatibility.json')['passed'] and
                archive.read('renderer-reference.png')==archive.read('renderer-candidate.png'),'default visualization compatibility')
    print('Braking evidence verified:12 variants/OS,6moving64-body stops,3late refusals;9Ground failures remain open')


if __name__=='__main__':main()
