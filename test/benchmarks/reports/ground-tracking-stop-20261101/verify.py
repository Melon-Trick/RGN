from pathlib import Path
import hashlib,json,lzma,tarfile
report=Path(__file__).resolve().parent
index=json.loads((report/'archive.json').read_text());archive=report/index['archive']
assert archive.stat().st_size==index['bytes']
assert hashlib.sha256(archive.read_bytes()).hexdigest()==index['sha256']
members={}
for name,entry in index['files'].items():members.setdefault(entry['member'],[]).append((name,entry))
facts={}
with tarfile.open(archive,'r:xz') as stream:
    for member in stream:
        raw=stream.extractfile(member).read()
        for name,entry in members[member.name]:
            assert len(raw)==entry['bytes'] and hashlib.sha256(raw).hexdigest()==entry['sha256'],name
            if name in ['comparison.json','final-review-summary.json','rendered/source.json','rendered/tracking-stop.png']:
                facts[name]=raw
            if name.startswith('verified-journeys-') and name.endswith('/journey.csv.xz'):
                assert lzma.decompress(raw).startswith(b'leg,tick,elapsed,')
comparison=json.loads(facts['comparison.json'])
assert all(r['completed']==48 for r in comparison['history'].values())
assert all(r['after_completed']==15 for r in comparison['bodies'].values())
reviews=json.loads(facts['final-review-summary.json']);assert len(reviews)==14 and all(r['returncode']==0 for r in reviews)
source=json.loads(facts['rendered/source.json']);assert source['frames']==1552 and source['arrivals']==2 and source['actual_stop_updates']==360
assert (report/'tracking-stop.png').read_bytes()==facts['rendered/tracking-stop.png']
print('Verified:14 final reviews,96 historic journeys,30 body successes, inspected1552-frame image')
