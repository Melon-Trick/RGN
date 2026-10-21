"""Verify named cohort construction evidence; --current checks the owned source text."""
import argparse
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile


def require(condition, message):
    if not condition:
        raise ValueError(message)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--current',action='store_true')
    args=parser.parse_args()
    folder=Path(__file__).resolve().parent
    root=folder.parents[3]
    manifest=json.loads((folder/'manifest.json').read_text(encoding='utf-8'))
    digest=lambda data:hashlib.sha256(data).hexdigest()
    require(digest((folder/'evidence.zip').read_bytes())==manifest['evidence_zip_sha256'],'archive hash')
    if args.current:
        for name,sha in manifest['source_text_sha256'].items():
            require(digest((root/name).read_text(encoding='utf-8').encode())==sha,'changed source: '+name)
    with zipfile.ZipFile(folder/'evidence.zip') as archive:
        require(set(archive.namelist())==set(manifest['entries']),'entry inventory')
        for name,sha in manifest['entries'].items():
            require(digest(archive.read(name))==sha,'entry hash: '+name)

        def data(name):
            return json.loads(archive.read(name))

        identity=data('identity.json')
        require(identity['passed'] and not identity['native_object_substitution'],'identity scope')
        require(len(identity['objects'])==6 and len(identity['native_archives'])==2,'identity counts')
        for row in identity['objects']:
            name=row['host']+'/'+row['path'].replace('\\','/')
            before,after=[archive.read(role+'-objects/'+name) for role in ['reference','candidate']]
            require(before==after and digest(before)==row['reference_sha256']==row['candidate_sha256'],
                    'consumer object: '+name)
        require(all(row['identical'] and row['reference_sha256']==row['candidate_sha256']
                    for row in identity['native_archives'].values()),'complete native SDKs')
        campaigns=[name for name in archive.namelist() if name.endswith('/regression.json')
                   and '/development/' in name]
        require(len(campaigns)==2,'two host campaigns')
        for path in campaigns:
            report=data(path)
            require(report['passed'] and report['publication'] and report['tests']==17,'qualified graph: '+path)
            require(all(stage['passed'] for stage in report['stages']),'stages: '+path)
            cases=ET.fromstring(archive.read(path.replace('regression.json','tests.xml'))).findall('.//testcase')
            require(len(cases)==17 and not any(c.find(tag) is not None
                    for c in cases for tag in ['failure','error','skipped']),'JUnit: '+path)
            log=archive.read(path.replace('regression.json','java.log')).decode(errors='replace')
            require('cohort_builder_required_inputs=6 cohort_builder_snapshot_checks=2' in log,'builder cases')
            require('96 transforms/oracle-clearance cases' in log,'native Java consumers')
        review=data('rgn-cohort-input-review-5gx95v_r/qualification.json')
        require(review['passed'] and review['strict_tidy_passed'] and len(review['stages'])==18,'strict review')
        require(all(stage['exit_code']==0 for stage in review['stages']),'strict stages')
        require(all(review['cognition'][str(i)+'-reference']==review['cognition'][str(i)+'-candidate']
                    for i in range(3)),'unchanged native cognition')
    print('Named construction evidence verified; 17 contracts/FFM per host, six identical objects and two SDKs')


if __name__=='__main__':
    main()
